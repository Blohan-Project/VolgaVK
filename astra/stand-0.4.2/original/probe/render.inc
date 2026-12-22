// SPDX-License-Identifier: MIT
// Included in runTest after creation of the queue, host buffer and command pool.
LOAD(CreateImage); LOAD(GetImageMemoryRequirements); LOAD(BindImageMemory);
LOAD(CreateImageView); LOAD(CreateRenderPass); LOAD(CreateFramebuffer);
LOAD(CreateGraphicsPipelines); LOAD(CreateSampler); LOAD(CmdCopyBufferToImage);
LOAD(CmdBeginRenderPass); LOAD(CmdEndRenderPass); LOAD(CmdDraw); LOAD(CmdCopyImageToBuffer);
enum {W=512,H=288,S=64};
VkExtent3D size[2]={{W,H,1},{S,S,1}};
VkImageSubresourceRange range={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
for(int i=0;i<2;i++){
 VkImageCreateInfo img={T(IMAGE_CREATE_INFO),.imageType=VK_IMAGE_TYPE_2D,.format=VK_FORMAT_R8G8B8A8_UNORM,
    .extent=size[i],.mipLevels=1,.arrayLayers=1,.samples=VK_SAMPLE_COUNT_1_BIT,
    .usage=i?(VK_IMAGE_USAGE_TRANSFER_DST_BIT|VK_IMAGE_USAGE_SAMPLED_BIT):
             (VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT)};
 RUN(CreateImage,dev,&img,NULL,&images[i]);
 VK_DO(GetImageMemoryRequirements,dev,images[i],&req);
 if(!req.memoryTypeBits)FAIL("No memory for image");
 ma.allocationSize=req.size;ma.memoryTypeIndex=__builtin_ctz(req.memoryTypeBits);
 RUN(AllocateMemory,dev,&ma,NULL,&imm[i]);
 RUN(BindImageMemory,dev,images[i],imm[i],0);
 VkImageViewCreateInfo vc={T(IMAGE_VIEW_CREATE_INFO),.image=images[i],.viewType=VK_IMAGE_VIEW_TYPE_2D,.format=img.format,.subresourceRange=range};
 RUN(CreateImageView,dev,&vc,NULL,&views[i]);
}
VkSamplerCreateInfo si={T(SAMPLER_CREATE_INFO),.magFilter=VK_FILTER_LINEAR,.minFilter=VK_FILTER_LINEAR};
RUN(CreateSampler,dev,&si,NULL,&sampler);
VkDescriptorImageInfo di={sampler,views[1],VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
wr.pBufferInfo=NULL;wr.pImageInfo=&di;
VK_DO(UpdateDescriptorSets,dev,1,&wr,0,NULL);
VkAttachmentDescription ad={.format=VK_FORMAT_R8G8B8A8_UNORM,.samples=VK_SAMPLE_COUNT_1_BIT,
 .loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR,.storeOp=VK_ATTACHMENT_STORE_OP_STORE,
 .stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE,.stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE,
 .finalLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL};
VkAttachmentReference ref={0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
VkSubpassDescription sp={.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS,.colorAttachmentCount=1,.pColorAttachments=&ref};
VkSubpassDependency dep={.srcSubpass=0,.dstSubpass=VK_SUBPASS_EXTERNAL,
 .srcStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,.srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
 .dstStageMask=VK_PIPELINE_STAGE_TRANSFER_BIT,.dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT};
VkRenderPassCreateInfo ri={T(RENDER_PASS_CREATE_INFO),.attachmentCount=1,.pAttachments=&ad,.subpassCount=1,.pSubpasses=&sp,.dependencyCount=1,.pDependencies=&dep};
RUN(CreateRenderPass,dev,&ri,NULL,&rp);
VkFramebufferCreateInfo fi={T(FRAMEBUFFER_CREATE_INFO),.renderPass=rp,.attachmentCount=1,.pAttachments=views,.width=W,.height=H,.layers=1};
RUN(CreateFramebuffer,dev,&fi,NULL,&fb);
VkShaderModuleCreateInfo sm={T(SHADER_MODULE_CREATE_INFO),.codeSize=sizeof vs,.pCode=vs};
RUN(CreateShaderModule,dev,&sm,NULL,&mod);
sm.codeSize=sizeof fs;sm.pCode=fs;
RUN(CreateShaderModule,dev,&sm,NULL,&frag);
VkPipelineShaderStageCreateInfo stages[2]={
 {T(PIPELINE_SHADER_STAGE_CREATE_INFO),.stage=VK_SHADER_STAGE_VERTEX_BIT,.module=mod,.pName="main"},
 {T(PIPELINE_SHADER_STAGE_CREATE_INFO),.stage=VK_SHADER_STAGE_FRAGMENT_BIT,.module=frag,.pName="main"}};
VkPipelineVertexInputStateCreateInfo vi={T(PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO)};
VkPipelineInputAssemblyStateCreateInfo ia={T(PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO),.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
VkViewport vp={0,0,W,H,0,1};
VkRect2D rect={{0,0},{W,H}};
VkPipelineViewportStateCreateInfo vps={T(PIPELINE_VIEWPORT_STATE_CREATE_INFO),.viewportCount=1,.pViewports=&vp,.scissorCount=1,.pScissors=&rect};
VkPipelineRasterizationStateCreateInfo rs={T(PIPELINE_RASTERIZATION_STATE_CREATE_INFO),.lineWidth=1};
VkPipelineMultisampleStateCreateInfo ms={T(PIPELINE_MULTISAMPLE_STATE_CREATE_INFO),.rasterizationSamples=VK_SAMPLE_COUNT_1_BIT};
VkPipelineColorBlendAttachmentState att={.colorWriteMask=15};
VkPipelineColorBlendStateCreateInfo bs={T(PIPELINE_COLOR_BLEND_STATE_CREATE_INFO),.attachmentCount=1,.pAttachments=&att};
VkGraphicsPipelineCreateInfo gc={T(GRAPHICS_PIPELINE_CREATE_INFO),.stageCount=2,.pStages=stages,
 .pVertexInputState=&vi,.pInputAssemblyState=&ia,.pViewportState=&vps,.pRasterizationState=&rs,
 .pMultisampleState=&ms,.pColorBlendState=&bs,.layout=pl,.renderPass=rp};
double compile=now_ms();
RUN(CreateGraphicsPipelines,dev,VK_NULL_HANDLE,1,&gc,NULL,&pipe);
compile=now_ms()-compile;
for(unsigned y=0;y<S;y++)for(unsigned x=0;x<S;x++)
 ((uint32_t*)ptr)[y*S+x]=(x%32<1 || y%32<1)?0xffe1bd67u:(((x/32)^(y/32))?0xff42201cu:0xff24100du);
RUN(BeginCommandBuffer,cb,&begin);
VkImageMemoryBarrier tr={T(IMAGE_MEMORY_BARRIER),.dstAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT,
 .newLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,.srcQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,
 .dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED,.image=images[1],.subresourceRange=range};
VK_DO(CmdPipelineBarrier,cb,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,NULL,0,NULL,1,&tr);
VkBufferImageCopy region={.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1},.imageExtent=size[1]};
VK_DO(CmdCopyBufferToImage,cb,buf,images[1],tr.newLayout,1,&region);
tr.oldLayout=tr.newLayout;tr.newLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
tr.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;tr.dstAccessMask=VK_ACCESS_SHADER_READ_BIT;
VK_DO(CmdPipelineBarrier,cb,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,0,NULL,0,NULL,1,&tr);
RUN(EndCommandBuffer,cb);
RUN(QueueSubmit,queue,1,&sub,VK_NULL_HANDLE); RUN(QueueWaitIdle,queue);
RUN(ResetCommandPool,dev,cp,0);
RUN(BeginCommandBuffer,cb,&begin);
VkClearValue clear={.color={{0,0,0,0}}};
VkRenderPassBeginInfo rbi={T(RENDER_PASS_BEGIN_INFO),.renderPass=rp,.framebuffer=fb,.renderArea=rect,.clearValueCount=1,.pClearValues=&clear};
VK_DO(CmdBeginRenderPass,cb,&rbi,VK_SUBPASS_CONTENTS_INLINE);
VK_DO(CmdBindPipeline,cb,VK_PIPELINE_BIND_POINT_GRAPHICS,pipe);
VK_DO(CmdBindDescriptorSets,cb,VK_PIPELINE_BIND_POINT_GRAPHICS,pl,0,1,&set,0,NULL);
VK_DO(CmdDraw,cb,3,1,0,0);
VK_DO(CmdEndRenderPass,cb);
region.imageExtent=size[0];
VK_DO(CmdCopyImageToBuffer,cb,images[0],VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,buf,1,&region);
VkMemoryBarrier mb={T(MEMORY_BARRIER),.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT,.dstAccessMask=VK_ACCESS_HOST_READ_BIT};
VK_DO(CmdPipelineBarrier,cb,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&mb,0,NULL,0,NULL);
RUN(EndCommandBuffer,cb);
double frames[15];
for(int i=-3;i<15;i++){
 memset(ptr,0,W*H*4);
 double start=now_ms();
 RUN(QueueSubmit,queue,1,&sub,VK_NULL_HANDLE);
 RUN(QueueWaitIdle,queue);
 if(i>=0) frames[i]=now_ms()-start;
 if(((uint8_t*)ptr)[4*(W*H/2+W/2)+3]!=255)FAIL("FAIL missing pixels");
}
qsort(frames,15,sizeof(double),cmp);
uint8_t *pixels=ptr;
unsigned bright=0,cyan=0,opaque=0;
for(unsigned i=0;i<W*H;i++){
 const uint8_t *px=pixels+i*4;
 bright+=px[0]>225 && px[1]>160;
 cyan+=px[1]>px[0]+38 && px[2]>px[0]+38;
 opaque+=px[3]==255;
}
if(preview && (*env)->GetArrayLength(env,preview)>=W*H*4)
 (*env)->SetByteArrayRegion(env,preview,0,W*H*4,(jbyte*)ptr);
snprintf(msg,sizeof msg,"%s  512x288   median %.3f ms   max %.3f ms\nPipeline %.2f ms   pixels %u/%u/%u",
  opaque==W*H && bright>350 && cyan>3000?"PASS":"FAIL",frames[7],frames[14],compile,opaque,bright,cyan);
goto done;
