// SPDX-License-Identifier: MIT
#ifdef __ANDROID__
#include <dlfcn.h>
#include <errno.h>
#include <linux/sync_file.h>
#include <poll.h>
#include <pthread.h>
#include <string.h>
#include <sys/ioctl.h>
#include <hardware/hardware.h>
#include <sync/sync.h>

/* Ordinary app namespaces may lack the legacy gralloc HAL. Let Mesa's
 * existing handle parser take over when that optional interface is absent. */
static pthread_once_t hal_once = PTHREAD_ONCE_INIT;
static int (*get_module)(const char *, const hw_module_t **);
static void load_hal(void) {
   void *h = dlopen("libhardware.so", RTLD_LOCAL | RTLD_NOW);
   if (h)
      get_module = (int (*)(const char *, const hw_module_t **))dlsym(h, "hw_get_module");
}
int hw_get_module(const char *id, const hw_module_t **m) {
   pthread_once(&hal_once, load_hal);
   if (get_module)
      return get_module(id,m);
   *m = NULL;
   return -ENOENT;
}

int sync_merge(const char *name, int a, int b) {
   struct sync_merge_data m = {.fd2=b, .fence=-1};
   if (name)
      strlcpy(m.name,name,sizeof(m.name));
   int r;
   do { r=ioctl(a,SYNC_IOC_MERGE,&m); } while (r<0 && errno==EINTR);
   return r<0 ? -1 : m.fence;
}
int sync_wait(int fd, int timeout) {
   if (fd<0) { errno=EINVAL; return -1; }
   struct pollfd p = {.fd=fd,.events=POLLIN};
   int r;
   do { r=poll(&p,1,timeout); } while (r<0 && (errno==EINTR || errno==EAGAIN));
   if (r<0) return -1;
   if (!r) { errno=ETIME; return -1; }
   if ((p.revents & (POLLERR|POLLNVAL)) || !(p.revents & POLLIN)) {
      errno=EINVAL;
      return -1;
   }
   return 0;
}
#endif
