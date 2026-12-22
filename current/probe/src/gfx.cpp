#include <math.h>
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cstdarg>
#include <dlfcn.h>
#include <time.h>
#include <unistd.h>
#ifdef __ANDROID__
#include <jni.h>
#include <android/native_window_jni.h>
#endif
#include "vert.h"
#include "frag.h"
#include "envCode.h"
constexpr int W=256,B=W*W*4;
struct Image{VkImage im; VkImageView view;VkDeviceMemory mem;};
struct V{float xyz[3],uv[2];};
struct Push{float x,y,z,w;};
alignas(4) static uint8_t refs[12][B];
static unsigned valid;
struct Test{
 int mode=0,face=0;
 bool skipExtra=false;
 VkFormat df=VK_FORMAT_D16_UNORM;
 VkSampleCountFlagBits ns=VK_SAMPLE_COUNT_1_BIT;
 VkFramebuffer first{};
 VkDescriptorSet next{};
 bool stencil(){return mode==3||mode==4;}

 VkPipeline alpha{};
 Image tmp{};
 bool copying=false;
 int checks=0;
 uint32_t ramp(int x,int y){return 0xff000000u|(x*31u)|(y*29u<<8)|((x+8*y)*4u<<16);}
#ifdef __ANDROID__
 JNIEnv *e; jobject self; jmethodID line;ANativeWindow* window;
#endif
 int shown;bool ready,unsafe,bc,signedRG;int skipped,errors;
 VkInstance inst;VkDevice d;VkPhysicalDevice gpu;VkPhysicalDeviceMemoryProperties mp;VkQueue queue;unsigned q;
 VkCommandPool cmdpool;VkCommandBuffer cmd;VkFence fence;
 VkBuffer buffer;VkDeviceMemory memory;uint8_t *map;VkMappedMemoryRange range;
 Image color,depth,tex;VkDescriptorSetLayout sl;VkDescriptorSet set;VkDescriptorPool pool;VkSampler sampler;
 VkPipelineLayout layout;VkPipeline pipeline;VkShaderModule vs,fs;VkRenderPass pass;VkFramebuffer fb;
 PFN_vkGetDeviceProcAddr gd;
 #include "dispatch.h"
 void say(const char* format,...){
 char b[500];va_list ap;va_start(ap,format);vsnprintf(b,sizeof b,format,ap);va_end(ap);
 #ifdef __ANDROID__
 for(char*p=b;*p;p++)if((unsigned char)*p>126)*p='?';
 auto t=e->NewStringUTF(b);e->CallVoidMethod(self,line,t);e->DeleteLocalRef(t);
 #else
 puts(b);
 #endif
 }
 #define OK(x) do{auto rc=(x);if(rc!=VK_SUCCESS){say("FAIL line %d %s = %d",__LINE__,#x,int(rc));return false;}}while(0)
 #define TRY(x) do{if(!(x))return false;}while(0)
 bool allocate(VkMemoryRequirements r,VkDeviceMemory& m,unsigned flags=0){
 VkMemoryAllocateInfo a{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};a.allocationSize=r.size;
 for(unsigned i=0;i<mp.memoryTypeCount;i++)if((r.memoryTypeBits&(1u<<i))&&((mp.memoryTypes[i].propertyFlags&flags)==flags)){a.memoryTypeIndex=i;OK(vkAllocateMemory(d,&a,nullptr,&m));return true;}
 say("FAIL no memory type");return false;
 }
 bool image(Image &x,VkFormat fmt,unsigned size,unsigned usage,unsigned aspect=VK_IMAGE_ASPECT_COLOR_BIT,unsigned level=0){
 VkImageCreateInfo a{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};a.imageType=VK_IMAGE_TYPE_2D;a.format=fmt;a.extent={size,size,1};a.mipLevels=a.arrayLayers=1+level;a.samples=(&x==&color||&x==&depth)?ns:VK_SAMPLE_COUNT_1_BIT;
 if(mode==7 && &x==&tex){a.arrayLayers=6;a.flags=VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;}
 a.usage=usage;
 OK(vkCreateImage(d,&a,nullptr,&x.im));VkMemoryRequirements r;vkGetImageMemoryRequirements(d,x.im,&r);TRY(allocate(r,x.mem));OK(vkBindImageMemory(d,x.im,x.mem,0));
 VkImageViewCreateInfo b{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};b.viewType=VK_IMAGE_VIEW_TYPE_2D;b.format=fmt;b.image=x.im;b.subresourceRange={aspect,level,1,level,1};
 if(a.flags){b.viewType=VK_IMAGE_VIEW_TYPE_CUBE;b.subresourceRange.layerCount=6;}OK(vkCreateImageView(d,&b,nullptr,&x.view));return true;}
 bool init(bool custom){
 #ifdef __ANDROID__
 const char* name=custom?"libvulkan_panfrost.so":"libvulkan.so";
 #else
 const char* name=custom?"libvulkan_lvp.so":"libvulkan.so.1";
 #endif
 say("Graphics / %s",name);void*h=dlopen(name,RTLD_NOW|RTLD_LOCAL);if(!h){say("%s",dlerror());return false;}
 auto get=(PFN_vkGetInstanceProcAddr)dlsym(h,custom?"vk_icdGetInstanceProcAddr":"vkGetInstanceProcAddr");
 Dl_info inf{};if(!get||!dladdr((void*)get,&inf)||!inf.dli_fname||!strstr(inf.dli_fname,name)){say("Entry mismatch");return false;}
 auto create=(PFN_vkCreateInstance)get(nullptr,"vkCreateInstance");if(!create)return false;
 VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};app.apiVersion=VK_API_VERSION_1_0;app.pApplicationName="VolgaVKGraphics";
 VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};ci.pApplicationInfo=&app;OK(create(&ci,nullptr,&inst));
 #define INST(f) auto f=(PFN_##f)get(inst,#f);if(!f){say("Missing " #f);return false;}
 INST(vkEnumeratePhysicalDevices) INST(vkGetPhysicalDeviceQueueFamilyProperties) INST(vkGetPhysicalDeviceFeatures) INST(vkGetPhysicalDeviceMemoryProperties) INST(vkCreateDevice) INST(vkGetPhysicalDeviceProperties)
 destroy=(PFN_vkDestroyInstance)get(inst,"vkDestroyInstance");fmtprops=(PFN_vkGetPhysicalDeviceFormatProperties)get(inst,"vkGetPhysicalDeviceFormatProperties");
 gd=(PFN_vkGetDeviceProcAddr)get(inst,"vkGetDeviceProcAddr");if(!gd||!destroy||!fmtprops)return false;
 VkPhysicalDevice gs[16];unsigned n=16;OK(vkEnumeratePhysicalDevices(inst,&n,gs));if(!n){say("No GPU");return false;}gpu=gs[0];
 VkPhysicalDeviceProperties props;vkGetPhysicalDeviceProperties(gpu,&props);say("GPU %s / driver %08x",props.deviceName,props.driverVersion);
 if(mode==3)df=VK_FORMAT_D24_UNORM_S8_UINT;
 if(mode==4)df=VK_FORMAT_D32_SFLOAT_S8_UINT;
 if(mode==5)ns=VK_SAMPLE_COUNT_4_BIT;
 INST(vkGetPhysicalDeviceImageFormatProperties)
 if(mode){
  auto supports=[&](VkFormat f,unsigned use){
    VkImageFormatProperties ip{};
    return vkGetPhysicalDeviceImageFormatProperties(gpu,f,VK_IMAGE_TYPE_2D,VK_IMAGE_TILING_OPTIMAL,use,0,&ip)==VK_SUCCESS && (ip.sampleCounts&ns);
  };
  if(!supports(df,VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)||!supports(VK_FORMAT_R8G8B8A8_UNORM,VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|(mode==5?0:VK_IMAGE_USAGE_TRANSFER_SRC_BIT))){
    say("SKIP unsupported format / sample count");skipExtra=true;skipped++;return true;
  }
 }
 VkPhysicalDeviceFeatures feat{},enabled{};vkGetPhysicalDeviceFeatures(gpu,&feat);bc=enabled.textureCompressionBC=feat.textureCompressionBC;
 vkGetPhysicalDeviceMemoryProperties(gpu,&mp);VkQueueFamilyProperties queues[32];n=32;vkGetPhysicalDeviceQueueFamilyProperties(gpu,&n,queues);
 while(q<n&&!(queues[q].queueFlags&VK_QUEUE_GRAPHICS_BIT))q++;if(q==n)return false;
 float p=1;VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};qi.queueCount=1;qi.pQueuePriorities=&p;qi.queueFamilyIndex=q;
 VkDeviceCreateInfo dc{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};dc.pEnabledFeatures=&enabled;dc.queueCreateInfoCount=1;dc.pQueueCreateInfos=&qi;OK(vkCreateDevice(gpu,&dc,nullptr,&d));
 #define LOAD(f) f=(PFN_##f)gd(d,#f);if(!f){say("Missing " #f);return false;}
 #include "load.h"
 ready=true;vkGetDeviceQueue(d,q,0,&queue);
 VkCommandPoolCreateInfo pc{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};pc.queueFamilyIndex=q;pc.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;OK(vkCreateCommandPool(d,&pc,nullptr,&cmdpool));
 VkCommandBufferAllocateInfo ca{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};ca.commandPool=cmdpool;ca.commandBufferCount=1;OK(vkAllocateCommandBuffers(d,&ca,&cmd));
 VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};OK(vkCreateFence(d,&fi,nullptr,&fence));
 VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};bi.size=B+4096;bi.usage=VK_BUFFER_USAGE_VERTEX_BUFFER_BIT|VK_BUFFER_USAGE_INDEX_BUFFER_BIT|VK_BUFFER_USAGE_TRANSFER_SRC_BIT|VK_BUFFER_USAGE_TRANSFER_DST_BIT;
 OK(vkCreateBuffer(d,&bi,nullptr,&buffer));VkMemoryRequirements r;vkGetBufferMemoryRequirements(d,buffer,&r);TRY(allocate(r,memory,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT));OK(vkBindBufferMemory(d,buffer,memory,0));OK(vkMapMemory(d,memory,0,VK_WHOLE_SIZE,0,(void**)&map));range.sType=VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;range.memory=memory;range.size=VK_WHOLE_SIZE;
 auto verts=(V*)map;auto idx=(uint16_t*)(map+1024);
 for(int face=0;face<6;face++){
 for(int j=0;j<4;j++){auto& v=verts[face*4+j];int k=face/2;v.xyz[k]=face%2?1:-1;v.xyz[(k+1)%3]=(j&1)?1:-1;v.xyz[(k+2)%3]=(j&2)?1:-1;v.uv[0]=j&1;v.uv[1]=j>>1;}
 int ix[]={0,1,2,2,1,3};for(int j=0;j<6;j++)idx[face*6+j]=face*4+ix[j];}
 TRY(image(color,VK_FORMAT_R8G8B8A8_UNORM,W,VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|(mode==5?0:VK_IMAGE_USAGE_TRANSFER_SRC_BIT)));
 TRY(image(depth,df,W,VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,VK_IMAGE_ASPECT_DEPTH_BIT|(stencil()?VK_IMAGE_ASPECT_STENCIL_BIT:0)));
 VkAttachmentDescription at[3]{};for(int i=0;i<2;i++){at[i].samples=ns;at[i].loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR;at[i].storeOp=VK_ATTACHMENT_STORE_OP_STORE;at[i].stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;at[i].stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;}
 at[0].format=VK_FORMAT_R8G8B8A8_UNORM;at[0].finalLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;at[1].format=df;if(stencil())at[1].stencilLoadOp=VK_ATTACHMENT_LOAD_OP_CLEAR;at[1].finalLayout=VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
 VkAttachmentReference cr{0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL},dr{1,VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
 VkSubpassDescription sp{};sp.colorAttachmentCount=1;sp.pColorAttachments=&cr;sp.pDepthStencilAttachment=&dr;
 VkAttachmentReference res{2,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
 if(mode==5){
  TRY(image(tmp,VK_FORMAT_R8G8B8A8_UNORM,W,VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT));
  at[2]=at[0];at[2].samples=VK_SAMPLE_COUNT_1_BIT;at[2].loadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  at[0].finalLayout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;sp.pResolveAttachments=&res;
 }
 VkSubpassDependency dep{0,VK_SUBPASS_EXTERNAL,VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,VK_ACCESS_TRANSFER_READ_BIT,0};
 VkRenderPassCreateInfo rp{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};rp.attachmentCount=mode==5?3:2;rp.pAttachments=at;rp.subpassCount=1;rp.pSubpasses=&sp;rp.dependencyCount=1;rp.pDependencies=&dep;OK(vkCreateRenderPass(d,&rp,nullptr,&pass));
 VkImageView views[]={color.view,depth.view,tmp.view};VkFramebufferCreateInfo ff{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};ff.renderPass=pass;ff.attachmentCount=rp.attachmentCount;ff.pAttachments=views;ff.width=ff.height=W;ff.layers=1;OK(vkCreateFramebuffer(d,&ff,nullptr,&fb));
 if(mode==6){
  TRY(image(tmp,VK_FORMAT_R8G8B8A8_UNORM,W,VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_SAMPLED_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT));
  views[0]=tmp.view;OK(vkCreateFramebuffer(d,&ff,nullptr,&first));
 }
 return makepipe();}
 PFN_vkDestroyInstance destroy;PFN_vkGetPhysicalDeviceFormatProperties fmtprops;
 bool makepipe(){
 VkDescriptorSetLayoutBinding bind{0,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr};
 VkDescriptorSetLayoutCreateInfo si{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};si.bindingCount=1;si.pBindings=&bind;OK(vkCreateDescriptorSetLayout(d,&si,nullptr,&sl));
 VkDescriptorPoolSize ps{bind.descriptorType,2};VkDescriptorPoolCreateInfo dp{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};dp.maxSets=2;dp.poolSizeCount=1;dp.pPoolSizes=&ps;OK(vkCreateDescriptorPool(d,&dp,nullptr,&pool));
 VkDescriptorSetAllocateInfo ds{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};ds.descriptorPool=pool;ds.descriptorSetCount=1;ds.pSetLayouts=&sl;OK(vkAllocateDescriptorSets(d,&ds,&set));
 if(mode==6){OK(vkAllocateDescriptorSets(d,&ds,&next));}VkSamplerCreateInfo sc{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};sc.addressModeU=sc.addressModeV=sc.addressModeW=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;OK(vkCreateSampler(d,&sc,nullptr,&sampler));
 VkPushConstantRange push{VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(Push)};
 VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};li.setLayoutCount=1;li.pSetLayouts=&sl;li.pushConstantRangeCount=1;li.pPushConstantRanges=&push;OK(vkCreatePipelineLayout(d,&li,nullptr,&layout));
 VkShaderModuleCreateInfo mc{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};mc.pCode=vertCode;mc.codeSize=sizeof vertCode;OK(vkCreateShaderModule(d,&mc,nullptr,&vs));mc.pCode=mode==7?envCode:fragCode;mc.codeSize=mode==7?sizeof envCode:sizeof fragCode;OK(vkCreateShaderModule(d,&mc,nullptr,&fs));
 VkPipelineShaderStageCreateInfo stages[2]{};for(int i=0;i<2;i++){auto& s=stages[i];s.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;s.stage=i?VK_SHADER_STAGE_FRAGMENT_BIT:VK_SHADER_STAGE_VERTEX_BIT;s.module=i?fs:vs;s.pName="main";}
 VkVertexInputBindingDescription vb{0,sizeof(V),VK_VERTEX_INPUT_RATE_VERTEX};
 VkVertexInputAttributeDescription va[]={{0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R32G32_SFLOAT,12}};
 VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};vi.vertexBindingDescriptionCount=1;vi.pVertexBindingDescriptions=&vb;vi.vertexAttributeDescriptionCount=2;vi.pVertexAttributeDescriptions=va;
 VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};ia.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
 VkViewport vp{0,0,W,W,0,1};VkRect2D rect{{0,0},{W,W}};VkPipelineViewportStateCreateInfo view{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};view.viewportCount=view.scissorCount=1;view.pViewports=&vp;view.pScissors=&rect;
 VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};rs.lineWidth=1;
 VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};ms.rasterizationSamples=ns;
 VkPipelineDepthStencilStateCreateInfo depthstate{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};depthstate.depthTestEnable=depthstate.depthWriteEnable=1;depthstate.depthCompareOp=VK_COMPARE_OP_LESS;
 VkPipelineColorBlendAttachmentState write{};write.colorWriteMask=15;VkPipelineColorBlendStateCreateInfo blend{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};blend.attachmentCount=1;blend.pAttachments=&write;
 VkGraphicsPipelineCreateInfo g{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};g.stageCount=2;g.pStages=stages;g.pVertexInputState=&vi;g.pInputAssemblyState=&ia;g.pViewportState=&view;g.pRasterizationState=&rs;g.pMultisampleState=&ms;g.pDepthStencilState=&depthstate;g.pColorBlendState=&blend;g.layout=layout;g.renderPass=pass;
 if(stencil()){
   depthstate.stencilTestEnable=1;
   depthstate.front=depthstate.back={VK_STENCIL_OP_KEEP,VK_STENCIL_OP_REPLACE,VK_STENCIL_OP_KEEP,VK_COMPARE_OP_ALWAYS,255,255,1};
   rect.extent.width=W/2;
 }
 say("Compile pipeline depth=%d samples=%d",int(df),int(ns));OK(vkCreateGraphicsPipelines(d,VK_NULL_HANDLE,1,&g,nullptr,&pipeline));
 write.blendEnable=VK_TRUE;
 write.srcColorBlendFactor=VK_BLEND_FACTOR_SRC_ALPHA;
 write.dstColorBlendFactor=VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
 write.srcAlphaBlendFactor=VK_BLEND_FACTOR_ONE;
 write.dstAlphaBlendFactor=VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
 depthstate.depthWriteEnable=VK_FALSE;
 if(stencil()){
  rect.extent.width=W;write.blendEnable=0;depthstate.depthWriteEnable=1;
  depthstate.front=depthstate.back={VK_STENCIL_OP_KEEP,VK_STENCIL_OP_KEEP,VK_STENCIL_OP_KEEP,VK_COMPARE_OP_EQUAL,255,0,1};
 }
 OK(vkCreateGraphicsPipelines(d,VK_NULL_HANDLE,1,&g,nullptr,&alpha));return true;}
 bool begin(){OK(vkResetCommandBuffer(cmd,0));VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};OK(vkBeginCommandBuffer(cmd,&bi));return true;}
 bool submit(){OK(vkEndCommandBuffer(cmd));OK(vkResetFences(d,1,&fence));VkSubmitInfo sub{VK_STRUCTURE_TYPE_SUBMIT_INFO};sub.commandBufferCount=1;sub.pCommandBuffers=&cmd;
 OK(vkQueueSubmit(queue,1,&sub,fence));unsafe=true;OK(vkWaitForFences(d,1,&fence,1,5000000000ULL));unsafe=false;return true;}
 bool upload(VkFormat fmt,unsigned sz,unsigned split=0){
 unsigned level=split?1:0;
 TRY(image(tex,fmt,sz<<level,VK_IMAGE_USAGE_SAMPLED_BIT|(copying?VK_IMAGE_USAGE_TRANSFER_SRC_BIT:0)|VK_IMAGE_USAGE_TRANSFER_DST_BIT,VK_IMAGE_ASPECT_COLOR_BIT,level));
 OK(vkFlushMappedMemoryRanges(d,1,&range));TRY(begin());
 VkImageMemoryBarrier ib{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};ib.image=tex.im;ib.srcQueueFamilyIndex=ib.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;ib.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,level,1,level,1};ib.newLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;if(mode==7)ib.subresourceRange.layerCount=6;ib.dstAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;
 vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,nullptr,0,nullptr,1,&ib);
 VkBufferImageCopy copy{};copy.bufferOffset=2048;copy.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,level,level,1};copy.imageExtent={sz,sz,1};
 if(mode==7)copy.imageSubresource.layerCount=6; if(split){
   copy.bufferRowLength=12;copy.imageExtent.width=4;
   vkCmdCopyBufferToImage(cmd,buffer,tex.im,ib.newLayout,1,&copy);
   copy.bufferOffset+=split;copy.imageOffset.x=4;
 }
 vkCmdCopyBufferToImage(cmd,buffer,tex.im,ib.newLayout,1,&copy);
 if(copying){
  tmp=tex;tex={};
  TRY(image(tex,fmt,sz,VK_IMAGE_USAGE_SAMPLED_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT));
  VkImageMemoryBarrier bars[2]={ib,ib};
  bars[0].oldLayout=ib.newLayout;bars[0].newLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
  bars[0].srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;bars[0].dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT;
  bars[1].image=ib.image=tex.im;
  vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,nullptr,0,nullptr,2,bars);
  VkImageCopy regions[4]{};
  for(int j=0;j<4;j++){
    auto &r=regions[j];r.srcSubresource=r.dstSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
    r.srcOffset={(j%2)*4,(j/2)*4,0};r.dstOffset={4-r.srcOffset.x,4-r.srcOffset.y,0};r.extent={4,4,1};
  }
  vkCmdCopyImage(cmd,tmp.im,bars[0].newLayout,tex.im,ib.newLayout,4,regions);
 }
 ib.oldLayout=ib.newLayout;ib.newLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;ib.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;ib.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
 vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,0,nullptr,0,nullptr,1,&ib);TRY(submit());
 VkDescriptorImageInfo info{sampler,tex.view,ib.newLayout};VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};w.dstSet=set;w.descriptorCount=1;w.descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;w.pImageInfo=&info;vkUpdateDescriptorSets(d,1,&w,0,nullptr);
 if(mode==6){info.imageView=tmp.view;w.dstSet=next;vkUpdateDescriptorSets(d,1,&w,0,nullptr);}
 return true;}
 int geometryMode=0;
 bool draw(int frame){
 TRY(begin());VkClearValue c[2]{};c[0].color={{.012f,.032f,.07f,1}};c[1].depthStencil={1,0};
 VkRenderPassBeginInfo rp{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};rp.framebuffer=fb;rp.renderPass=pass;rp.renderArea.extent={W,W};rp.clearValueCount=2;rp.pClearValues=c;
 for(int step=0;step<(mode==6?2:1);step++){
 rp.framebuffer=(mode==6&&!step)?first:fb;
 vkCmdBeginRenderPass(cmd,&rp,VK_SUBPASS_CONTENTS_INLINE);vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline);
 VkDeviceSize off=0;vkCmdBindVertexBuffers(cmd,0,1,&buffer,&off);vkCmdBindIndexBuffer(cmd,buffer,1024,VK_INDEX_TYPE_UINT16);vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,layout,0,1,step?&next:&set,0,nullptr);
 if(stencil()){
  for(int i=0;i<3;i++){
   if(i==1)vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,alpha);
   Push u={0,i==1?0.f:1.f,i==0?.5f:i==1?.2f:.7f,0};
   vkCmdPushConstants(cmd,layout,VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof u,&u);vkCmdDrawIndexed(cmd,6,1,24,0,0);
  }
 }else if(frame>=100){
   for(int i=0;i<48;i++){
     if(i==24)vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,alpha);
     Push u={float((i*7+frame)%13-6)/8.f,float((i*5+frame)%11-5)/7.f,
       i<24?.85f-.014f*i:.44f-.008f*(i-24),i<24?2.f:3.f};
     vkCmdPushConstants(cmd,layout,VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof u,&u);
     vkCmdDrawIndexed(cmd,6,1,24,0,0);
   }
 }else for(int i=0;i<(frame<0?2:1);i++){Push u=frame<0?Push{signedRG?1.f:0.f,i?0.f:1.f,i?.8f:.2f,0}:Push{.5f+frame*.062f,.52f+frame*.019f,0,1};if(mode==7)u.x=float(face);if(mode==6&&step)u.x=2.f;vkCmdPushConstants(cmd,layout,VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof u,&u);if(geometryMode){
    vkCmdBindIndexBuffer(cmd,buffer,1280,VK_INDEX_TYPE_UINT32);
    vkCmdDrawIndexed(cmd,3,1,1,geometryMode,0);
    vkCmdDrawIndexed(cmd,3,1,4,geometryMode,0);
 }else vkCmdDrawIndexed(cmd,frame<0?6:36,1,frame<0?24:0,0,0);}
 vkCmdEndRenderPass(cmd);
 if(mode==6&&!step){
  VkImageMemoryBarrier ib{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};ib.image=tmp.im;
  ib.srcQueueFamilyIndex=ib.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
  ib.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
  ib.oldLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;ib.newLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  ib.srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;ib.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
  VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER};mb.srcAccessMask=mb.dstAccessMask=VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
  auto tests=VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT|VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
  vkCmdPipelineBarrier(cmd,tests|VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,tests|VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,1,&mb,0,nullptr,1,&ib);
 }
 }
 VkBufferImageCopy copy{};copy.bufferOffset=4096;copy.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};copy.imageExtent={W,W,1};
 vkCmdCopyImageToBuffer(cmd,mode==5?tmp.im:color.im,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,buffer,1,&copy);
 VkMemoryBarrier b{VK_STRUCTURE_TYPE_MEMORY_BARRIER};b.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;b.dstAccessMask=VK_ACCESS_HOST_READ_BIT;
 vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&b,0,nullptr,0,nullptr);
 TRY(submit());OK(vkInvalidateMappedMemoryRanges(d,1,&range));return true;}
 void drop(Image& x){if(x.view)vkDestroyImageView(d,x.view,nullptr);if(x.im)vkDestroyImage(d,x.im,nullptr);if(x.mem)vkFreeMemory(d,x.mem,nullptr);x={};}
 void finish(){
 if(unsafe)return;
 if(ready){
 vkDestroyCommandPool(d,cmdpool,nullptr);vkDestroyFence(d,fence,nullptr);vkDestroyPipeline(d,pipeline,nullptr);vkDestroyPipeline(d,alpha,nullptr);if(first)vkDestroyFramebuffer(d,first,nullptr);vkDestroyFramebuffer(d,fb,nullptr);drop(tmp);
 vkDestroyShaderModule(d,vs,nullptr);vkDestroyShaderModule(d,fs,nullptr);vkDestroyPipelineLayout(d,layout,nullptr);vkDestroyDescriptorPool(d,pool,nullptr);vkDestroyDescriptorSetLayout(d,sl,nullptr);vkDestroySampler(d,sampler,nullptr);vkDestroyRenderPass(d,pass,nullptr);
 drop(tex);drop(color);drop(depth);if(map)vkUnmapMemory(d,memory);vkDestroyBuffer(d,buffer,nullptr);vkFreeMemory(d,memory,nullptr);vkDestroyDevice(d,nullptr);}
 if(inst&&destroy)destroy(inst,nullptr);}
 void post(){
 #ifdef __ANDROID__
 if(!window)return;
 ANativeWindow_Buffer b{};
 if(ANativeWindow_lock(window,&b,nullptr))return;
 bool valid=b.format==WINDOW_FORMAT_RGBA_8888&&b.width==W&&b.height==W;
 if(valid)for(int y=0;y<W;y++)memcpy((uint8_t*)b.bits+y*b.stride*4,map+4096+y*W*4,W*4);
 if(!ANativeWindow_unlockAndPost(window)&&valid)shown++;
 #endif
 }
 // Texels stored in RGBA byte order.
 uint32_t checker(int x,int y){return ((x+y)&1)?0xffedcb36u:0xff824120u;}
 static double clockms(){timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000.+t.tv_nsec*1e-6;}
 int compareCube(){
 float c=cosf(.5f),s=sinf(.5f),a=cosf(.52f),b=sinf(.52f);
 float R[3][3]={{c,0,s},{b*s,a,-b*c},{-a*s,b,a*c}};
 int bad=0,count=0,inside=0;
 for(int y=0;y<W;y++)for(int x=0;x<W;x++){
 float dx=((x+.5f)/128-1)/2.05f,dy=((y+.5f)/128-1)/2.05f;
 float o[3],r[3],t=-1e8f,end=1e8f;int axis=0;
 for(int k=0;k<3;k++){o[k]=-4.7f*R[2][k];r[k]=dx*R[0][k]+dy*R[1][k]+R[2][k];if(fabsf(r[k])<1e-7f)r[k]=1e-7f;
 float u=(-1-o[k])/r[k],v=(1-o[k])/r[k];if(u>v){float tmp=u;u=v;v=tmp;}if(u>t){t=u;axis=k;}end=fminf(end,v);}
 if(fabsf(end-t)<.03f)continue;
 uint32_t expected=0xff120803;float light=1;
 if(end>t){
 int k=(axis+1)%3,l=(axis+2)%3;float u=(o[k]+t*r[k]+1)*4,v=(o[l]+t*r[l]+1)*4;
 if(fabsf(u-roundf(u))<.025f||fabsf(v-roundf(v))<.025f)continue;
 expected=checker(int(u),int(v));float dot=(.45f*R[0][axis]-.7f*R[1][axis]-R[2][axis])*(r[axis]>0?-1:1)/sqrtf(1+.45f*.45f+.7f*.7f);
 light=.32f+.68f*fmaxf(dot,0);inside++;}
 count++;auto z=map+4096+4*(x+y*W);for(int h=0;h<4;h++)if(abs((int)z[h]-(int)roundf(((expected>>(8*h))&255)*(h==3?1:light)))>3){bad++;break;}}
 say("Cube CPU ref %d/%d, lit %d",count-bad,count,inside);return bad;}
 bool cube(){
 say("Cube / indexed + lighting");int warm=4,n=60;
 for(int i=0;i<warm;i++)TRY(draw(i));
 double start=clockms();for(int i=0;i<n;i++)TRY(draw(i));double dt=clockms()-start;
 say("256x256 + readback %.2f ms / %.1f fps",dt/n,1000.*n/dt);
 #ifdef __ANDROID__
 if(window&&ANativeWindow_setBuffersGeometry(window,W,W,WINDOW_FORMAT_RGBA_8888)!=0)say("Surface geometry failed");
 #endif
 for(int i=0;i<90;i++){
 double t=clockms();TRY(draw(i));if(!i&&compareCube())errors++;post();
 #ifdef __ANDROID__
 int us=int(22000-(clockms()-t)*1000);if(us>0)usleep(us);
 #endif
 }
 say("Surface CPU post %d/90 %s",shown,shown==90?"PASS":shown?"PARTIAL":"SKIP/FAIL");return true;}
 void compare(int slot,bool custom,const char*name,int tol){
   auto got=map+4096;
   if(!custom){memcpy(refs[slot],got,B);valid|=1u<<slot;say("REF %s %d",name,slot);return;}
   if(!(valid&(1u<<slot))){say("DIFF %s %d SKIP no paired stock",name,slot);skipped++;return;}
   int count=0,peak=0,first=-1;
   for(int i=0;i<B;i+=4){
     int delta=0;
     for(int c=0;c<4;c++){int v=abs(int(got[i+c])-int(refs[slot][i+c]));if(v>delta)delta=v;}
     if(delta>peak)peak=delta;
     if(delta>tol){count++;if(first<0)first=i/4;}
   }
   say("DIFF %s %d %s bad=%d/65536 max=%d tol=%d",name,slot,count?"CHECK":"PASS",count,peak,tol);
   if(count){
     uint32_t a,b;memcpy(&a,refs[slot]+first*4,4);memcpy(&b,got+first*4,4);
     say("First x=%d y=%d stock=%08x custom=%08x",first%W,first/W,a,b);checks++;
   }
 }
 bool extra(bool custom,int id){
 mode=id;
 const char* names[]={"D24S8","D32S8","MSAA 4x resolve","Render to texture","Cubemap reflect"};
 auto name=names[id-3];say("START %s",name);TRY(init(custom));if(skipExtra)return true;
 auto pix=(uint32_t*)(map+2048);
 for(int i=0;i<64;i++)pix[i]=mode==7?0xff100010u+i*41:checker(i%8,i/8);
 TRY(upload(VK_FORMAT_R8G8B8A8_UNORM,mode==7?1:8));
 for(face=0;face<(mode==7?6:mode==6?8:1);face++){
  if(mode==6){for(int j=16;j<20;j++)((V*)map)[j].uv[0]=(j&1)^(face&1);OK(vkFlushMappedMemoryRanges(d,1,&range));}
  TRY(draw(-1));int bad=0;
  for(int i=0;i<W*W;i++){
   int x=i%W,y=i/W;
   unsigned want=stencil()?(x<W/2?0xff000000u:0xff120803u):mode==7?pix[face]:checker((x/32)^((mode==6&&(face&1))?7:0),y/32);
   auto got=((unsigned*)(map+4096))[i];
   if(got!=want && bad++==0)say("Mismatch %d,%d expected=%08x got=%08x",x,y,want,got);
  }
  if(bad)errors++;
  say("%s %d %s bad=%d",name,face,bad?"FAIL":"PASS",bad);
 }
 return !errors;
 }
 bool run(bool custom,bool onlyBC,bool noBC){
 if(!custom)valid=0;
 TRY(init(custom));say("textureCompressionBC = %u",bc);
 VkFormat fmts[]={VK_FORMAT_R8G8B8A8_UNORM,VK_FORMAT_BC1_RGBA_UNORM_BLOCK,VK_FORMAT_BC2_UNORM_BLOCK,VK_FORMAT_BC3_UNORM_BLOCK,VK_FORMAT_BC4_UNORM_BLOCK,VK_FORMAT_BC5_UNORM_BLOCK,VK_FORMAT_BC6H_UFLOAT_BLOCK,VK_FORMAT_BC7_UNORM_BLOCK,VK_FORMAT_BC4_SNORM_BLOCK,VK_FORMAT_BC5_SNORM_BLOCK};
 const char* labels[]={"RGBA8 + depth","BC1","BC2","BC3","BC4 UNORM","BC5 UNORM","BC6H UFLOAT","BC7","BC4 SNORM","BC5 SNORM"};
 for(int k=onlyBC?1:0;k<(noBC?1:10);k++){
 VkFormatProperties props;fmtprops(gpu,fmts[k],&props);
 if((k&&!bc)||!(props.optimalTilingFeatures&VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT)){say("%s SKIP unsupported",labels[k]);if(!k)return false;skipped++;continue;}
 say("Upload %s",labels[k]);uint32_t ref[4]={0xff0000ff,0xff00ff00,0xffff0000,0xffffffff};
 auto pixels=map+2048;memset(pixels,0,256);
 if(!k){for(int i=0;i<64;i++)((uint32_t*)pixels)[i]=checker(i%8,i/8);}
 else for(int j=0;j<4;j++){
 uint8_t* p=pixels+j*((k==1||k==4||k==8)?8:16);
 uint16_t colors[]={0xf800,0x07e0,0x001f,0xffff};uint16_t color16=colors[j];
 if(k<=3){if(k==2){memset(p,0xff,8);p+=8;}if(k==3){p[0]=255;p+=8;}memcpy(p,&color16,2);}
 if(k==4||k==5){p[0]=40+j*63;ref[j]=0xff000000u|p[0];if(k==5){p[8]=245-j*67;ref[j]|=p[8]<<8;}}
 int pos=0;auto bits=[&](unsigned val,int num){for(int a=0;a<num;a++,pos++)p[pos/8]|=((val>>a)&1)<<(pos%8);};
 if(k>=8){
 int r=-96+64*j,g=96-64*j;p[0]=uint8_t(r);if(k==9)p[8]=uint8_t(g);
 ref[j]=0xff000000u|unsigned(roundf((r/127.f*.5f+.5f)*255))|(unsigned(roundf(((k==9?g:0)/127.f*.5f+.5f)*255))<<8);
 }
 if(k==6){bits(3,5);for(int u=0;u<6;u++)bits((ref[j]>>(8*(u%3)))&255?495:0,10);}
 if(k==7){bits(64,7);for(int u=0;u<8;u++)bits((ref[j]>>(8*(u/2)))&255?127:0,7);bits(3,2);}
 }
 signedRG=k>=8;TRY(upload(fmts[k],8));TRY(draw(-1));
 int bad=0;
 for(int y=0;y<W;y++)for(int x=0;x<W;x++){
 uint32_t expected=k?ref[(y/128)*2+x/128]:checker(x/32,y/32);
 auto actual=map+4096+(y*W+x)*4;
 for(int c=0;c<4;c++)if(abs((int)actual[c]-int((expected>>(8*c))&255))>2){
 if(!bad)say("First diff (%d,%d) RGBA %02x%02x%02x%02x expected %02x%02x%02x%02x",x,y,actual[0],actual[1],actual[2],actual[3],expected&255,(expected>>8)&255,(expected>>16)&255,expected>>24);
 bad++;break;}
 }
 say("%s %s %d/65536",labels[k],bad?"FAIL":"PASS",W*W-bad);if(bad)errors++;
 if(!k){
   TRY(cube());
   int failed=0;
   for(int j=0;j<16;j++){
     geometryMode=(j&1)?16:-4;
     for(int ix=16;ix<20;ix++)((V*)map)[ix].uv[0]=(ix&1)^((j+1)&1);
     auto indices=(uint32_t*)(map+1280);
     for(int t=0;t<6;t++)indices[t+1]=((uint16_t*)(map+1024))[24+t]-geometryMode;
     OK(vkFlushMappedMemoryRanges(d,1,&range));TRY(draw(-1));
     for(int i=0;i<W*W;i++)if(((uint32_t*)(map+4096))[i]!=checker(((i%W)/32)^(((j+1)&1)?7:0),(i/W)/32)){
       if(!failed)say("Index mismatch frame=%d base=%d pixel=%d",j,geometryMode,i);
       failed++;break;
     }
   }
   geometryMode=0;
   say("Dynamic vertex + index32 / split draws / signed vertexOffset %s %d/16",failed?"FAIL":"PASS",16-failed);
   if(failed)errors++;
   say("Stress perspective / indexed depth");
   for(int j=0;j<4;j++){TRY(draw(9+j*11));compare(j,custom,"perspective",2);}
   say("Stress 48 draws / alpha / discard / depth / shader");
   for(int j=0;j<6;j++){TRY(draw(100+j));compare(4+j,custom,"blend",3);}
 }
 drop(tex);
 if(k<=3){
   if(!k)for(int i=0;i<64;i++)((uint32_t*)pixels)[i]=ramp(i%8,i/8);
   say("Copy quadrants %s",labels[k]);copying=true;
   TRY(upload(fmts[k],8));copying=false;TRY(draw(-1));
   int wrong=0;
   for(int y=0;y<W;y++)for(int x=0;x<W;x++){
     uint32_t want=k?ref[3-(y/128)*2-x/128]:ramp((x/32)^4,(y/32)^4);
     for(int c=0;c<4;c++)if(abs(int(map[4096+4*(y*W+x)+c])-int((want>>(8*c))&255))>2){wrong++;break;}
   }
   say("ImageCopy %s %s bad=%d",labels[k],wrong?"FAIL":"PASS",wrong);if(wrong)errors++;
   if(!k)compare(10,custom,"copy",2);
   drop(tmp);drop(tex);
 }
 if(k==4||k==5)for(int padded=0;padded<2;padded++){
   const int channels=k-3, bytes=8*channels;
   uint8_t ref8[64][4]={};
   memset(pixels,0xcd,256);
   for(int j=0;j<4;j++)for(int c=0;c<channels;c++){
     int a=213-9*j,b=23+7*c;
     if((j+c)%2){int tmp=a;a=b;b=tmp;}
     uint64_t bits64=a|(b<<8);
     for(int t=0;t<16;t++){
       int i=(t+3*c+j)%8;
       bits64|=uint64_t(i)<<(16+3*t);
       int den=a>b?7:5;
       int v=i==0?a:i==1?b:(den==5&&i>=6)?(i==7?255:0):
           ((den+1-i)*a+(i-1)*b+den/2)/den;
       int idx=(j/2*4+t/4)*8+j%2*4+t%4;
       ref8[idx][c]=v;ref8[idx][3]=255;
     }
     memcpy(pixels+(j+padded*(j/2))*bytes+c*8,&bits64,8);
   }
   TRY(upload(fmts[k],8,padded?bytes:0));TRY(draw(-1));
   int mismatches=0;
   for(int y=0;y<W;y++)for(int x=0;x<W;x++){
     auto got=map+4096+(y*W+x)*4;
     auto want=ref8[(y/32)*8+x/32];
     for(int c=0;c<4;c++)if(abs(int(got[c])-int(want[c]))>2){
       if(!mismatches)say("Mismatch x=%d y=%d c=%d got=%d expected=%d",x,y,c,got[c],want[c]);
       mismatches++;break;
     }
   }
   say("%s %s %s %d/65536",labels[k],padded?"split pitch12 mip1 layer1":"selectors",mismatches?"FAIL":"PASS",W*W-mismatches);
   if(mismatches)errors++;
   drop(tex);
 }
 }
 if(custom){valid=0;say("Frames needing review %d",checks);}
 say("Graphics failed tests %d / skipped %d",errors,skipped);return !errors;}
};
#ifdef __ANDROID__
extern "C" JNIEXPORT jint JNICALL Java_org_blohan_vkprobe10_Main_graphics(JNIEnv*e,jobject self,jboolean custom,jobject surface,jint sub){
 Test x{};x.e=e;x.self=self;x.line=e->GetMethodID(e->GetObjectClass(self),"line","(Ljava/lang/String;)V");
 if(surface)x.window=ANativeWindow_fromSurface(e,surface);
 bool ok=sub>=3?x.extra(custom,sub):x.run(custom,sub==1,sub==2);x.finish();if(x.window)ANativeWindow_release(x.window);return !ok?1:x.checks?3:x.skipped?2:0;
}
#else
int main(int argc,char**){int failed=0;for(int id=3;id<=7;id++){Test x{};failed+=!x.extra(false,id);x.finish();}Test t{};bool ok=t.run(false,false,false);t.finish();
 if(argc>1){Test b{};ok=b.run(true,false,false)&&ok;b.finish();}return ok&&!failed?0:1;}
#endif
