#define _GNU_SOURCE
#include "../trace.c"
#include <sys/wait.h>
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
static void prior(int sig,siginfo_t *si,void *context){
 assert(si&&context&&si->si_signo==sig);
 _exit(80+sig);
}
int main(void){
 const int signals[]={SIGSEGV,SIGABRT,SIGABRT};
 for(int i=0;i<3;i++){
  char path[]="/tmp/aether-trace-test.XXXXXX";
  int fd=mkstemp(path);assert(fd>=0);
  pid_t kid=fork();assert(kid>=0);
  if(kid==0){
   if(i<2){struct sigaction a={0};a.sa_flags=SA_SIGINFO;a.sa_sigaction=prior;sigemptyset(&a.sa_mask);sigaction(signals[i],&a,0);}
   trace_install(fd);trace_call("OldShouldNotAppear",0);usleep(70000);
   trace_call("CreateSwapchainKHR",0);trace_call("CreateSwapchainKHR",1);
   trace_call("QueuePresentKHR",0);
   raise(signals[i]);_exit(120);
  }
  int s;assert(waitpid(kid,&s,0)==kid);
  if(i<2) assert(WIFEXITED(s)&&WEXITSTATUS(s)==80+signals[i]);
  else assert(WIFSIGNALED(s)&&WTERMSIG(s)==SIGABRT);
  assert(lseek(fd,0,SEEK_SET)==0);char data[4096]={0};assert(read(fd,data,sizeof(data)-1)>0);
  assert(strstr(data,"In flight: vkQueuePresentKHR"));assert(strstr(data,"end   vkCreateSwapchainKHR"));
  assert(!strstr(data,"OldShouldNotAppear"));close(fd);unlink(path);
 }
 puts("PASS: 50 ms filtering, in-flight record, SIGSEGV/SIGABRT chaining and default signal propagation");
}
