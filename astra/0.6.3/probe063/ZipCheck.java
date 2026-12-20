package org.aethervk.probe;
import java.util.zip.*;
import java.io.*;
import java.security.MessageDigest;
import java.util.HashSet;
import org.json.JSONObject;
final class ZipCheck{
 static final String OK="ZIP AetherVK062: библиотека совпадает с APK";
 static final String EXPECTED="20583232502c2fde2aa53b3d28d78b5616e1617d5b4d70595620e16535ad7d40";
 static String inspect(InputStream source)throws Exception{
  try(ZipInputStream z=new ZipInputStream(new BufferedInputStream(source))){
   HashSet<String> names=new HashSet<>();
   String library=null;
   MessageDigest digest=MessageDigest.getInstance("SHA-256");
   byte[] buf=new byte[32768];int budget=64*1024*1024;
   for(ZipEntry e;(e=z.getNextEntry())!=null;){
    String n=e.getName();
    if(!names.add(n)||names.size()>48||n.contains("/")||n.contains("\\"))return "ZIP: неподходящая структура";
    ByteArrayOutputStream meta=n.equals("meta.json")?new ByteArrayOutputStream():null;
    int k;
    while((k=z.read(buf))!=-1){
      budget-=k;if(budget<0)return "ZIP: превышен размер проверки";
      if(meta!=null){
        if(meta.size()+k>65536)return "ZIP: слишком большой meta.json";
        meta.write(buf,0,k);
      }
      if(n.equals("libvulkan_panfrost.so"))digest.update(buf,0,k);
    }
    if(meta!=null)library=new JSONObject(meta.toString("UTF-8")).optString("libraryName","");
   }
   if(library==null||!names.contains(library))return "ZIP: отсутствует meta.json или библиотека";
   StringBuilder hex=new StringBuilder();
   for(byte b:digest.digest())hex.append(String.format(java.util.Locale.ROOT,"%02x",b&255));
   return library.equals("libvulkan_panfrost.so")&&EXPECTED.contentEquals(hex)?OK:"ZIP: другая версия библиотеки";
  }
 }
}
