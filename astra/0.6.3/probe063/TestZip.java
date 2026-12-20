package org.aethervk.probe;
import java.io.*;
import java.util.zip.*;
class TestZip {
 public static void main(String[] args)throws Exception{
   try(ZipFile apk=new ZipFile(args[0]); ZipOutputStream out=new ZipOutputStream(new FileOutputStream("probe063/export.zip"))){
     for(String n:new String[]{"meta.json","libvulkan_panfrost.so","NOTICE.txt"}){
       out.putNextEntry(new ZipEntry(n));
       try(InputStream in=apk.getInputStream(apk.getEntry((n.endsWith(".so")?"lib/arm64-v8a/":"assets/")+n))){
         in.transferTo(out);
       }
       out.closeEntry();
     }
   }
   for(String path:new String[]{"probe063/export.zip","vortek062/verify.zip","AetherVK-0.6-MT6897.zip",args[0]}){
     String result=ZipCheck.inspect(new FileInputStream(path));
     System.out.println(path+" "+result);
     if(result.equals(ZipCheck.OK)!=path.contains(".zip") && !path.contains("MT6897"))throw new AssertionError();
     if(result.equals(ZipCheck.OK)&&path.contains("MT6897"))throw new AssertionError();
   }
 }
}
