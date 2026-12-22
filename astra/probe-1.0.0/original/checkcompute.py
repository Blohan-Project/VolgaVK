s=open('src/probe.cpp').read().replace('#include <jni.h>','')
s=s[:s.index('extern "C"')]+'''int test(bool custom,int atomic){
auto log=[](const char* fmt,auto... args){printf(fmt,args...);puts("");};
'''+s[s.index(' const char *lib='):].replace('"libvulkan.so"','"libvulkan.so.1"')
open('hostcompute.cpp','w').write(s+'\nint main(){return test(false,false)||test(false,true)||test(false,2);}\n')
