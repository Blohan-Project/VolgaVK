// Run each generated decoder in a separate process on Mesa lavapipe.
#include <vulkan/vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#define OK(call) do {VkResult res=(call); if(res){fprintf(stderr,"%d: %d\n",__LINE__,res); return 1;}}while(0)
#define TYPE(t) .sType=VK_STRUCTURE_TYPE_##t
int main(int argc,char**argv){
 assert(argc==2);
 int rg=strstr(argv[1],"decoder_rg8sn")!=NULL, vol=strstr(argv[1],"_3d.")!=NULL;
 VkInstance inst;
 VkApplicationInfo app={TYPE(APPLICATION_INFO),.apiVersion=VK_API_VERSION_1_1};
 OK(vkCreateInstance(&(VkInstanceCreateInfo){TYPE(INSTANCE_CREATE_INFO),.pApplicationInfo=&app},0,&inst));
 VkPhysicalDevice gpu;uint32_t n=1;OK(vkEnumeratePhysicalDevices(inst,&n,&gpu));
 VkPhysicalDeviceProperties props;vkGetPhysicalDeviceProperties(gpu,&props);
 printf("%s %s ",props.deviceName,argv[1]);
 VkDevice dev; float priority=1;
 VkDeviceQueueCreateInfo qc={TYPE(DEVICE_QUEUE_CREATE_INFO),.queueCount=1,.pQueuePriorities=&priority};
 VkPhysicalDeviceFeatures feat={.shaderStorageImageExtendedFormats=1};
 OK(vkCreateDevice(gpu,&(VkDeviceCreateInfo){TYPE(DEVICE_CREATE_INFO),.queueCreateInfoCount=1,.pQueueCreateInfos=&qc,.pEnabledFeatures=&feat},0,&dev));
 VkQueue q;vkGetDeviceQueue(dev,0,0,&q);
 VkImage im[2]; VkDeviceMemory mem[2]; unsigned char *ptr[2]; VkSubresourceLayout l[2];
 VkDescriptorImageInfo imgs[2]={0};VkDescriptorSetLayoutBinding bind[2]={0};
 VkDescriptorPoolSize sz[2];VkImageMemoryBarrier b[2]={0};
 VkPhysicalDeviceMemoryProperties mp;vkGetPhysicalDeviceMemoryProperties(gpu,&mp);
 for(int i=0;i<2;i++){
  VkFormat f=i?(rg?VK_FORMAT_R8G8_SNORM:VK_FORMAT_R8_SNORM):(rg?VK_FORMAT_R32G32B32A32_UINT:VK_FORMAT_R32G32_UINT);
  VkImageCreateInfo ci={TYPE(IMAGE_CREATE_INFO),.imageType=vol?VK_IMAGE_TYPE_3D:VK_IMAGE_TYPE_2D,
   .format=f,.extent={i?8:2,i?8:2,vol?2:1},.mipLevels=1,.arrayLayers=vol?1:2,.samples=1,.tiling=VK_IMAGE_TILING_LINEAR,
   .usage=i?VK_IMAGE_USAGE_STORAGE_BIT:VK_IMAGE_USAGE_SAMPLED_BIT,.initialLayout=VK_IMAGE_LAYOUT_PREINITIALIZED};
  OK(vkCreateImage(dev,&ci,0,&im[i]));
  VkMemoryRequirements mr;vkGetImageMemoryRequirements(dev,im[i],&mr);
  unsigned idx=0;
  while(idx<mp.memoryTypeCount && (!(mr.memoryTypeBits&(1u<<idx))||(mp.memoryTypes[idx].propertyFlags&6)!=6))idx++;
  assert(idx<mp.memoryTypeCount);
  OK(vkAllocateMemory(dev,&(VkMemoryAllocateInfo){TYPE(MEMORY_ALLOCATE_INFO),.allocationSize=mr.size,.memoryTypeIndex=idx},0,&mem[i]));
  OK(vkBindImageMemory(dev,im[i],mem[i],0));
  void *p;OK(vkMapMemory(dev,mem[i],0,VK_WHOLE_SIZE,0,&p));memset(p,i?33:0,mr.size);
  vkGetImageSubresourceLayout(dev,im[i],&(VkImageSubresource){.aspectMask=1},&l[i]);
  ptr[i]=(unsigned char*)p+l[i].offset;
  VkImageSubresourceRange range={1,0,1,0,ci.arrayLayers};
  OK(vkCreateImageView(dev,&(VkImageViewCreateInfo){TYPE(IMAGE_VIEW_CREATE_INFO),.image=im[i],.viewType=vol?VK_IMAGE_VIEW_TYPE_3D:VK_IMAGE_VIEW_TYPE_2D_ARRAY,.format=f,.subresourceRange=range},0,&imgs[i].imageView));
  imgs[i].imageLayout=VK_IMAGE_LAYOUT_GENERAL;
  b[i]=(VkImageMemoryBarrier){TYPE(IMAGE_MEMORY_BARRIER),.srcAccessMask=VK_ACCESS_HOST_WRITE_BIT,
    .dstAccessMask=i?VK_ACCESS_SHADER_WRITE_BIT:VK_ACCESS_SHADER_READ_BIT,.oldLayout=VK_IMAGE_LAYOUT_PREINITIALIZED,
    .newLayout=VK_IMAGE_LAYOUT_GENERAL,.srcQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.image=im[i],.subresourceRange=range};
  sz[i]=(VkDescriptorPoolSize){i?VK_DESCRIPTOR_TYPE_STORAGE_IMAGE:VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,1};
  bind[i]=(VkDescriptorSetLayoutBinding){i,sz[i].type,1,VK_SHADER_STAGE_COMPUTE_BIT,0};
 }
 for(int z=0;z<2;z++)for(int y=0;y<2;y++)for(int x=0;x<2;x++){
  unsigned char *v=ptr[0]+z*(vol?l[0].depthPitch:l[0].arrayPitch)+y*l[0].rowPitch+x*8*(1+rg);
  v[0]=10+x+2*y+4*z;
  if(rg)v[8]=-(int)v[0];
 }
 VkDescriptorSetLayout sl;OK(vkCreateDescriptorSetLayout(dev,&(VkDescriptorSetLayoutCreateInfo){TYPE(DESCRIPTOR_SET_LAYOUT_CREATE_INFO),.bindingCount=2,.pBindings=bind},0,&sl));
 VkDescriptorPool pool;OK(vkCreateDescriptorPool(dev,&(VkDescriptorPoolCreateInfo){TYPE(DESCRIPTOR_POOL_CREATE_INFO),.maxSets=1,.poolSizeCount=2,.pPoolSizes=sz},0,&pool));
 VkDescriptorSet ds;OK(vkAllocateDescriptorSets(dev,&(VkDescriptorSetAllocateInfo){TYPE(DESCRIPTOR_SET_ALLOCATE_INFO),.descriptorPool=pool,.descriptorSetCount=1,.pSetLayouts=&sl},&ds));
 for(int i=0;i<2;i++)vkUpdateDescriptorSets(dev,1,&(VkWriteDescriptorSet){TYPE(WRITE_DESCRIPTOR_SET),.dstSet=ds,.dstBinding=i,.descriptorCount=1,.descriptorType=sz[i].type,.pImageInfo=imgs+i},0,0);
 VkPipelineLayout pl; VkPushConstantRange range={VK_SHADER_STAGE_COMPUTE_BIT,0,32};
 OK(vkCreatePipelineLayout(dev,&(VkPipelineLayoutCreateInfo){TYPE(PIPELINE_LAYOUT_CREATE_INFO),.setLayoutCount=1,.pSetLayouts=&sl,.pushConstantRangeCount=1,.pPushConstantRanges=&range},0,&pl));
 FILE*f=fopen(argv[1],"rb");assert(f);fseek(f,0,SEEK_END);size_t len=ftell(f);rewind(f);uint32_t *code=malloc(len);assert(fread(code,1,len,f)==len);fclose(f);
 VkShaderModule sm;OK(vkCreateShaderModule(dev,&(VkShaderModuleCreateInfo){TYPE(SHADER_MODULE_CREATE_INFO),.codeSize=len,.pCode=code},0,&sm));free(code);
 VkPipeline pipe;OK(vkCreateComputePipelines(dev,0,1,&(VkComputePipelineCreateInfo){TYPE(COMPUTE_PIPELINE_CREATE_INFO),.layout=pl,.stage={TYPE(PIPELINE_SHADER_STAGE_CREATE_INFO),.stage=VK_SHADER_STAGE_COMPUTE_BIT,.module=sm,.pName="main"}},0,&pipe));
 VkCommandPool cp;OK(vkCreateCommandPool(dev,&(VkCommandPoolCreateInfo){TYPE(COMMAND_POOL_CREATE_INFO)},0,&cp));
 VkCommandBuffer cb;OK(vkAllocateCommandBuffers(dev,&(VkCommandBufferAllocateInfo){TYPE(COMMAND_BUFFER_ALLOCATE_INFO),.commandPool=cp,.commandBufferCount=1},&cb));
 OK(vkBeginCommandBuffer(cb,&(VkCommandBufferBeginInfo){TYPE(COMMAND_BUFFER_BEGIN_INFO)}));
 vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_HOST_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,0,0,0,0,0,2,b);
 vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_COMPUTE,pipe);
 vkCmdBindDescriptorSets(cb,VK_PIPELINE_BIND_POINT_COMPUTE,pl,0,1,&ds,0,0);
 int pc[8]={0,0,0,rg?3:1,0,7,5,-1};vkCmdPushConstants(cb,pl,VK_SHADER_STAGE_COMPUTE_BIT,0,32,pc);
 vkCmdDispatch(cb,1,1,2);
 VkMemoryBarrier mb={TYPE(MEMORY_BARRIER),.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT,.dstAccessMask=VK_ACCESS_HOST_READ_BIT};
 vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&mb,0,0,0,0);
 OK(vkEndCommandBuffer(cb));
 OK(vkQueueSubmit(q,1,&(VkSubmitInfo){TYPE(SUBMIT_INFO),.commandBufferCount=1,.pCommandBuffers=&cb},0));OK(vkQueueWaitIdle(q));
 for(int z=0;z<2;z++)for(int y=0;y<8;y++)for(int x=0;x<8;x++)for(int c=0;c<=rg;c++){
  int actual=(int8_t)ptr[1][z*(vol?l[1].depthPitch:l[1].arrayPitch)+y*l[1].rowPitch+x*(1+rg)+c];
  int expected=x<7&&y<5?(10+x/4+2*(y/4)+4*z)*(c?-1:1):33;
  if(actual!=expected){fprintf(stderr,"mismatch %d %d %d %d: %d != %d\n",x,y,z,c,actual,expected);return 1;}
 }
 vkDestroyCommandPool(dev,cp,0);vkDestroyPipeline(dev,pipe,0);vkDestroyShaderModule(dev,sm,0);vkDestroyPipelineLayout(dev,pl,0);
 vkDestroyDescriptorPool(dev,pool,0);vkDestroyDescriptorSetLayout(dev,sl,0);
 for(int i=0;i<2;i++){vkDestroyImageView(dev,imgs[i].imageView,0);vkDestroyImage(dev,im[i],0);vkUnmapMemory(dev,mem[i]);vkFreeMemory(dev,mem[i],0);}
 vkDestroyDevice(dev,0);vkDestroyInstance(inst,0);puts("PASS");return 0;
}
