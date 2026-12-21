bool decode(int n){
 Image a{},b{};
 TRY(image(a,n==1?VK_FORMAT_R32G32_UINT:VK_FORMAT_R32G32B32A32_UINT,2,VK_IMAGE_USAGE_SAMPLED_BIT|VK_IMAGE_USAGE_TRANSFER_DST_BIT));
 TRY(image(b,n==1?VK_FORMAT_R8_UNORM:VK_FORMAT_R8G8_UNORM,8,VK_IMAGE_USAGE_STORAGE_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT));
 VkDescriptorSetLayoutBinding bs[2]={{0,VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,1,VK_SHADER_STAGE_COMPUTE_BIT},{1,VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1,VK_SHADER_STAGE_COMPUTE_BIT}};
 VkDescriptorSetLayoutCreateInfo ci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};ci.bindingCount=2;ci.pBindings=bs;
 VkDescriptorSetLayout sl;OK(vkCreateDescriptorSetLayout(d,&ci,0,&sl));
 VkDescriptorPoolSize sizes[]={{bs[0].descriptorType,1},{bs[1].descriptorType,1}};
 VkDescriptorPoolCreateInfo pc{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};pc.poolSizeCount=2;pc.pPoolSizes=sizes;pc.maxSets=1;
 VkDescriptorPool pool;OK(vkCreateDescriptorPool(d,&pc,0,&pool));
 VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};ai.descriptorPool=pool;ai.pSetLayouts=&sl;ai.descriptorSetCount=1;
 VkDescriptorSet ds;OK(vkAllocateDescriptorSets(d,&ai,&ds));
 for(int j=0;j<2;j++){
 VkDescriptorImageInfo ii{0,j?b.view:a.view,VK_IMAGE_LAYOUT_GENERAL};
 VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};w.dstSet=ds;w.dstBinding=j;w.descriptorCount=1;w.descriptorType=bs[j].descriptorType;w.pImageInfo=&ii;vkUpdateDescriptorSets(d,1,&w,0,0);}
 VkPushConstantRange pr{VK_SHADER_STAGE_COMPUTE_BIT,0,32};
 VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};li.pSetLayouts=&sl;li.setLayoutCount=1;li.pPushConstantRanges=&pr;li.pushConstantRangeCount=1;
 VkPipelineLayout pl;OK(vkCreatePipelineLayout(d,&li,0,&pl));
 uint32_t data[16384];FILE*f=fopen(n==1?"bc4.spv":"bc5.spv","rb");if(!f)return false;
 VkShaderModuleCreateInfo mi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};mi.codeSize=fread(data,1,sizeof data,f);fclose(f);mi.pCode=data;
 VkShaderModule sm;OK(vkCreateShaderModule(d,&mi,0,&sm));
 VkComputePipelineCreateInfo cp{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};cp.layout=pl;cp.stage={VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};cp.stage.module=sm;cp.stage.stage=VK_SHADER_STAGE_COMPUTE_BIT;cp.stage.pName="main";
 VkPipeline pp;OK(((PFN_vkCreateComputePipelines)gd(d,"vkCreateComputePipelines"))(d,0,1,&cp,0,&pp));
 for(int round=0;round<2;round++){
 unsigned char expected[128]={};
 for(int j=0;j<4;j++)for(int c=0;c<n;c++){
 int u=c?245-j*67:40+j*63,v=round?255-u:0;
 uint64_t bits=u|(v<<8);
 for(int i=0;i<16;i++){
 int k=round?i%8:0;
 bits|=uint64_t(k)<<(16+3*i);
 int den=u>v?7:5;
 int x=k==0?u:k==1?v:den==5&&k>5?255*(k-6):((den+1-k)*u+(k-1)*v+den/2)/den;
 expected[((j/2*4+i/4)*8+j%2*4+i%4)*n+c]=x;}
 memcpy(map+2048+8*(j*n+c),&bits,8);}
 OK(vkFlushMappedMemoryRanges(d,1,&range));TRY(begin());
 auto barrier=[&](Image x,VkImageLayout old,VkAccessFlags src,VkAccessFlags dst){
 VkImageMemoryBarrier z{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};z.image=x.im;z.oldLayout=old;z.newLayout=VK_IMAGE_LAYOUT_GENERAL;z.srcAccessMask=src;z.dstAccessMask=dst;z.srcQueueFamilyIndex=z.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;z.subresourceRange={1,0,1,0,1};
 vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,0,0,0,0,0,1,&z);};
 barrier(a,VK_IMAGE_LAYOUT_UNDEFINED,0,VK_ACCESS_TRANSFER_WRITE_BIT);barrier(b,VK_IMAGE_LAYOUT_UNDEFINED,0,VK_ACCESS_SHADER_WRITE_BIT);
 VkBufferImageCopy r{};r.bufferOffset=2048;r.imageSubresource={1,0,0,1};r.imageExtent={2,2,1};
 vkCmdCopyBufferToImage(cmd,buffer,a.im,VK_IMAGE_LAYOUT_GENERAL,1,&r);
 barrier(a,VK_IMAGE_LAYOUT_GENERAL,VK_ACCESS_TRANSFER_WRITE_BIT,VK_ACCESS_SHADER_READ_BIT);
 vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,pp);vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,pl,0,1,&ds,0,0);
 int args[]={0,0,0,0,0,8,8,-1};vkCmdPushConstants(cmd,pl,VK_SHADER_STAGE_COMPUTE_BIT,0,32,args);
 ((PFN_vkCmdDispatch)gd(d,"vkCmdDispatch"))(cmd,1,1,1);
 barrier(b,VK_IMAGE_LAYOUT_GENERAL,VK_ACCESS_SHADER_WRITE_BIT,VK_ACCESS_TRANSFER_READ_BIT);
 r.bufferOffset=4096;r.imageExtent={8,8,1};vkCmdCopyImageToBuffer(cmd,b.im,VK_IMAGE_LAYOUT_GENERAL,buffer,1,&r);
 TRY(submit());OK(vkInvalidateMappedMemoryRanges(d,1,&range));
 int err=0;for(int i=0;i<64*n;i++)if(abs(int(map[4096+i])-int(expected[i]))>(round?1:0))err++;
 say("BC%d shader round %d errors %d / %d",3+n,round,err,64*n);if(err)return false;}
 drop(a);drop(b);vkDestroyPipeline(d,pp,0);vkDestroyPipelineLayout(d,pl,0);vkDestroyShaderModule(d,sm,0);vkDestroyDescriptorPool(d,pool,0);vkDestroyDescriptorSetLayout(d,sl,0);return true;}
