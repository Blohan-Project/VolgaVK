#include <jni.h>
#include <stdio.h>
#include <string.h>
extern jstring Java_org_aethervk_probe_Main_runTest(JNIEnv *,jclass,jint,jboolean,jbyteArray);
static char report[2400];
static jstring capture(JNIEnv *e,const char *s){(void)e;snprintf(report,sizeof report,"%s",s);return 0;}
int main(void){
 const struct JNINativeInterface api={.NewStringUTF=capture};JNIEnv env=&api;
 Java_org_aethervk_probe_Main_runTest(&env,0,-1,0,0);
 puts(report);
 return !(strstr(report,"Fence 12/12")&&strstr(report,"SUBMIT A/B PASS")&&
          strstr(report,"1 submit / 1 CB:")&&strstr(report,"1 submit / 4 CB:")&&
          strstr(report,"4 submit / 4 CB:")&&!strstr(report,"FAIL"));
}
