/* SPDX-License-Identifier: MIT */
#define _GNU_SOURCE
#include "trace.h"
#include <jni.h>
#include <stdatomic.h>
#include <signal.h>
#include <time.h>
#include <ucontext.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <stdint.h>
enum { CAP=2048, NAMES=256 };
_Static_assert(ATOMIC_LLONG_LOCK_FREE==2 && ATOMIC_INT_LOCK_FREE==2 && ATOMIC_POINTER_LOCK_FREE==2,
 "Signal trace requires lock-free counters and pointers");
static _Atomic unsigned cursor,flight,busy,debug_count;
static _Atomic unsigned long long ring[CAP];
static _Atomic(const char *) names[NAMES];
static int out=-1;
static struct sigaction before[2];
static struct sigaction ours;
static unsigned long long us(void){
 struct timespec ts={0}; if(clock_gettime(CLOCK_MONOTONIC,&ts))return 0;
 return (unsigned long long)ts.tv_sec*1000000ull+(unsigned long long)ts.tv_nsec/1000;
}
static void put(int fd,const char *p,size_t n){
 if(fd<0)return;
 while(n){ssize_t k=write(fd,p,n);if(k<=0){if(k<0&&errno==EINTR)continue;return;}p+=(size_t)k;n-=(size_t)k;}
}
#define TXT(f,s) put(f,s,sizeof(s)-1)
void trace_debug(const char *message){
 if(out<0||!message||atomic_fetch_add_explicit(&debug_count,1,memory_order_relaxed)>=64)return;
 char line[800];const char prefix[]="VK_EXT_debug_utils: ";
 size_t n=0;for(size_t i=0;i<sizeof(prefix)-1;i++)line[n++]=prefix[i];
 for(size_t i=0;message[i]&&n+1<sizeof(line);i++)line[n++]=message[i]=='\n'?' ':message[i];
 line[n++]='\n';put(out,line,n);
}
static void num(int fd,unsigned long long n,unsigned base){
 char b[24]; unsigned i=sizeof(b);
 do{b[--i]="0123456789abcdef"[n%base];n/=base;}while(n);
 put(fd,b+i,sizeof(b)-i);
}
static void label(int fd,unsigned id){
 const char *s=id<NAMES?atomic_load_explicit(&names[id],memory_order_relaxed):0;
 if(!s){TXT(fd,"unknown");return;}
 size_t n=0;while(n<72&&s[n])++n;put(fd,s,n);
}
void trace_call(const char *name,int phase){
 unsigned id;
 for(id=0;id<NAMES;id++){
  const char *n=atomic_load_explicit(&names[id],memory_order_relaxed);
  if(n==name)break;
  if(!n && atomic_compare_exchange_strong_explicit(&names[id],&n,name,memory_order_relaxed,memory_order_relaxed))break;
  if(n==name)break;
 }
 if(id==NAMES)return;
 if(!phase) atomic_store_explicit(&flight,id+1,memory_order_relaxed);
 else atomic_store_explicit(&flight,0,memory_order_relaxed);
 unsigned i=atomic_fetch_add_explicit(&cursor,1,memory_order_relaxed);
 atomic_store_explicit(&ring[i%CAP],(us()<<10)|((unsigned)(phase!=0)<<9)|id,memory_order_release);
}
static void crash(int sig,siginfo_t *si,void *context){
 int saved=errno;
 const struct sigaction *previous=&before[sig==SIGABRT];
 if(!atomic_exchange_explicit(&busy,1,memory_order_relaxed)){
  int fd=out; unsigned long long now=us();
  TXT(fd,"\nNATIVE CRASH signal=");num(fd,(unsigned)sig,10);
#if defined(__aarch64__)
  if(context){TXT(fd," pc=0x");num(fd,((ucontext_t*)context)->uc_mcontext.pc,16);}
#endif
  if(sig==SIGSEGV&&si){TXT(fd," fault=0x");num(fd,(uintptr_t)si->si_addr,16);}
  unsigned f=atomic_load_explicit(&flight,memory_order_relaxed);
  if(f){TXT(fd,"\nIn flight: vk");label(fd,f-1);}
  TXT(fd,"\nRecent instrumented Vulkan calls (last 50 ms, oldest first; us before crash):\n");
  unsigned end=atomic_load_explicit(&cursor,memory_order_relaxed),first=end>CAP?end-CAP:0;
  for(unsigned i=first;i<end;i++){
   unsigned long long x=atomic_load_explicit(&ring[i%CAP],memory_order_acquire);
   unsigned long long when=x>>10;
   if(!when||when>now||now-when>50000)continue;
   num(fd,now-when,10);
   if(x&512){TXT(fd," end   vk");}else{TXT(fd," begin vk");}
   label(fd,(unsigned)x&511);TXT(fd,"\n");
  }
  TXT(fd,"End trace. Android debuggerd records the full native backtrace separately.\n");
 }
 errno=saved;
 if(previous->sa_handler!=SIG_DFL&&previous->sa_handler!=SIG_IGN){
  if(previous->sa_flags&SA_SIGINFO)previous->sa_sigaction(sig,si,context);
  else previous->sa_handler(sig);
  atomic_store_explicit(&busy,0,memory_order_relaxed);return;
 }
 struct sigaction reset={0};reset.sa_handler=SIG_DFL;sigemptyset(&reset.sa_mask);sigaction(sig,&reset,0);raise(sig);
}
static void trace_install(int d){
 if(d<0)return;
 struct stat s;
 if(!fstat(d,&s)&&s.st_size>1024*1024) (void)ftruncate(d,0);
 out=d;
 ours.sa_sigaction=crash;sigemptyset(&ours.sa_mask);sigaddset(&ours.sa_mask,SIGABRT);sigaddset(&ours.sa_mask,SIGSEGV);
 ours.sa_flags=SA_SIGINFO|SA_ONSTACK|SA_RESTART;
#ifdef SA_EXPOSE_TAGBITS
 ours.sa_flags|=SA_EXPOSE_TAGBITS;
#endif
 sigaction(SIGSEGV,0,&before[0]);sigaction(SIGABRT,0,&before[1]);
 sigaction(SIGSEGV,&ours,0);sigaction(SIGABRT,&ours,0);
}

JNIEXPORT void JNICALL Java_org_aethervk_probe_Main_initTrace(JNIEnv *env,jclass cls,jstring path){
 (void)cls;
 if(out>=0||!path)return;
 const char *p=(*env)->GetStringUTFChars(env,path,0);
 if(!p)return;
 int d=open(p,O_WRONLY|O_CREAT|O_APPEND|O_CLOEXEC,0600);
 (*env)->ReleaseStringUTFChars(env,path,p);
 trace_install(d);
}
