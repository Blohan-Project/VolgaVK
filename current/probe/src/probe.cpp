#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include <jni.h>
#include <dlfcn.h>
#include <cstdio>
#include <cstring>
#include <unistd.h>
#include "shader.h"
#include "atom.h"
#include "xor64.h"
extern "C" JNIEXPORT jint JNICALL Java_org_blohan_vkprobe10_Main_probe(JNIEnv* e,jobject self,jboolean custom,jint atomic){
 auto id=e->GetMethodID(e->GetObjectClass(self),"line","(Ljava/lang/String;)V");
 auto log=[&](const char* fmt,auto... args){char b[640];if constexpr(sizeof...(args)==0)snprintf(b,sizeof b,"%s",fmt);else snprintf(b,sizeof b,fmt,args...);for(char *p=b;*p;++p)if((unsigned char)*p>=127)*p='?';auto s=e->NewStringUTF(b);e->CallVoidMethod(self,id,s);e->DeleteLocalRef(s);};
 const char *lib=custom?"libvulkan_panfrost.so":"libvulkan.so";
 log("-- %s --",lib);
 void* h=dlopen(lib,RTLD_NOW|RTLD_LOCAL);
 if(!h){log("dlopen: %s",dlerror());return 1;}
 auto get=(PFN_vkGetInstanceProcAddr)dlsym(h,custom?"vk_icdGetInstanceProcAddr":"vkGetInstanceProcAddr");
 if(!get){log("No entry: %s",dlerror());return 1;}
 Dl_info info{};dladdr((void*)get,&info);
 if(!info.dli_fname || !strstr(info.dli_fname,lib)){log("Unexpected library");return 1;}
 log("Entry verified: %s",custom?"vk_icdGetInstanceProcAddr":"vkGetInstanceProcAddr");
 VkInstance in{};VkDevice d{};VkBuffer buf{};VkDeviceMemory mem{};VkDescriptorSetLayout sl{};VkPipelineLayout pl{};VkShaderModule sm{};VkPipeline pipe{};VkDescriptorPool pool{};VkCommandPool cp{};VkFence f{};void* ptr=nullptr;int ret=1;
 PFN_vkGetDeviceProcAddr gd=nullptr;
 #define CHECK(x) do{VkResult r=(x);if(r!=VK_SUCCESS){log("%s = %d",#x,(int)r);goto end;}}while(0)
 #define I(n) auto n=(PFN_##n)get(in,#n);if(!n){log("Missing " #n);goto end;}
 #define D(n) auto n=(PFN_##n)gd(d,#n);if(!n){log("Missing " #n);goto end;}
 {
 I(vkCreateInstance)
 VkApplicationInfo a{VK_STRUCTURE_TYPE_APPLICATION_INFO};a.pApplicationName="VolgaVKProbe";a.apiVersion=VK_API_VERSION_1_0;
 VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};ci.pApplicationInfo=&a;
 log("Create instance");CHECK(vkCreateInstance(&ci,nullptr,&in));
 I(vkEnumeratePhysicalDevices) I(vkGetPhysicalDeviceProperties) I(vkGetPhysicalDeviceQueueFamilyProperties) I(vkGetPhysicalDeviceMemoryProperties) I(vkCreateDevice)
 gd=(PFN_vkGetDeviceProcAddr)get(in,"vkGetDeviceProcAddr");if(!gd)goto end;
 uint32_t n=16;VkPhysicalDevice g[16];CHECK(vkEnumeratePhysicalDevices(in,&n,g));if(!n){log("No GPU");goto end;}
 VkPhysicalDeviceProperties props{};vkGetPhysicalDeviceProperties(g[0],&props);
 auto v=props.apiVersion;log("%s / Vulkan %u.%u.%u",props.deviceName,v>>22,(v>>12)&1023,v&4095);
 log("Vendor %04x Device %08x Driver %08x",props.vendorID,props.deviceID,props.driverVersion);
 VkQueueFamilyProperties qs[32];n=32;vkGetPhysicalDeviceQueueFamilyProperties(g[0],&n,qs);uint32_t q=0;while(q<n&&!(qs[q].queueFlags&VK_QUEUE_COMPUTE_BIT))++q;if(q==n){log("No compute queue");goto end;}
 float priority=1;VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};qi.queueFamilyIndex=q;qi.queueCount=1;qi.pQueuePriorities=&priority;
 VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};di.queueCreateInfoCount=1;di.pQueueCreateInfos=&qi;
 log("Create device / queue %u",q);CHECK(vkCreateDevice(g[0],&di,nullptr,&d));
 D(vkGetDeviceQueue) D(vkCreateBuffer) D(vkGetBufferMemoryRequirements) D(vkAllocateMemory) D(vkBindBufferMemory) D(vkMapMemory) D(vkFlushMappedMemoryRanges) D(vkInvalidateMappedMemoryRanges)
 D(vkCreateDescriptorSetLayout) D(vkCreateDescriptorPool) D(vkAllocateDescriptorSets) D(vkUpdateDescriptorSets) D(vkCreatePipelineLayout) D(vkCreateShaderModule) D(vkCreateComputePipelines)
 D(vkCreateCommandPool) D(vkAllocateCommandBuffers) D(vkBeginCommandBuffer) D(vkCmdBindPipeline) D(vkCmdBindDescriptorSets) D(vkCmdDispatch) D(vkCmdPipelineBarrier) D(vkEndCommandBuffer) D(vkCreateFence) D(vkQueueSubmit) D(vkWaitForFences)
 VkQueue queue;vkGetDeviceQueue(d,q,0,&queue);
 const unsigned N=atomic==2?64:atomic?16:4096;VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};bi.size=N*4;bi.usage=VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
 CHECK(vkCreateBuffer(d,&bi,nullptr,&buf));VkMemoryRequirements req;vkGetBufferMemoryRequirements(d,buf,&req);
 VkPhysicalDeviceMemoryProperties mp;vkGetPhysicalDeviceMemoryProperties(g[0],&mp);unsigned t=0;while(t<mp.memoryTypeCount&&(!(req.memoryTypeBits&(1u<<t))||!(mp.memoryTypes[t].propertyFlags&VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)))t++;
 if(t==mp.memoryTypeCount){log("No host visible memory");goto end;}
 VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};ai.allocationSize=req.size;ai.memoryTypeIndex=t;
 CHECK(vkAllocateMemory(d,&ai,nullptr,&mem));CHECK(vkBindBufferMemory(d,buf,mem,0));CHECK(vkMapMemory(d,mem,0,VK_WHOLE_SIZE,0,&ptr));
 auto data=(uint32_t*)ptr;for(unsigned i=0;i<N;i++)data[i]=atomic==2?99999:atomic?123:i+7;
 VkMappedMemoryRange mr{VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE};mr.memory=mem;mr.size=VK_WHOLE_SIZE;CHECK(vkFlushMappedMemoryRanges(d,1,&mr));
 VkDescriptorSetLayoutBinding bind{0,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr};
 VkDescriptorSetLayoutCreateInfo si{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};si.bindingCount=1;si.pBindings=&bind;CHECK(vkCreateDescriptorSetLayout(d,&si,nullptr,&sl));
 VkDescriptorPoolSize ps{bind.descriptorType,1};VkDescriptorPoolCreateInfo dp{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};dp.maxSets=dp.poolSizeCount=1;dp.pPoolSizes=&ps;CHECK(vkCreateDescriptorPool(d,&dp,nullptr,&pool));
 VkDescriptorSetAllocateInfo ds{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};ds.descriptorPool=pool;ds.descriptorSetCount=1;ds.pSetLayouts=&sl;VkDescriptorSet set;CHECK(vkAllocateDescriptorSets(d,&ds,&set));
 VkDescriptorBufferInfo db{buf,0,N*4};VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};w.dstSet=set;w.descriptorCount=1;w.descriptorType=bind.descriptorType;w.pBufferInfo=&db;vkUpdateDescriptorSets(d,1,&w,0,nullptr);
 VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};li.setLayoutCount=1;li.pSetLayouts=&sl;CHECK(vkCreatePipelineLayout(d,&li,nullptr,&pl));
 log("Compile compute shader");VkShaderModuleCreateInfo mi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};mi.pCode=atomic==2?xor64:atomic?atom:shader;mi.codeSize=atomic==2?sizeof xor64:atomic?sizeof atom:sizeof shader;CHECK(vkCreateShaderModule(d,&mi,nullptr,&sm));
 VkComputePipelineCreateInfo pi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};pi.layout=pl;pi.stage.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;pi.stage.stage=VK_SHADER_STAGE_COMPUTE_BIT;pi.stage.module=sm;pi.stage.pName="main";CHECK(vkCreateComputePipelines(d,VK_NULL_HANDLE,1,&pi,nullptr,&pipe));
 VkCommandPoolCreateInfo cpi{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};cpi.queueFamilyIndex=q;CHECK(vkCreateCommandPool(d,&cpi,nullptr,&cp));VkCommandBufferAllocateInfo ca{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};ca.commandPool=cp;ca.commandBufferCount=1;VkCommandBuffer cb;CHECK(vkAllocateCommandBuffers(d,&ca,&cb));
 VkCommandBufferBeginInfo beg{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};CHECK(vkBeginCommandBuffer(cb,&beg));vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_COMPUTE,pipe);vkCmdBindDescriptorSets(cb,VK_PIPELINE_BIND_POINT_COMPUTE,pl,0,1,&set,0,nullptr);vkCmdDispatch(cb,atomic?1:N/64,1,1);
 VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER};mb.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT;mb.dstAccessMask=VK_ACCESS_HOST_READ_BIT;vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&mb,0,nullptr,0,nullptr);CHECK(vkEndCommandBuffer(cb));
 VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};CHECK(vkCreateFence(d,&fi,nullptr,&f));VkSubmitInfo sub{VK_STRUCTURE_TYPE_SUBMIT_INFO};sub.commandBufferCount=1;sub.pCommandBuffers=&cb;
 log("Submit compute");CHECK(vkQueueSubmit(queue,1,&sub,f));log("Wait for GPU");VkResult wait=vkWaitForFences(d,1,&f,VK_TRUE,5000000000ULL);
 if(wait!=VK_SUCCESS){log("Fence error %d. Restart app.",wait);return 1;}
 CHECK(vkInvalidateMappedMemoryRanges(d,1,&mr));unsigned bad=0;for(unsigned i=0;i<N;i++){unsigned expected=atomic==2?((i^1u)+((i&1u)?2000u:1000u)):atomic?(i?123:10):((i+7u)*1664525u+1013904223u)^i;if(data[i]!=expected&&bad++==0)log("Mismatch [%u] got %x expected %x",i,data[i],expected);}
 log("Verified %u / %u",N-bad,N);ret=bad?1:0;
 }
 end:
 #define FREE(n,x) if(x){auto fn=(PFN_##n)gd(d,#n);if(fn)fn(d,x,nullptr);}
 if(d){FREE(vkDestroyFence,f) FREE(vkDestroyCommandPool,cp) FREE(vkDestroyPipeline,pipe) FREE(vkDestroyShaderModule,sm) FREE(vkDestroyPipelineLayout,pl) FREE(vkDestroyDescriptorPool,pool) FREE(vkDestroyDescriptorSetLayout,sl) FREE(vkDestroyBuffer,buf)
 if(ptr){auto u=(PFN_vkUnmapMemory)gd(d,"vkUnmapMemory");if(u)u(d,mem);}
 FREE(vkFreeMemory,mem)
 auto dd=(PFN_vkDestroyDevice)gd(d,"vkDestroyDevice");if(dd)dd(d,nullptr);}
 if(in){auto di=(PFN_vkDestroyInstance)get(in,"vkDestroyInstance");if(di)di(in,nullptr);}
 return ret;
}
