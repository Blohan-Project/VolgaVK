#include <jni.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
extern void Java_org_aethervk_probe_Main_presentGeneration(JNIEnv*,jclass,jint);
extern jstring Java_org_aethervk_probe_Main_runPresent(JNIEnv*,jclass,jobject,jint,jint,jboolean);
static char captured[1200];
static jstring capture(JNIEnv *e,const char *s){(void)e;snprintf(captured,sizeof captured,"%s",s);return 0;}
int main(int ac,char **av){
 const struct JNINativeInterface ni={.NewStringUTF=capture};JNIEnv j=&ni;
 bool off=ac<2||strcmp(av[1],"screen");
 Java_org_aethervk_probe_Main_presentGeneration(&j,0,1);
 Java_org_aethervk_probe_Main_runPresent(&j,0,0,-1,1,off);
 puts(captured);
 return strstr(captured,"\nPASS:")?0:(strstr(captured,"\nSKIP:")?77:1);
}
