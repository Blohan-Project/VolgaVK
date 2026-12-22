#include <dlfcn.h>
#include <android/log.h>
#include <pthread.h>
#include <string.h>
#include <vulkan/vulkan.h>
#define LOG(...) __android_log_print(ANDROID_LOG_INFO,"VolgaPixel",__VA_ARGS__)
#ifdef STUB
// Third-party driver redirection is intentionally disabled in the Pixel build.
void *adrenotools_open_libvulkan(int flags,int features,const char *tmp,const char *hooks,const char *path,const char *name,const char *redirect,void **mapping){
 LOG("External drivers disabled. Select Version System.");
 return NULL;
}
#else
static PFN_vkGetInstanceProcAddr g;
static pthread_once_t once=PTHREAD_ONCE_INIT;
static void init(void){
 void *h=dlopen("libvolga072.so",RTLD_NOW|RTLD_LOCAL);
 if(!h){LOG("VolgaVK load failed: %s",dlerror());return;}
 g=(PFN_vkGetInstanceProcAddr)dlsym(h,"vk_icdGetInstanceProcAddr");
 LOG("Game: VolgaVK 072A ICD entry %s",g?"OK":"missing");
}
static PFN_vkVoidFunction get(VkInstance i,const char*n){pthread_once(&once,init);return g?g(i,n):NULL;}
VKAPI_ATTR VkResult VKAPI_CALL vkCreateInstance(const VkInstanceCreateInfo *c,const VkAllocationCallbacks *a,VkInstance *i){
 PFN_vkCreateInstance fn=(PFN_vkCreateInstance)get(NULL,"vkCreateInstance");
 VkResult r=fn?fn(c,a,i):VK_ERROR_INITIALIZATION_FAILED;
 LOG("Game: vkCreateInstance=%d",r);
 if(r!=VK_SUCCESS && c)for(uint32_t j=0;j<c->enabledExtensionCount;j++)LOG("requested %s",c->ppEnabledExtensionNames[j]);
 return r;
}
VKAPI_ATTR VkResult VKAPI_CALL vkEnumerateInstanceVersion(uint32_t*v){
 PFN_vkEnumerateInstanceVersion fn=(PFN_vkEnumerateInstanceVersion)get(NULL,"vkEnumerateInstanceVersion");
 if(fn)return fn(v);
 if(!g)return VK_ERROR_INITIALIZATION_FAILED;
 *v=VK_API_VERSION_1_0;return VK_SUCCESS;
}
VKAPI_ATTR VkResult VKAPI_CALL vkEnumerateInstanceLayerProperties(uint32_t *n,VkLayerProperties*p){
 *n=0;return VK_SUCCESS;
}
VKAPI_ATTR VkResult VKAPI_CALL vkEnumerateInstanceExtensionProperties(const char*l,uint32_t*n,VkExtensionProperties*p){
 PFN_vkEnumerateInstanceExtensionProperties f=(PFN_vkEnumerateInstanceExtensionProperties)get(NULL,"vkEnumerateInstanceExtensionProperties");
 return f?f(l,n,p):VK_ERROR_INITIALIZATION_FAILED;
}
VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vkGetInstanceProcAddr(VkInstance i,const char*n){
 if(!n)return NULL;
 if(!strcmp(n,"vkGetInstanceProcAddr"))return (PFN_vkVoidFunction)vkGetInstanceProcAddr;
 if(!strcmp(n,"vkCreateInstance"))return (PFN_vkVoidFunction)vkCreateInstance;
 if(!strcmp(n,"vkEnumerateInstanceLayerProperties"))return (PFN_vkVoidFunction)vkEnumerateInstanceLayerProperties;
 return get(i,n);
}
#endif
