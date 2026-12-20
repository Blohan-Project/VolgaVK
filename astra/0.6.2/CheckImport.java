package com.winlator.core;
import java.io.*;
import java.nio.file.*;
import java.util.*;
import java.util.zip.*;
import org.json.*;
class CheckImport {
 static byte[] archive(String name, String path, boolean missing) throws Exception {
    ByteArrayOutputStream raw=new ByteArrayOutputStream();
    try(ZipOutputStream z=new ZipOutputStream(raw)){
      z.putNextEntry(new ZipEntry("meta.json"));
      z.write(new JSONObject().put("name",name).put("libraryName","x.so").toString().getBytes());
      if(!missing){ z.putNextEntry(new ZipEntry(path)); z.write(2); }
    }
    return raw.toByteArray();
 }
 public static void main(String[] args)throws Exception{
   File root=Files.createTempDirectory("driver-check-").resolve("installed").toFile();root.mkdir();
   byte[] expected=Files.readAllBytes(Path.of(args[0]));
   for(String path:Arrays.copyOfRange(args,1,args.length)){
     String id=DriverImport.install(new FileInputStream(path),root);
     File d=new File(root,id);
     JSONObject meta=new JSONObject(Files.readString(d.toPath().resolve("meta.json")));
     File lib=new File(d,meta.getString("libraryName"));
     if(!lib.isFile() || !lib.canExecute() || !meta.getString("name").equals(id))throw new AssertionError();
     if(id.equals("AetherVK062")&&!Arrays.equals(expected, Files.readAllBytes(lib.toPath())))throw new AssertionError();
     System.out.println("import OK "+id);
   }
   for(byte[] bad:new byte[][]{new byte[]{1,2,3},archive("AetherVK062","x.so",true),archive("AetherVK062","../x.so",false),archive("../bad","x.so",false), Arrays.copyOf(Files.readAllBytes(Path.of(args[args.length-1])),400)}){
     try{DriverImport.install(new ByteArrayInputStream(bad),root);throw new AssertionError("bad ZIP accepted");}
     catch(IOException|JSONException expectedError){}
     if(!Arrays.equals(expected,Files.readAllBytes(root.toPath().resolve("AetherVK062/libvulkan_panfrost.so"))))throw new AssertionError();
     if(root.getParentFile().list().length!=1)throw new AssertionError();
   }
   System.out.println("5 invalid cases preserved installed driver");
 }
}
