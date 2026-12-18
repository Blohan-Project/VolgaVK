package org.aethervk.probe;
class Main {
 static native String runTest(int mode,boolean graphics,byte[] frame);
 public static void main(String[] args) throws Exception {
   System.loadLibrary("probe");
   byte[] p=new byte[512*288*4];
   for(boolean g:new boolean[]{false,true}){
      String r=runTest(-1,g,p);System.out.println(r);
      if(!r.contains("PASS"))throw new Exception(r);
   }
   java.nio.file.Files.write(java.nio.file.Paths.get("image.rgba"),p);
 }
}
