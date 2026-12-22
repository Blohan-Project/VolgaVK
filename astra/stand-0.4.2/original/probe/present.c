/* SPDX-License-Identifier: MIT */
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_ANDROID_KHR
#include <vulkan/vulkan.h>
#include <android/native_window_jni.h>
#include <android/log.h>
#include <hardware/hwvulkan.h>
#include <jni.h>
#include <stdatomic.h>
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "trace.h"
#include "cube_vs.h"
#include "cube_fs.h"
#define T(x) .sType=VK_STRUCTURE_TYPE_##x
#define I(x) PFN_vk##x x=(PFN_vk##x)get(instance,"vk"#x);if(!x) STOP("FAIL missing vk%s",#x)
#define D(x) PFN_vk##x x=(PFN_vk##x)gd(device,"vk"#x);if(!x) STOP("FAIL missing vk%s",#x)
#define STOP(...) do{snprintf(msg,sizeof msg,__VA_ARGS__);goto done;}while(0)
#define OK(f,...) do{VkResult code;VK_RET(code,f,__VA_ARGS__);if(code!=VK_SUCCESS)STOP("FAIL vk%s: %d",#f,(int)code);}while(0)
#define FREE(f,...) do{PFN_vk##f del=(PFN_vk##f)gd(device,"vk"#f);if(del){trace_call(#f,0);del(__VA_ARGS__);trace_call(#f,1);}}while(0)
static _Atomic unsigned generation=0;
JNIEXPORT void JNICALL Java_org_aethervk_probe_Main_presentGeneration(JNIEnv *e,jclass c,jint x){
 (void)e;(void)c;atomic_store(&generation,(unsigned)x);
}
static uint64_t mono(void){
 struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint64_t)t.tv_sec*1000000000ull+(uint64_t)t.tv_nsec;
}
static VKAPI_ATTR VkBool32 VKAPI_CALL debug_msg(VkDebugUtilsMessageSeverityFlagBitsEXT s,VkDebugUtilsMessageTypeFlagsEXT t,const VkDebugUtilsMessengerCallbackDataEXT *d,void *p){
 (void)s;(void)t;
 (void)p;
 if(d&&d->pMessage){
  __android_log_write(ANDROID_LOG_WARN,"AetherVK-WsiDebug",d->pMessage);
  trace_debug(d->pMessage);
 }
 return VK_FALSE;
}
static int has(const VkExtensionProperties *e,uint32_t n,const char *name){
 for(uint32_t i=0;i<n;i++)if(!strcmp(e[i].extensionName,name))return 1;
 return 0;
}
static const float vertices[][3]={
 {-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},
 {-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1},
};
static const uint16_t indices[]={0,3,2,0,2,1,4,5,6,4,6,7,0,1,5,0,5,4,3,7,6,3,6,2,0,4,7,0,7,3,1,2,6,1,6,5};
enum{MAX_IMAGES=16,VERT_OFF=256,INDEX_OFF=512};
JNIEXPORT jstring JNICALL Java_org_aethervk_probe_Main_runPresent(JNIEnv *env,jclass cls,jobject surface,jint mode,jint serial,jboolean offscreen){
 (void)cls;
 const int custom=mode>=0;
 const char *backend=custom?"AetherVK HAL":"Штатный Vulkan";
 char msg[460]="FAIL", gpu_name[VK_MAX_PHYSICAL_DEVICE_NAME_SIZE]="—", report[1024]="";
 VkInstance instance=0; VkSurfaceKHR surf=0; VkDevice device=0; VkSwapchainKHR swap=0;
 VkQueue graphics_queue=0,present_queue=0;
 VkDebugUtilsMessengerEXT messenger=0;
 VkImageView views[MAX_IMAGES]={0};VkFramebuffer framebuffers[MAX_IMAGES]={0};
 VkSemaphore drawn[MAX_IMAGES]={0},available=0;
 VkRenderPass renderpass=0;VkPipelineLayout pipeline_layout=0;VkPipeline pipeline=0;VkShaderModule vert=0,frag=0;
 VkDescriptorSetLayout set_layout=0;VkDescriptorPool descriptors=0;
 VkBuffer buffer=0,readback=0;VkDeviceMemory memory=0,readmem=0,imagemem=0;float *mapped=0;
 VkImage offimage=0;uint8_t *pixels=0;unsigned checks=0;uint32_t hashes[2]={0};
 VkCommandPool commands=0;VkFence fence=0;
 PFN_vkGetInstanceProcAddr get=0;PFN_vkGetDeviceProcAddr gd=0;
 hw_device_t *hal=0;
 uint32_t submitted=0,presented=0,acquired=0,suboptimal=0;
 uint64_t elapsed=0;
 ANativeWindow *window=offscreen?NULL:ANativeWindow_fromSurface(env,surface);
 if(!offscreen&&!window) STOP("Surface unavailable");
 static void *loader[2];
 if(!loader[custom])loader[custom]=dlopen(custom?"libvulkan_panfrost.so":"libvulkan.so",RTLD_NOW|RTLD_LOCAL);
 if(!loader[custom]) STOP("FAIL dlopen: %s",dlerror());
 if(custom){
  hw_module_t *m=dlsym(loader[1],"HMI");
  if(!m||!m->methods||!m->methods->open||m->methods->open(m,HWVULKAN_DEVICE_0,&hal)||!hal) STOP("FAIL HAL open");
  get=((hwvulkan_device_t*)hal)->GetInstanceProcAddr;
  void (*profile)(int,unsigned*)=dlsym(loader[1],"aetherProfileV1");
  if(!profile)STOP("FAIL wrong AetherVK library");
  profile(mode,NULL);
 }else get=(PFN_vkGetInstanceProcAddr)dlsym(loader[0],"vkGetInstanceProcAddr");
 if(!get)STOP("FAIL missing Vulkan loader");
 I(EnumerateInstanceExtensionProperties);
 VkExtensionProperties extensions[256];uint32_t n=256;
 OK(EnumerateInstanceExtensionProperties,NULL,&n,extensions);
 if(!offscreen&&(!has(extensions,n,VK_KHR_SURFACE_EXTENSION_NAME)||!has(extensions,n,VK_KHR_ANDROID_SURFACE_EXTENSION_NAME)))
  STOP("SKIP: backend has no VK_KHR_surface / VK_KHR_android_surface. No AetherVK Present was performed.");
 const int debug=has(extensions,n,VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
 const char *ins[]={VK_KHR_SURFACE_EXTENSION_NAME,VK_KHR_ANDROID_SURFACE_EXTENSION_NAME,VK_EXT_DEBUG_UTILS_EXTENSION_NAME};
 VkDebugUtilsMessengerCreateInfoEXT di={T(DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT),
  .messageSeverity=VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT|VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
  .messageType=VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT|VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT|VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
  .pfnUserCallback=debug_msg,.pUserData=msg};
 I(CreateInstance);
 VkApplicationInfo app={T(APPLICATION_INFO),.pApplicationName="AetherVK Present Stand",.apiVersion=VK_API_VERSION_1_1};
 VkInstanceCreateInfo ici={T(INSTANCE_CREATE_INFO),.pNext=debug?&di:NULL,.pApplicationInfo=&app,.enabledExtensionCount=offscreen?(unsigned)debug:(debug?3u:2u),.ppEnabledExtensionNames=offscreen?(debug?ins+2:NULL):ins};
 OK(CreateInstance,&ici,NULL,&instance);
 if(debug){ PFN_vkCreateDebugUtilsMessengerEXT dm=(PFN_vkCreateDebugUtilsMessengerEXT)get(instance,"vkCreateDebugUtilsMessengerEXT");if(dm){VkResult dr;trace_call("CreateDebugUtilsMessengerEXT",0);dr=dm(instance,&di,NULL,&messenger);trace_call("CreateDebugUtilsMessengerEXT",1);if(dr!=VK_SUCCESS)messenger=0;} }
 if(!offscreen){
  I(CreateAndroidSurfaceKHR);
  VkAndroidSurfaceCreateInfoKHR asi={T(ANDROID_SURFACE_CREATE_INFO_KHR),.window=window};
  OK(CreateAndroidSurfaceKHR,instance,&asi,NULL,&surf);
 }
 I(EnumeratePhysicalDevices);I(GetPhysicalDeviceProperties);I(GetPhysicalDeviceQueueFamilyProperties);
 PFN_vkGetPhysicalDeviceSurfaceSupportKHR GetPhysicalDeviceSurfaceSupportKHR=(PFN_vkGetPhysicalDeviceSurfaceSupportKHR)get(instance,"vkGetPhysicalDeviceSurfaceSupportKHR");
 I(EnumerateDeviceExtensionProperties);I(GetPhysicalDeviceMemoryProperties);I(CreateDevice);I(GetDeviceProcAddr);
 VkPhysicalDevice phys[16];n=16;OK(EnumeratePhysicalDevices,instance,&n,phys);
 VkPhysicalDevice gpu=0;uint32_t g=UINT32_MAX,p=UINT32_MAX;
 for(uint32_t j=0;j<n&&!gpu;j++){
  uint32_t en=256;VkResult er;VK_RET(er,EnumerateDeviceExtensionProperties,phys[j],NULL,&en,extensions);
  if(!offscreen&&((er!=VK_SUCCESS&&er!=VK_INCOMPLETE)||!has(extensions,en,VK_KHR_SWAPCHAIN_EXTENSION_NAME)))continue;
  VkQueueFamilyProperties qp[64];uint32_t qn=64;VK_DO(GetPhysicalDeviceQueueFamilyProperties,phys[j],&qn,qp);
  uint32_t x=UINT32_MAX,y=UINT32_MAX;
  for(uint32_t q=0;q<qn;q++){
   VkBool32 supports=offscreen;VkResult sr=VK_SUCCESS;
   if(!offscreen){if(!GetPhysicalDeviceSurfaceSupportKHR)STOP("FAIL missing surface support query");VK_RET(sr,GetPhysicalDeviceSurfaceSupportKHR,phys[j],q,surf,&supports);}
   if(sr!=VK_SUCCESS||!qp[q].queueCount)continue;
   const int gr=(qp[q].queueFlags&VK_QUEUE_GRAPHICS_BIT)!=0;
   if(gr&&supports){x=y=q;break;}
   if(gr&&x==UINT32_MAX)x=q;if(supports&&y==UINT32_MAX)y=q;
  }
  if(x!=UINT32_MAX&&y!=UINT32_MAX){g=x;p=y;gpu=phys[j];}
 }
 if(!gpu)STOP(offscreen?"SKIP: no graphics queue":"SKIP: no graphics/present queues with VK_KHR_swapchain");
 VkPhysicalDeviceProperties prop;VK_DO(GetPhysicalDeviceProperties,gpu,&prop);
 snprintf(gpu_name,sizeof gpu_name,"%s",prop.deviceName);
 VkSurfaceCapabilitiesKHR caps={0};
 VkExtent2D size={480,270};
 VkSurfaceFormatKHR fmt={VK_FORMAT_R8G8B8A8_UNORM,VK_COLOR_SPACE_SRGB_NONLINEAR_KHR};
 if(!offscreen){
 I(GetPhysicalDeviceSurfaceCapabilitiesKHR);I(GetPhysicalDeviceSurfaceFormatsKHR);
 OK(GetPhysicalDeviceSurfaceCapabilitiesKHR,gpu,surf,&caps);
 if(!(caps.supportedUsageFlags&VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT))STOP("SKIP: swapchain color attachment unsupported");
 VkSurfaceFormatKHR fmts[128];n=128;OK(GetPhysicalDeviceSurfaceFormatsKHR,gpu,surf,&n,fmts);
 if(!n)STOP("SKIP: no surface formats");
 fmt=fmts[0];if(fmt.format==VK_FORMAT_UNDEFINED)fmt.format=VK_FORMAT_R8G8B8A8_UNORM;
 for(unsigned i=0;i<n;i++)if(fmts[i].format==VK_FORMAT_R8G8B8A8_UNORM||fmts[i].format==VK_FORMAT_B8G8R8A8_UNORM){fmt=fmts[i];break;}
 size=caps.currentExtent;
 if(size.width==UINT32_MAX){
  int w=ANativeWindow_getWidth(window),h=ANativeWindow_getHeight(window);
  if(w<=0||h<=0)STOP("RECREATE: zero surface extent");
  size=(VkExtent2D){(uint32_t)w,(uint32_t)h};
  if(size.width<caps.minImageExtent.width)size.width=caps.minImageExtent.width;
  if(size.width>caps.maxImageExtent.width)size.width=caps.maxImageExtent.width;
  if(size.height<caps.minImageExtent.height)size.height=caps.minImageExtent.height;
  if(size.height>caps.maxImageExtent.height)size.height=caps.maxImageExtent.height;
 }
 if(!size.width||!size.height)STOP("RECREATE: zero surface extent");
 }
 float priority=1;uint32_t families[]={g,p};const char *ds[]={VK_KHR_SWAPCHAIN_EXTENSION_NAME};
 VkDeviceQueueCreateInfo qi[2]={
  {T(DEVICE_QUEUE_CREATE_INFO),.queueFamilyIndex=g,.queueCount=1,.pQueuePriorities=&priority},
  {T(DEVICE_QUEUE_CREATE_INFO),.queueFamilyIndex=p,.queueCount=1,.pQueuePriorities=&priority}};
 VkDeviceCreateInfo devinfo={T(DEVICE_CREATE_INFO),.queueCreateInfoCount=g==p?1:2,.pQueueCreateInfos=qi,.enabledExtensionCount=offscreen?0u:1u,.ppEnabledExtensionNames=offscreen?NULL:ds};
 gd=GetDeviceProcAddr;OK(CreateDevice,gpu,&devinfo,NULL,&device);
 D(GetDeviceQueue);VK_DO(GetDeviceQueue,device,g,0,&graphics_queue);VK_DO(GetDeviceQueue,device,p,0,&present_queue);
 D(CreateImageView);D(CreateFramebuffer);D(CreateRenderPass);
 D(CreateSemaphore);D(CreateFence);D(CreateShaderModule);D(CreateGraphicsPipelines);D(CreatePipelineLayout);
 D(CreateBuffer);D(GetBufferMemoryRequirements);D(AllocateMemory);D(BindBufferMemory);D(MapMemory);
 D(CreateDescriptorSetLayout);D(CreateDescriptorPool);D(AllocateDescriptorSets);D(UpdateDescriptorSets);
 D(CreateCommandPool);D(AllocateCommandBuffers);D(ResetCommandPool);D(ResetFences);D(WaitForFences);
 D(QueueSubmit);D(BeginCommandBuffer);D(EndCommandBuffer);
 D(CmdBeginRenderPass);D(CmdEndRenderPass);D(CmdBindPipeline);D(CmdBindDescriptorSets);D(CmdBindVertexBuffers);D(CmdBindIndexBuffer);D(CmdDrawIndexed);
 VkImage imgs[MAX_IMAGES]={0};
 PFN_vkAcquireNextImageKHR AcquireNextImageKHR=NULL;
 PFN_vkQueuePresentKHR QueuePresentKHR=NULL;
 PFN_vkCmdCopyImageToBuffer CmdCopyImageToBuffer=NULL;
 PFN_vkCmdPipelineBarrier CmdPipelineBarrier=NULL;
 if(!offscreen){
 D(CreateSwapchainKHR);D(GetSwapchainImagesKHR);
 AcquireNextImageKHR=(PFN_vkAcquireNextImageKHR)gd(device,"vkAcquireNextImageKHR");
 QueuePresentKHR=(PFN_vkQueuePresentKHR)gd(device,"vkQueuePresentKHR");
 if(!AcquireNextImageKHR||!QueuePresentKHR)STOP("FAIL missing swapchain dispatch");
 uint32_t image_count=caps.minImageCount+1;if(caps.maxImageCount&&image_count>caps.maxImageCount)image_count=caps.maxImageCount;
 VkCompositeAlphaFlagsKHR alpha=caps.supportedCompositeAlpha;
 if(!alpha)STOP("SKIP: no supported composite alpha");
 VkSwapchainCreateInfoKHR sci={T(SWAPCHAIN_CREATE_INFO_KHR),.surface=surf,.minImageCount=image_count,.imageFormat=fmt.format,.imageColorSpace=fmt.colorSpace,
   .imageExtent=size,.imageArrayLayers=1,.imageUsage=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,.imageSharingMode=g==p?VK_SHARING_MODE_EXCLUSIVE:VK_SHARING_MODE_CONCURRENT,
   .queueFamilyIndexCount=g==p?0:2,.pQueueFamilyIndices=g==p?NULL:families,.preTransform=caps.currentTransform,
   .compositeAlpha=(VkCompositeAlphaFlagBitsKHR)(alpha&(~alpha+1)),.presentMode=VK_PRESENT_MODE_FIFO_KHR,.clipped=VK_TRUE};
 VkResult sres;VK_RET(sres,CreateSwapchainKHR,device,&sci,NULL,&swap);
 if(sres==VK_ERROR_OUT_OF_DATE_KHR||sres==VK_ERROR_SURFACE_LOST_KHR)STOP("RECREATE vkCreateSwapchainKHR %d",sres);
 if(sres!=VK_SUCCESS)STOP("FAIL vkCreateSwapchainKHR %d",sres);
 n=MAX_IMAGES;OK(GetSwapchainImagesKHR,device,swap,&n,imgs);
 }else{
  D(CreateImage);D(GetImageMemoryRequirements);D(BindImageMemory);
  CmdCopyImageToBuffer=(PFN_vkCmdCopyImageToBuffer)gd(device,"vkCmdCopyImageToBuffer");
  CmdPipelineBarrier=(PFN_vkCmdPipelineBarrier)gd(device,"vkCmdPipelineBarrier");
  if(!CmdCopyImageToBuffer||!CmdPipelineBarrier)STOP("FAIL missing transfer commands");
  VkFormatProperties fp;I(GetPhysicalDeviceFormatProperties);VK_DO(GetPhysicalDeviceFormatProperties,gpu,fmt.format,&fp);
  if(!(fp.optimalTilingFeatures&VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT)||!(fp.optimalTilingFeatures&VK_FORMAT_FEATURE_TRANSFER_SRC_BIT))
   STOP("SKIP: RGBA8 render/readback unsupported");
  VkImageCreateInfo im={T(IMAGE_CREATE_INFO),.imageType=VK_IMAGE_TYPE_2D,.format=fmt.format,.extent={size.width,size.height,1},
    .mipLevels=1,.arrayLayers=1,.samples=VK_SAMPLE_COUNT_1_BIT,.tiling=VK_IMAGE_TILING_OPTIMAL,
    .usage=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT,.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED};
  OK(CreateImage,device,&im,NULL,&offimage);
  VkMemoryRequirements req;VK_DO(GetImageMemoryRequirements,device,offimage,&req);if(!req.memoryTypeBits)STOP("FAIL no image memory");
  VkMemoryAllocateInfo mia={T(MEMORY_ALLOCATE_INFO),.allocationSize=req.size,.memoryTypeIndex=(uint32_t)__builtin_ctz(req.memoryTypeBits)};
  OK(AllocateMemory,device,&mia,NULL,&imagemem);OK(BindImageMemory,device,offimage,imagemem,0);imgs[0]=offimage;n=1;
  VkDeviceSize bytes=(VkDeviceSize)size.width*size.height*4;
  VkBufferCreateInfo rb={T(BUFFER_CREATE_INFO),.size=bytes,.usage=VK_BUFFER_USAGE_TRANSFER_DST_BIT};
  OK(CreateBuffer,device,&rb,NULL,&readback);VK_DO(GetBufferMemoryRequirements,device,readback,&req);
  VkPhysicalDeviceMemoryProperties mp;VK_DO(GetPhysicalDeviceMemoryProperties,gpu,&mp);
  unsigned mt, flags=VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
  for(mt=0;mt<mp.memoryTypeCount;mt++)if((req.memoryTypeBits&(1u<<mt))&&(mp.memoryTypes[mt].propertyFlags&flags)==flags)break;
  if(mt==mp.memoryTypeCount)STOP("SKIP: no host-coherent readback memory");
  mia.allocationSize=req.size;mia.memoryTypeIndex=mt;
  OK(AllocateMemory,device,&mia,NULL,&readmem);OK(BindBufferMemory,device,readback,readmem,0);
  void *rp=NULL;OK(MapMemory,device,readmem,0,bytes,0,&rp);pixels=rp;
 }
 if(!n)STOP("FAIL no swapchain images");
 VkAttachmentDescription attachment={.format=fmt.format,.samples=VK_SAMPLE_COUNT_1_BIT,.loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR,
  .storeOp=VK_ATTACHMENT_STORE_OP_STORE,.stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE,.stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE,
  .initialLayout=VK_IMAGE_LAYOUT_UNDEFINED,.finalLayout=offscreen?VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:VK_IMAGE_LAYOUT_PRESENT_SRC_KHR};
 VkAttachmentReference color={0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
 VkSubpassDescription sp={.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS,.colorAttachmentCount=1,.pColorAttachments=&color};
 VkSubpassDependency dep[2]={{.srcSubpass=VK_SUBPASS_EXTERNAL,.dstSubpass=0,.srcStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
  .dstStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,.dstAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT},
  {.srcSubpass=0,.dstSubpass=VK_SUBPASS_EXTERNAL,.srcStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,.dstStageMask=VK_PIPELINE_STAGE_TRANSFER_BIT,
   .srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,.dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT}};
 VkRenderPassCreateInfo rpi={T(RENDER_PASS_CREATE_INFO),.attachmentCount=1,.pAttachments=&attachment,.subpassCount=1,.pSubpasses=&sp,.dependencyCount=offscreen?2u:1u,.pDependencies=dep};
 OK(CreateRenderPass,device,&rpi,NULL,&renderpass);
 VkSemaphoreCreateInfo si={T(SEMAPHORE_CREATE_INFO)};
 if(!offscreen)OK(CreateSemaphore,device,&si,NULL,&available);
 for(unsigned i=0;i<n;i++){
  VkImageViewCreateInfo iv={T(IMAGE_VIEW_CREATE_INFO),.image=imgs[i],.viewType=VK_IMAGE_VIEW_TYPE_2D,.format=fmt.format,.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1}};
  OK(CreateImageView,device,&iv,NULL,&views[i]);
  VkFramebufferCreateInfo fi={T(FRAMEBUFFER_CREATE_INFO),.renderPass=renderpass,.attachmentCount=1,.pAttachments=&views[i],.width=size.width,.height=size.height,.layers=1};
  OK(CreateFramebuffer,device,&fi,NULL,&framebuffers[i]);if(!offscreen)OK(CreateSemaphore,device,&si,NULL,&drawn[i]);
 }
 VkBufferCreateInfo bi={T(BUFFER_CREATE_INFO),.size=1024,.usage=VK_BUFFER_USAGE_VERTEX_BUFFER_BIT|VK_BUFFER_USAGE_INDEX_BUFFER_BIT|VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT};
 OK(CreateBuffer,device,&bi,NULL,&buffer);
 VkMemoryRequirements req;VK_DO(GetBufferMemoryRequirements,device,buffer,&req);
 VkPhysicalDeviceMemoryProperties mem;VK_DO(GetPhysicalDeviceMemoryProperties,gpu,&mem);
 uint32_t mt;const unsigned required=VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
 for(mt=0;mt<mem.memoryTypeCount;mt++)if((req.memoryTypeBits&(1u<<mt))&&(mem.memoryTypes[mt].propertyFlags&required)==required)break;
 if(mt==mem.memoryTypeCount)STOP("SKIP: no coherent memory for scene");
 VkMemoryAllocateInfo mi={T(MEMORY_ALLOCATE_INFO),.allocationSize=req.size,.memoryTypeIndex=mt};
 OK(AllocateMemory,device,&mi,NULL,&memory);OK(BindBufferMemory,device,buffer,memory,0);
 void *ptr=NULL;OK(MapMemory,device,memory,0,1024,0,&ptr);mapped=ptr;memset(mapped,0,1024);
 memcpy((uint8_t*)mapped+VERT_OFF,vertices,sizeof vertices);memcpy((uint8_t*)mapped+INDEX_OFF,indices,sizeof indices);
 VkDescriptorSetLayoutBinding bind={0,VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,1,VK_SHADER_STAGE_VERTEX_BIT,NULL};
 VkDescriptorSetLayoutCreateInfo dli={T(DESCRIPTOR_SET_LAYOUT_CREATE_INFO),.bindingCount=1,.pBindings=&bind};
 OK(CreateDescriptorSetLayout,device,&dli,NULL,&set_layout);
 VkDescriptorPoolSize ps={VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,1};
 VkDescriptorPoolCreateInfo pi={T(DESCRIPTOR_POOL_CREATE_INFO),.maxSets=1,.poolSizeCount=1,.pPoolSizes=&ps};
 OK(CreateDescriptorPool,device,&pi,NULL,&descriptors);
 VkDescriptorSet set;
 VkDescriptorSetAllocateInfo da={T(DESCRIPTOR_SET_ALLOCATE_INFO),.descriptorPool=descriptors,.descriptorSetCount=1,.pSetLayouts=&set_layout};
 OK(AllocateDescriptorSets,device,&da,&set);
 VkDescriptorBufferInfo info={buffer,0,16};
 VkWriteDescriptorSet dswr={T(WRITE_DESCRIPTOR_SET),.dstSet=set,.descriptorCount=1,.descriptorType=VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,.pBufferInfo=&info};
 VK_DO(UpdateDescriptorSets,device,1,&dswr,0,NULL);
 VkPipelineLayoutCreateInfo pli={T(PIPELINE_LAYOUT_CREATE_INFO),.setLayoutCount=1,.pSetLayouts=&set_layout};
 OK(CreatePipelineLayout,device,&pli,NULL,&pipeline_layout);
 VkShaderModuleCreateInfo sm={T(SHADER_MODULE_CREATE_INFO),.codeSize=sizeof cube_vs,.pCode=cube_vs};
 OK(CreateShaderModule,device,&sm,NULL,&vert);sm.codeSize=sizeof cube_fs;sm.pCode=cube_fs;OK(CreateShaderModule,device,&sm,NULL,&frag);
 VkPipelineShaderStageCreateInfo stages[2]={
  {T(PIPELINE_SHADER_STAGE_CREATE_INFO),.stage=VK_SHADER_STAGE_VERTEX_BIT,.module=vert,.pName="main"},
  {T(PIPELINE_SHADER_STAGE_CREATE_INFO),.stage=VK_SHADER_STAGE_FRAGMENT_BIT,.module=frag,.pName="main"}};
 VkVertexInputBindingDescription vbind={0,12,VK_VERTEX_INPUT_RATE_VERTEX};
 VkVertexInputAttributeDescription attr={0,0,VK_FORMAT_R32G32B32_SFLOAT,0};
 VkPipelineVertexInputStateCreateInfo vi={T(PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO),.vertexBindingDescriptionCount=1,.pVertexBindingDescriptions=&vbind,
   .vertexAttributeDescriptionCount=1,.pVertexAttributeDescriptions=&attr};
 VkPipelineInputAssemblyStateCreateInfo ia={T(PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO),.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
 VkViewport vp={0,0,(float)size.width,(float)size.height,0,1};VkRect2D rect={{0,0},size};
 VkPipelineViewportStateCreateInfo vpi={T(PIPELINE_VIEWPORT_STATE_CREATE_INFO),.viewportCount=1,.pViewports=&vp,.scissorCount=1,.pScissors=&rect};
 VkPipelineRasterizationStateCreateInfo raster={T(PIPELINE_RASTERIZATION_STATE_CREATE_INFO),.cullMode=VK_CULL_MODE_BACK_BIT,.frontFace=VK_FRONT_FACE_COUNTER_CLOCKWISE,.lineWidth=1};
 VkPipelineMultisampleStateCreateInfo ms={T(PIPELINE_MULTISAMPLE_STATE_CREATE_INFO),.rasterizationSamples=VK_SAMPLE_COUNT_1_BIT};
 VkPipelineColorBlendAttachmentState ba={.colorWriteMask=15};
 VkPipelineColorBlendStateCreateInfo bs={T(PIPELINE_COLOR_BLEND_STATE_CREATE_INFO),.attachmentCount=1,.pAttachments=&ba};
 VkGraphicsPipelineCreateInfo gi={T(GRAPHICS_PIPELINE_CREATE_INFO),.stageCount=2,.pStages=stages,.pVertexInputState=&vi,.pInputAssemblyState=&ia,
   .pViewportState=&vpi,.pRasterizationState=&raster,.pMultisampleState=&ms,.pColorBlendState=&bs,.layout=pipeline_layout,.renderPass=renderpass,.basePipelineIndex=-1};
 OK(CreateGraphicsPipelines,device,VK_NULL_HANDLE,1,&gi,NULL,&pipeline);
 VkCommandPoolCreateInfo ci={T(COMMAND_POOL_CREATE_INFO),.queueFamilyIndex=g};
 OK(CreateCommandPool,device,&ci,NULL,&commands);
 VkCommandBuffer cb;
 VkCommandBufferAllocateInfo ai={T(COMMAND_BUFFER_ALLOCATE_INFO),.commandPool=commands,.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY,.commandBufferCount=1};
 OK(AllocateCommandBuffers,device,&ai,&cb);
 VkFenceCreateInfo fe={T(FENCE_CREATE_INFO),.flags=VK_FENCE_CREATE_SIGNALED_BIT};OK(CreateFence,device,&fe,NULL,&fence);
 VkClearValue clear={.color={{.018f,.035f,.065f,1.f}}};
 VkCommandBufferBeginInfo cbinfo={T(COMMAND_BUFFER_BEGIN_INFO),.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
 uint64_t start=mono();
 for(unsigned frames=0,retries=0;frames<(offscreen?32u:240u);){
  if(atomic_load(&generation)!=(unsigned)serial) STOP("STOPPED: surface changed or test stopped");
  OK(WaitForFences,device,1,&fence,VK_TRUE,2000000000ull);
  uint32_t index=0;VkResult ar=VK_SUCCESS;
  if(!offscreen){
  VK_RET(ar,AcquireNextImageKHR,device,swap,125000000ull,available,VK_NULL_HANDLE,&index);
  if(ar==VK_TIMEOUT||ar==VK_NOT_READY){if(++retries<12)continue;STOP("FAIL image acquire timed out");}
  if(ar==VK_ERROR_OUT_OF_DATE_KHR||ar==VK_ERROR_SURFACE_LOST_KHR)STOP("RECREATE acquire %d",ar);
  if(ar!=VK_SUCCESS&&ar!=VK_SUBOPTIMAL_KHR)STOP("FAIL vkAcquireNextImageKHR %d",ar);
  acquired++;suboptimal+=(ar==VK_SUBOPTIMAL_KHR);retries=0;
  if(index>=n)STOP("FAIL driver returned invalid image %u",index);
  }
  mapped[0]=offscreen?(float)frames*.07f:(float)(mono()-start)*1e-9f*1.4f;mapped[1]=(float)size.width/(float)size.height;
  OK(ResetCommandPool,device,commands,0);OK(BeginCommandBuffer,cb,&cbinfo);
  VkRenderPassBeginInfo rb={T(RENDER_PASS_BEGIN_INFO),.renderPass=renderpass,.framebuffer=framebuffers[index],.renderArea=rect,.clearValueCount=1,.pClearValues=&clear};
  VK_DO(CmdBeginRenderPass,cb,&rb,VK_SUBPASS_CONTENTS_INLINE);
  VK_DO(CmdBindPipeline,cb,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline);
  VK_DO(CmdBindDescriptorSets,cb,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline_layout,0,1,&set,0,NULL);
  VkDeviceSize vo=VERT_OFF;VK_DO(CmdBindVertexBuffers,cb,0,1,&buffer,&vo);VK_DO(CmdBindIndexBuffer,cb,buffer,INDEX_OFF,VK_INDEX_TYPE_UINT16);
  VK_DO(CmdDrawIndexed,cb,36,28,0,0,0);VK_DO(CmdEndRenderPass,cb);
  if(offscreen){
   VkBufferImageCopy copy={.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},.imageExtent={size.width,size.height,1}};
   VK_DO(CmdCopyImageToBuffer,cb,offimage,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,readback,1,&copy);
   VkMemoryBarrier mb={T(MEMORY_BARRIER),.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT,.dstAccessMask=VK_ACCESS_HOST_READ_BIT};
   VK_DO(CmdPipelineBarrier,cb,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&mb,0,NULL,0,NULL);
  }
  OK(EndCommandBuffer,cb);
  VkPipelineStageFlags waitstage=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  VkSubmitInfo submit={T(SUBMIT_INFO),.waitSemaphoreCount=offscreen?0u:1u,.pWaitSemaphores=&available,.pWaitDstStageMask=&waitstage,
    .commandBufferCount=1,.pCommandBuffers=&cb,.signalSemaphoreCount=offscreen?0u:1u,.pSignalSemaphores=&drawn[index]};
  OK(ResetFences,device,1,&fence);OK(QueueSubmit,graphics_queue,1,&submit,fence);submitted++;
  if(offscreen){
   OK(WaitForFences,device,1,&fence,VK_TRUE,2000000000ull);
   unsigned visible=0;uint32_t hash=2166136261u;
   for(unsigned i=0;i<size.width*size.height*4;i+=4){
    const uint8_t *px=pixels+i;
    visible+=(px[0]>25||px[1]>30||px[2]>40)&&px[3]>240;
    for(unsigned c=0;c<4;c++)hash=(hash^px[c])*16777619u;
   }
   if(visible<700||visible>size.width*size.height*9/10)STOP("FAIL unexpected scene pixels: %u",visible);
   if(!checks)hashes[0]=hash;hashes[1]=hash;checks++;frames++;elapsed=mono()-start;continue;
  }
  VkPresentInfoKHR pr={T(PRESENT_INFO_KHR),.waitSemaphoreCount=1,.pWaitSemaphores=&drawn[index],.swapchainCount=1,.pSwapchains=&swap,.pImageIndices=&index};
  VkResult pv;VK_RET(pv,QueuePresentKHR,present_queue,&pr);
  if(pv==VK_ERROR_OUT_OF_DATE_KHR||pv==VK_ERROR_SURFACE_LOST_KHR)STOP("RECREATE present %d",pv);
  if(pv!=VK_SUCCESS&&pv!=VK_SUBOPTIMAL_KHR)STOP("FAIL vkQueuePresentKHR %d",pv);
  presented++;frames++;elapsed=mono()-start;suboptimal+=(pv==VK_SUBOPTIMAL_KHR);
  if(pv==VK_SUBOPTIMAL_KHR||ar==VK_SUBOPTIMAL_KHR)STOP("RECREATE suboptimal");
 }
 if(offscreen){
  if(checks!=32||hashes[0]==hashes[1])STOP("FAIL static or incomplete scene");
  STOP("PASS: %u checked frames · %ux%u · checksums %08x → %08x",checks,size.width,size.height,hashes[0],hashes[1]);
 }
 STOP("PASS: 240 accepted presents · %ux%u · FIFO · debug utils %s",size.width,size.height,messenger?"on":"off");
done:
 if(device&&gd){
  PFN_vkDeviceWaitIdle idle=(PFN_vkDeviceWaitIdle)gd(device,"vkDeviceWaitIdle");
  if(idle&&submitted){trace_call("DeviceWaitIdle",0);(void)idle(device);trace_call("DeviceWaitIdle",1);}
  if(fence)FREE(DestroyFence,device,fence,NULL);
  if(commands)FREE(DestroyCommandPool,device,commands,NULL);
  if(available)FREE(DestroySemaphore,device,available,NULL);
  for(unsigned i=0;i<MAX_IMAGES;i++){
   if(drawn[i])FREE(DestroySemaphore,device,drawn[i],NULL);
   if(framebuffers[i])FREE(DestroyFramebuffer,device,framebuffers[i],NULL);
   if(views[i])FREE(DestroyImageView,device,views[i],NULL);
  }
  if(pipeline)FREE(DestroyPipeline,device,pipeline,NULL);
  if(vert)FREE(DestroyShaderModule,device,vert,NULL);if(frag)FREE(DestroyShaderModule,device,frag,NULL);
  if(renderpass)FREE(DestroyRenderPass,device,renderpass,NULL);
  if(pipeline_layout)FREE(DestroyPipelineLayout,device,pipeline_layout,NULL);
  if(descriptors)FREE(DestroyDescriptorPool,device,descriptors,NULL);
  if(set_layout)FREE(DestroyDescriptorSetLayout,device,set_layout,NULL);
  if(mapped)FREE(UnmapMemory,device,memory);
  if(buffer)FREE(DestroyBuffer,device,buffer,NULL);if(memory)FREE(FreeMemory,device,memory,NULL);
  if(pixels)FREE(UnmapMemory,device,readmem);
  if(readback)FREE(DestroyBuffer,device,readback,NULL);if(readmem)FREE(FreeMemory,device,readmem,NULL);
  if(offimage)FREE(DestroyImage,device,offimage,NULL);if(imagemem)FREE(FreeMemory,device,imagemem,NULL);
  if(swap)FREE(DestroySwapchainKHR,device,swap,NULL);
  FREE(DestroyDevice,device,NULL);
 }
 if(instance&&get){
  PFN_vkDestroySurfaceKHR d=(PFN_vkDestroySurfaceKHR)get(instance,"vkDestroySurfaceKHR");if(surf&&d)VK_DO(d,instance,surf,NULL);
  PFN_vkDestroyDebugUtilsMessengerEXT dm=(PFN_vkDestroyDebugUtilsMessengerEXT)get(instance,"vkDestroyDebugUtilsMessengerEXT");if(messenger&&dm)VK_DO(dm,instance,messenger,NULL);
  PFN_vkDestroyInstance dii=(PFN_vkDestroyInstance)get(instance,"vkDestroyInstance");if(dii)VK_DO(dii,instance,NULL);
 }
 if(hal)hal->close(hal);
 if(window)ANativeWindow_release(window);
 snprintf(report,sizeof report,"%s%s | %s\n%s\nacquire %u · submit %u · present %u · suboptimal %u · %.2f s",backend,offscreen?" OFFSCREEN":" WSI",gpu_name,msg,acquired,submitted,presented,suboptimal,(double)elapsed/1e9);
 return (*env)->NewStringUTF(env,report);
}
