// SPDX-License-Identifier: MIT
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include <jni.h>
#include <stdio.h>
#include <time.h>
#include <dlfcn.h>
#include <string.h>
#include <stdlib.h>
#include "work.h"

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
JNIEXPORT jstring JNICALL Java_org_aethervk_probe_Main_runTest(JNIEnv *env,jclass cls,jboolean custom) {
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
 LOAD(CreateInstance);
 VkApplicationInfo app={T(APPLICATION_INFO),.pApplicationName="AetherVK Test",.apiVersion=VK_API_VERSION_1_1};
 VkInstanceCreateInfo ic={T(INSTANCE_CREATE_INFO),.pApplicationInfo=&app};
 RUN(CreateInstance,&ic,NULL,&inst);
 LOAD(EnumeratePhysicalDevices); LOAD(GetPhysicalDeviceProperties);
 LOAD(GetPhysicalDeviceQueueFamilyProperties); LOAD(GetPhysicalDeviceMemoryProperties);
 LOAD(CreateDevice);
 uint32_t count=8;
 VkPhysicalDevice gpu[8];
 RUN(EnumeratePhysicalDevices,inst,&count,gpu);
 if(!count)FAIL("No Vulkan GPU");
 VkPhysicalDeviceProperties props;
 GetPhysicalDeviceProperties(gpu[0],&props);
 snprintf(name,sizeof name,"%s",props.deviceName);
 LOAD(GetPhysicalDeviceProperties2);
 LOAD(EnumerateDeviceExtensionProperties);
 VkExtensionProperties ext[512];
 count=512;
 VkResult er=EnumerateDeviceExtensionProperties(gpu[0],NULL,&count,ext);
 if(er==VK_SUCCESS || er==VK_INCOMPLETE){
    for(uint32_t i=0;i<count;i++){
       if(strcmp(ext[i].extensionName,"VK_ARM_shader_core_builtins"))continue;
       VkPhysicalDeviceShaderCoreBuiltinsPropertiesARM cores={T(PHYSICAL_DEVICE_SHADER_CORE_BUILTINS_PROPERTIES_ARM)};
       VkPhysicalDeviceProperties2 p2={T(PHYSICAL_DEVICE_PROPERTIES_2),.pNext=&cores};
       GetPhysicalDeviceProperties2(gpu[0],&p2);
       snprintf(name,sizeof name,"%s\nCores %u   Mask 0x%llx",props.deviceName,
                cores.shaderCoreCount,(unsigned long long)cores.shaderCoreMask);
       break;
    }
 }
 VkQueueFamilyProperties families[32];
 count=32;
 GetPhysicalDeviceQueueFamilyProperties(gpu[0],&count,families);
 uint32_t q=0;
 while(q<count && !(families[q].queueFlags&VK_QUEUE_COMPUTE_BIT))q++;
 if(q==count)FAIL("No compute queue");
 float priority=1;
 VkDeviceQueueCreateInfo qc={T(DEVICE_QUEUE_CREATE_INFO),.queueFamilyIndex=q,.queueCount=1,.pQueuePriorities=&priority};
 VkDeviceCreateInfo dc={T(DEVICE_CREATE_INFO),.queueCreateInfoCount=1,.pQueueCreateInfos=&qc};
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
 VkBufferCreateInfo bc={T(BUFFER_CREATE_INFO),.size=SIZE,.usage=VK_BUFFER_USAGE_STORAGE_BUFFER_BIT};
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
 VkDescriptorSetLayoutBinding b={0,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_COMPUTE_BIT,NULL};
 VkDescriptorSetLayoutCreateInfo lc={T(DESCRIPTOR_SET_LAYOUT_CREATE_INFO),.bindingCount=1,.pBindings=&b};
 RUN(CreateDescriptorSetLayout,dev,&lc,NULL,&layout);
 VkDescriptorPoolSize ps={VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1};
 VkDescriptorPoolCreateInfo pc={T(DESCRIPTOR_POOL_CREATE_INFO),.maxSets=1,.poolSizeCount=1,.pPoolSizes=&ps};
 RUN(CreateDescriptorPool,dev,&pc,NULL,&pool);
 VkDescriptorSetAllocateInfo sa={T(DESCRIPTOR_SET_ALLOCATE_INFO),.descriptorPool=pool,.descriptorSetCount=1,.pSetLayouts=&layout};
 VkDescriptorSet set;
 RUN(AllocateDescriptorSets,dev,&sa,&set);
 VkDescriptorBufferInfo bi={buf,0,SIZE};
 VkWriteDescriptorSet wr={T(WRITE_DESCRIPTOR_SET),.dstSet=set,.descriptorCount=1,.descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,.pBufferInfo=&bi};
 UpdateDescriptorSets(dev,1,&wr,0,NULL);
 VkPipelineLayoutCreateInfo plc={T(PIPELINE_LAYOUT_CREATE_INFO),.setLayoutCount=1,.pSetLayouts=&layout};
 RUN(CreatePipelineLayout,dev,&plc,NULL,&pl);
 VkShaderModuleCreateInfo sm={T(SHADER_MODULE_CREATE_INFO),.codeSize=sizeof program,.pCode=program};
 RUN(CreateShaderModule,dev,&sm,NULL,&mod);
 VkComputePipelineCreateInfo ci={T(COMPUTE_PIPELINE_CREATE_INFO),.layout=pl,
   .stage={T(PIPELINE_SHADER_STAGE_CREATE_INFO),.stage=VK_SHADER_STAGE_COMPUTE_BIT,.module=mod,.pName="main"}};
 RUN(CreateComputePipelines,dev,VK_NULL_HANDLE,1,&ci,NULL,&pipe);
 VkCommandPoolCreateInfo cc={T(COMMAND_POOL_CREATE_INFO),.queueFamilyIndex=q};
 RUN(CreateCommandPool,dev,&cc,NULL,&cp);
 VkCommandBufferAllocateInfo ca={T(COMMAND_BUFFER_ALLOCATE_INFO),.commandPool=cp,.commandBufferCount=1};
 VkCommandBuffer cb;
 RUN(AllocateCommandBuffers,dev,&ca,&cb);
 VkCommandBufferBeginInfo begin={T(COMMAND_BUFFER_BEGIN_INFO)};
 RUN(BeginCommandBuffer,cb,&begin);
 CmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_COMPUTE,pipe);
 CmdBindDescriptorSets(cb,VK_PIPELINE_BIND_POINT_COMPUTE,pl,0,1,&set,0,NULL);
 CmdDispatch(cb,N/64,1,1);
 VkMemoryBarrier mb={T(MEMORY_BARRIER),.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT,.dstAccessMask=VK_ACCESS_HOST_READ_BIT};
 CmdPipelineBarrier(cb,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&mb,0,NULL,0,NULL);
 RUN(EndCommandBuffer,cb);
 VkSubmitInfo sub={T(SUBMIT_INFO),.commandBufferCount=1,.pCommandBuffers=&cb};
 double times[RUNS];
 for(int i=-3;i<RUNS;i++){
    memset(ptr,0,SIZE);
    double start=now_ms();
    RUN(QueueSubmit,queue,1,&sub,VK_NULL_HANDLE);
    RUN(QueueWaitIdle,queue);
    if(i>=0)times[i]=now_ms()-start;
    for(uint32_t j=0;j<N;j+=i==RUNS-1?1:4093){
       uint32_t x=j+1;
       for(int k=0;k<256;k++){x^=x<<13;x^=x>>17;x^=x<<5;}
       if(((uint32_t*)ptr)[j]!=x)FAIL("FAIL run %d index %u",i+4,j);
    }
 }
 qsort(times,RUNS,sizeof(double),cmp);
 snprintf(msg,sizeof(msg),"PASS  •  15 runs\nMedian %.3f ms   Max %.3f ms\nVulkan %u.%u.%u   driver 0x%x",
 times[7],times[14],VK_VERSION_MAJOR(props.apiVersion),VK_VERSION_MINOR(props.apiVersion),VK_VERSION_PATCH(props.apiVersion),props.driverVersion);
done:
 if(dev){
   if(ptr) CLEAN(UnmapMemory,dev,mem);
   if(cp) CLEAN(DestroyCommandPool,dev,cp,NULL);
   if(pipe) CLEAN(DestroyPipeline,dev,pipe,NULL);
   if(mod) CLEAN(DestroyShaderModule,dev,mod,NULL);
   if(pl) CLEAN(DestroyPipelineLayout,dev,pl,NULL);
   if(pool) CLEAN(DestroyDescriptorPool,dev,pool,NULL);
   if(layout) CLEAN(DestroyDescriptorSetLayout,dev,layout,NULL);
   if(buf) CLEAN(DestroyBuffer,dev,buf,NULL);
   if(mem) CLEAN(FreeMemory,dev,mem,NULL);
   CLEAN(DestroyDevice,dev,NULL);
 }
 if(inst) CLEAN(DestroyInstance,inst,NULL);
 char out[960];snprintf(out,sizeof out,"%s\n%s",name,msg);
 return (*env)->NewStringUTF(env,out);
}
