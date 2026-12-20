// SPDX-License-Identifier: MIT
#define VK_USE_PLATFORM_ANDROID_KHR
#include <android/hardware_buffer.h>
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include <jni.h>
#ifdef __ANDROID__
#include <hardware/hwvulkan.h>
#endif
#include <stdio.h>
#include <time.h>
#include <dlfcn.h>
#include <string.h>
#include <stdlib.h>
#include "work.h"
#include "extensions.h"
#include "vs.h"
#include "fs.h"

static double now_ms(void) {
 struct timespec t;
 clock_gettime(CLOCK_MONOTONIC,&t);
 return 1000.*t.tv_sec+t.tv_nsec/1e6;
}
static int cmp(const void *a,const void *b){
 double x=*(const double*)a,y=*(const double*)b;
 return (x>y)-(x<y);
}
#define FAIL(...) do{snprintf(msg,sizeof msg,__VA_ARGS__);goto done;}while(0)
#define LOAD(f) PFN_vk##f f=(PFN_vk##f)get(inst,"vk" #f); if(!f) FAIL("Missing vk" #f)
#define RUN(f,...) do{VkResult v=f(__VA_ARGS__);if(v!=VK_SUCCESS)FAIL(#f " VkResult %d",v);}while(0)
#define CLEAN(f,...) do{PFN_vk##f fn=(PFN_vk##f)get(inst,"vk" #f);if(fn)fn(__VA_ARGS__);}while(0)
#define T(x) .sType=VK_STRUCTURE_TYPE_##x
JNIEXPORT jstring JNICALL Java_org_aethervk_probe_Main_runTest(JNIEnv *env,jclass cls,jint mode,jint graphics,jbyteArray preview) {
 VkExtensionProperties *ext=NULL;
 int custom=mode>=0; AHardwareBuffer *ahbuf=NULL;
 VkImage images[2]={0}; VkDeviceMemory imm[2]={0}; VkImageView views[2]={0};
 VkRenderPass rp=0;VkFramebuffer fb=0;VkShaderModule frag=0;VkSampler sampler=0;
 VkQueryPool qp=0; VkFence fence=0;
 char msg[512]="",name[400]="";
 VkInstance inst=NULL;
 VkDevice dev=NULL;
 VkBuffer buf=0;
 VkDeviceMemory mem=0;
 VkDescriptorSetLayout layout=0;
 VkDescriptorPool pool=0;
 VkPipelineLayout pl=0;
 VkPipeline pipe=0;
 VkShaderModule mod=0;
 VkCommandPool cp=0;
 void *ptr=NULL;
 enum { N=262144, SIZE=N*4, RUNS=15 };
 // Retain the library for the lifetime of the process, including background driver threads.
 static void *handles[2];
 void *lib=handles[custom];
 if(!lib)lib=handles[custom]=dlopen(custom?"libvulkan_panfrost.so":"libvulkan.so",RTLD_NOW|RTLD_LOCAL);
 if(!lib)return (*env)->NewStringUTF(env,dlerror());
 PFN_vkGetInstanceProcAddr get=(PFN_vkGetInstanceProcAddr)dlsym(lib,custom?"vk_icdGetInstanceProcAddr":"vkGetInstanceProcAddr");
 if(!get)return (*env)->NewStringUTF(env,"No Vulkan entry point");
#ifdef __ANDROID__
 hw_device_t *opened=NULL;
 if(custom){
   hw_module_t *module=dlsym(lib,"HMI");
   if(!module || !module->methods || !module->methods->open ||
      module->methods->open(module,HWVULKAN_DEVICE_0,&opened) || !opened)
      FAIL("HAL open failed");
   get=((hwvulkan_device_t*)opened)->GetInstanceProcAddr;
   if(!get)FAIL("HAL missing GetInstanceProcAddr");
 }
#endif
 LOAD(CreateInstance);
 VkApplicationInfo app={T(APPLICATION_INFO),.pApplicationName="AetherVK Test",.apiVersion=VK_API_VERSION_1_1};
 VkInstanceCreateInfo ic={T(INSTANCE_CREATE_INFO),.pApplicationInfo=&app};
 RUN(CreateInstance,&ic,NULL,&inst);
 LOAD(EnumeratePhysicalDevices); LOAD(GetPhysicalDeviceProperties);
 LOAD(GetPhysicalDeviceQueueFamilyProperties); LOAD(GetPhysicalDeviceMemoryProperties);
 LOAD(CreateDevice);
 uint32_t gpuCount=1;
 VkPhysicalDevice gpu[1];
 VkResult enumGpu=EnumeratePhysicalDevices(inst,&gpuCount,gpu);
 if(enumGpu!=VK_SUCCESS && enumGpu!=VK_INCOMPLETE)FAIL("EnumeratePhysicalDevices VkResult %d",enumGpu);
 if(!gpuCount)FAIL("No Vulkan GPU");
 VkPhysicalDeviceProperties props;
 GetPhysicalDeviceProperties(gpu[0],&props);
 snprintf(name,sizeof name,"%s",props.deviceName);
 LOAD(GetPhysicalDeviceProperties2);
 LOAD(EnumerateDeviceExtensionProperties);
 uint32_t extCount=0;
 for(unsigned attempt=0;attempt<4;attempt++){
    RUN(EnumerateDeviceExtensionProperties,gpu[0],NULL,&extCount,NULL);
    if(!extCount || extCount>65536)FAIL("Unexpected extension count %u",extCount);
    free(ext);
    ext=calloc(extCount,sizeof(*ext));
    if(!ext)FAIL("Extension list allocation failed");
    VkResult er=EnumerateDeviceExtensionProperties(gpu[0],NULL,&extCount,ext);
    if(er==VK_SUCCESS)break;
    if(er!=VK_INCOMPLETE || attempt==3)FAIL("EnumerateDeviceExtensionProperties VkResult %d",er);
 }
 {
    for(uint32_t i=0;i<extCount;i++){
       if(strcmp(ext[i].extensionName,"VK_ARM_shader_core_builtins"))continue;
       VkPhysicalDeviceShaderCoreBuiltinsPropertiesARM cores={T(PHYSICAL_DEVICE_SHADER_CORE_BUILTINS_PROPERTIES_ARM)};
       VkPhysicalDeviceProperties2 p2={T(PHYSICAL_DEVICE_PROPERTIES_2),.pNext=&cores};
       GetPhysicalDeviceProperties2(gpu[0],&p2);
       snprintf(name,sizeof name,"%s\nCores %u   Mask 0x%llx",props.deviceName,
                cores.shaderCoreCount,(unsigned long long)cores.shaderCoreMask);
       break;
    }
 }
 if(!graphics){
    LOAD(GetPhysicalDeviceFeatures);
    VkPhysicalDeviceFeatures feat;
    GetPhysicalDeviceFeatures(gpu[0],&feat);
    int nativebuf=0,ahb=0,robust=0,custom_border=0,swap=0;
    for(uint32_t i=0;i<extCount;i++){
       const char *e=ext[i].extensionName;
       robust|=!strcmp(e,"VK_EXT_robustness2");
       custom_border|=!strcmp(e,"VK_EXT_custom_border_color");
       nativebuf|=!strcmp(e,"VK_ANDROID_native_buffer");
       ahb|=!strcmp(e,"VK_ANDROID_external_memory_android_hardware_buffer");
       swap|=!strcmp(e,"VK_KHR_swapchain");
    }
    size_t off=strlen(name);
    snprintf(name+off,sizeof(name)-off,"\nBC %u  GS %u  robust2 %d  border %d  swap %d\n%s  nativeBuf %d  AHB %d",
             feat.textureCompressionBC,feat.geometryShader,robust,custom_border,swap,custom?"HAL vk0":"System",nativebuf,ahb);
 }
 VkQueueFamilyProperties families[32];
 uint32_t queueCount=32;
 GetPhysicalDeviceQueueFamilyProperties(gpu[0],&queueCount,families);
 uint32_t q=0;
 while(q<queueCount && !(families[q].queueFlags&(graphics?VK_QUEUE_GRAPHICS_BIT:VK_QUEUE_COMPUTE_BIT)))q++;
 if(q==queueCount)FAIL("No matching queue");
 float priority=1;
 VkDeviceQueueCreateInfo qc={T(DEVICE_QUEUE_CREATE_INFO),.queueFamilyIndex=q,.queueCount=1,.pQueuePriorities=&priority};
 VkDeviceCreateInfo dc={T(DEVICE_CREATE_INFO),.queueCreateInfoCount=1,.pQueueCreateInfos=&qc};
 const char *ahbext[]={"VK_ANDROID_external_memory_android_hardware_buffer","VK_EXT_queue_family_foreign"};
 if(graphics==2){
   int a=extension_pos(ext,extCount,ahbext[0]);
   int b=extension_pos(ext,extCount,ahbext[1]);
   size_t off=strlen(name);
   snprintf(name+off,sizeof(name)-off,"\next=%u queues=%u AHB #%d foreign #%d",extCount,queueCount,a,b);
   if(!a||!b)FAIL("Missing %s",ahbext[a?1:0]);
   dc.enabledExtensionCount=2; dc.ppEnabledExtensionNames=ahbext;
 }
 RUN(CreateDevice,gpu[0],&dc,NULL,&dev);
 LOAD(GetDeviceQueue); LOAD(CreateBuffer); LOAD(GetBufferMemoryRequirements);
 LOAD(AllocateMemory); LOAD(BindBufferMemory); LOAD(MapMemory);
 LOAD(CreateDescriptorSetLayout); LOAD(CreateDescriptorPool); LOAD(AllocateDescriptorSets);
 LOAD(UpdateDescriptorSets); LOAD(CreatePipelineLayout); LOAD(CreateShaderModule);
 LOAD(CreateComputePipelines); LOAD(CreateCommandPool); LOAD(AllocateCommandBuffers);
 LOAD(BeginCommandBuffer); LOAD(CmdBindPipeline); LOAD(CmdBindDescriptorSets);
 LOAD(CmdDispatch); LOAD(CmdPipelineBarrier); LOAD(EndCommandBuffer); LOAD(QueueSubmit); LOAD(QueueWaitIdle);
 VkQueue queue;
 GetDeviceQueue(dev,q,0,&queue);
 VkBufferCreateInfo bc={T(BUFFER_CREATE_INFO),.size=SIZE,.usage=graphics?(VK_BUFFER_USAGE_TRANSFER_DST_BIT|VK_BUFFER_USAGE_TRANSFER_SRC_BIT):VK_BUFFER_USAGE_STORAGE_BUFFER_BIT};
 RUN(CreateBuffer,dev,&bc,NULL,&buf);
 VkMemoryRequirements req;
 GetBufferMemoryRequirements(dev,buf,&req);
 VkPhysicalDeviceMemoryProperties mp;
 GetPhysicalDeviceMemoryProperties(gpu[0],&mp);
 uint32_t type=0,flags=VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
 for(;type<mp.memoryTypeCount;type++)
   if((req.memoryTypeBits&(1u<<type)) && (mp.memoryTypes[type].propertyFlags&flags)==flags)break;
 if(type==mp.memoryTypeCount)FAIL("No coherent storage");
 VkMemoryAllocateInfo ma={T(MEMORY_ALLOCATE_INFO),.allocationSize=req.size,.memoryTypeIndex=type};
 RUN(AllocateMemory,dev,&ma,NULL,&mem);
 RUN(BindBufferMemory,dev,buf,mem,0);
 RUN(MapMemory,dev,mem,0,SIZE,0,&ptr);
 VkDescriptorType dt=graphics?VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER:VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
 VkDescriptorSetLayoutBinding b={0,dt,1,graphics?VK_SHADER_STAGE_FRAGMENT_BIT:VK_SHADER_STAGE_COMPUTE_BIT,NULL};
 VkDescriptorSetLayoutCreateInfo lc={T(DESCRIPTOR_SET_LAYOUT_CREATE_INFO),.bindingCount=1,.pBindings=&b};
 RUN(CreateDescriptorSetLayout,dev,&lc,NULL,&layout);
 VkDescriptorPoolSize ps={dt,1};
 VkDescriptorPoolCreateInfo pc={T(DESCRIPTOR_POOL_CREATE_INFO),.maxSets=1,.poolSizeCount=1,.pPoolSizes=&ps};
 RUN(CreateDescriptorPool,dev,&pc,NULL,&pool);
 VkDescriptorSetAllocateInfo sa={T(DESCRIPTOR_SET_ALLOCATE_INFO),.descriptorPool=pool,.descriptorSetCount=1,.pSetLayouts=&layout};
 VkDescriptorSet set;
 RUN(AllocateDescriptorSets,dev,&sa,&set);
 VkDescriptorBufferInfo bi={buf,0,SIZE};
 VkWriteDescriptorSet wr={T(WRITE_DESCRIPTOR_SET),.dstSet=set,.descriptorCount=1,.descriptorType=dt,.pBufferInfo=&bi};
 if(!graphics) UpdateDescriptorSets(dev,1,&wr,0,NULL);
 VkPipelineLayoutCreateInfo plc={T(PIPELINE_LAYOUT_CREATE_INFO),.setLayoutCount=1,.pSetLayouts=&layout};
 RUN(CreatePipelineLayout,dev,&plc,NULL,&pl);
 VkCommandPoolCreateInfo cc={T(COMMAND_POOL_CREATE_INFO),.queueFamilyIndex=q};
 RUN(CreateCommandPool,dev,&cc,NULL,&cp);
 VkCommandBufferAllocateInfo ca={T(COMMAND_BUFFER_ALLOCATE_INFO),.commandPool=cp,.commandBufferCount=1};
 VkCommandBuffer cb;
 RUN(AllocateCommandBuffers,dev,&ca,&cb);
 VkCommandBufferBeginInfo begin={T(COMMAND_BUFFER_BEGIN_INFO)};
 VkSubmitInfo sub={T(SUBMIT_INFO),.commandBufferCount=1,.pCommandBuffers=&cb};
 LOAD(ResetCommandPool);
 if(graphics){
#include "render.inc"
 }else{
#include "compute.inc"
 }
done:
 free(ext);
 if(dev){
   if(ptr) CLEAN(UnmapMemory,dev,mem);
   if(cp) CLEAN(DestroyCommandPool,dev,cp,NULL);
   if(pipe) CLEAN(DestroyPipeline,dev,pipe,NULL);
   if(fence) CLEAN(DestroyFence,dev,fence,NULL);
   if(qp) CLEAN(DestroyQueryPool,dev,qp,NULL);
   if(frag) CLEAN(DestroyShaderModule,dev,frag,NULL);
   if(fb) CLEAN(DestroyFramebuffer,dev,fb,NULL);
   if(rp) CLEAN(DestroyRenderPass,dev,rp,NULL);
   if(sampler) CLEAN(DestroySampler,dev,sampler,NULL);
   for(int i=0;i<2;i++){
      if(views[i]) CLEAN(DestroyImageView,dev,views[i],NULL);
      if(images[i]) CLEAN(DestroyImage,dev,images[i],NULL);
      if(imm[i]) CLEAN(FreeMemory,dev,imm[i],NULL);
   }
   if(mod) CLEAN(DestroyShaderModule,dev,mod,NULL);
   if(pl) CLEAN(DestroyPipelineLayout,dev,pl,NULL);
   if(pool) CLEAN(DestroyDescriptorPool,dev,pool,NULL);
   if(layout) CLEAN(DestroyDescriptorSetLayout,dev,layout,NULL);
   if(buf) CLEAN(DestroyBuffer,dev,buf,NULL);
   if(mem) CLEAN(FreeMemory,dev,mem,NULL);
   CLEAN(DestroyDevice,dev,NULL);
 }
 if(ahbuf)AHardwareBuffer_release(ahbuf);
 if(inst) CLEAN(DestroyInstance,inst,NULL);
#ifdef __ANDROID__
 if(opened)opened->close(opened);
#endif
 char out[960];snprintf(out,sizeof out,"%s\n%s",name,msg);
 return (*env)->NewStringUTF(env,out);
}
