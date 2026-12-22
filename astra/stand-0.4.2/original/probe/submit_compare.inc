/* SPDX-License-Identifier: MIT
 * Included from compute.inc after the original benchmark is idle.
 * Isolate command-buffer grouping from QueueSubmit count; the same four
 * independent chunks are written in each arm and the same final host barrier is used.
 */
enum { CHUNKS=4, TESTS=3, SAMPLES=15, SLICE=N/CHUNKS, BYTES=SLICE*sizeof(uint32_t) };
char grouping[640]="\nSUBMIT A/B SKIP";
if (propSboAlign && BYTES % propSboAlign)
   snprintf(grouping,sizeof grouping,"\nSUBMIT A/B SKIP: storage offset alignment %llu",(unsigned long long)propSboAlign);
else {
 VkDescriptorPoolSize cps={VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,CHUNKS};
 VkDescriptorPoolCreateInfo cpi={T(DESCRIPTOR_POOL_CREATE_INFO),.maxSets=CHUNKS,.poolSizeCount=1,.pPoolSizes=&cps};
 RUN(CreateDescriptorPool,dev,&cpi,NULL,&groupPool);
 VkDescriptorSetLayout layouts[CHUNKS]={layout,layout,layout,layout};
 VkDescriptorSet chunkSet[CHUNKS];
 VkDescriptorSetAllocateInfo cai={T(DESCRIPTOR_SET_ALLOCATE_INFO),.descriptorPool=groupPool,.descriptorSetCount=CHUNKS,.pSetLayouts=layouts};
 RUN(AllocateDescriptorSets,dev,&cai,chunkSet);
 VkDescriptorBufferInfo chunk[CHUNKS];
 VkWriteDescriptorSet writes[CHUNKS];
 for(unsigned i=0;i<CHUNKS;++i){
   chunk[i]=(VkDescriptorBufferInfo){buf,i*(VkDeviceSize)BYTES,BYTES};
   writes[i]=(VkWriteDescriptorSet){T(WRITE_DESCRIPTOR_SET),.dstSet=chunkSet[i],.descriptorCount=1,.descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,.pBufferInfo=&chunk[i]};
 }
 VK_DO(UpdateDescriptorSets,dev,CHUNKS,writes,0,NULL);

 VkCommandBuffer single=0,split[CHUNKS];
 VkCommandBufferAllocateInfo cab={T(COMMAND_BUFFER_ALLOCATE_INFO),.commandPool=cp,.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY,.commandBufferCount=1};
 RUN(AllocateCommandBuffers,dev,&cab,&single);
 cab.commandBufferCount=CHUNKS;
 RUN(AllocateCommandBuffers,dev,&cab,split);
 const VkMemoryBarrier toHost={T(MEMORY_BARRIER),.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT,.dstAccessMask=VK_ACCESS_HOST_READ_BIT};
 const VkCommandBufferBeginInfo cbegin={T(COMMAND_BUFFER_BEGIN_INFO)};

 RUN(BeginCommandBuffer,single,&cbegin);
 VK_DO(CmdBindPipeline,single,VK_PIPELINE_BIND_POINT_COMPUTE,pipe);
 for(unsigned i=0;i<CHUNKS;++i){
   VK_DO(CmdBindDescriptorSets,single,VK_PIPELINE_BIND_POINT_COMPUTE,pl,0,1,&chunkSet[i],0,NULL);
   VK_DO(CmdDispatch,single,SLICE/64,1,1);
 }
 VK_DO(CmdPipelineBarrier,single,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&toHost,0,NULL,0,NULL);
 RUN(EndCommandBuffer,single);
 for(unsigned i=0;i<CHUNKS;++i){
   RUN(BeginCommandBuffer,split[i],&cbegin);
   VK_DO(CmdBindPipeline,split[i],VK_PIPELINE_BIND_POINT_COMPUTE,pipe);
   VK_DO(CmdBindDescriptorSets,split[i],VK_PIPELINE_BIND_POINT_COMPUTE,pl,0,1,&chunkSet[i],0,NULL);
   VK_DO(CmdDispatch,split[i],SLICE/64,1,1);
   if(i==CHUNKS-1) VK_DO(CmdPipelineBarrier,split[i],VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&toHost,0,NULL,0,NULL);
   RUN(EndCommandBuffer,split[i]);
 }
 // Precompute expected results outside the timed region. Workgroup output
 // starts at j=0 in each descriptor slice; validate every word every sample.
 uint32_t *want=malloc(BYTES);
 if(!want) FAIL("FAIL submit benchmark host allocation");
 for(uint32_t j=0;j<SLICE;++j){
   uint32_t x=j+1;
   for(unsigned k=0;k<256;k++){x^=x<<13;x^=x>>17;x^=x<<5;}
   want[j]=x;
 }
 expectedGroups=want;
 VkSubmitInfo one={T(SUBMIT_INFO),.commandBufferCount=1,.pCommandBuffers=&single};
 VkSubmitInfo merged={T(SUBMIT_INFO),.commandBufferCount=CHUNKS,.pCommandBuffers=split};
 VkSubmitInfo separate[CHUNKS];
 for(unsigned i=0;i<CHUNKS;++i) separate[i]=(VkSubmitInfo){T(SUBMIT_INFO),.commandBufferCount=1,.pCommandBuffers=&split[i]};
 double submit_ms[TESTS][SAMPLES]={{0}},wait_ms[TESTS][SAMPLES]={{0}},full_ms[TESTS][SAMPLES]={{0}};
 // Rotate arm order each round after three warmup rounds to reduce drift.
 for(int round=-3;round<SAMPLES;++round){
   for(int k=0;k<TESTS;++k){
     int arm=(round+3+k)%TESTS;
     memset(ptr,0,SIZE);
     double start=now_ms();
     if(arm==0){RUN(QueueSubmit,queue,1,&one,VK_NULL_HANDLE);}
     else if(arm==1){RUN(QueueSubmit,queue,1,&merged,VK_NULL_HANDLE);}
     else for(unsigned i=0;i<CHUNKS;++i){RUN(QueueSubmit,queue,1,&separate[i],VK_NULL_HANDLE);}
     double sent=now_ms();
     RUN(QueueWaitIdle,queue);
     double end=now_ms();
     if(round>=0){
       submit_ms[arm][round]=sent-start;
       wait_ms[arm][round]=end-sent;
       full_ms[arm][round]=end-start;
     }
     for(unsigned i=0;i<CHUNKS;++i){
       if(memcmp((uint8_t*)ptr+i*BYTES,want,BYTES))
          FAIL("FAIL submit benchmark data: case %d, round %d, slice %u",arm,round+4,i);
     }
   }
 }
 free(expectedGroups);expectedGroups=NULL;
 const char *label[TESTS]={"1 submit / 1 CB","1 submit / 4 CB","4 submit / 4 CB"};
 size_t written=(size_t)snprintf(grouping,sizeof grouping,"\nSUBMIT A/B PASS · 15 samples/arm · equal work\n");
 for(unsigned i=0;i<TESTS;++i){
   qsort(submit_ms[i],SAMPLES,sizeof(double),cmp);qsort(wait_ms[i],SAMPLES,sizeof(double),cmp);qsort(full_ms[i],SAMPLES,sizeof(double),cmp);
   int count=snprintf(grouping+written,sizeof grouping-written,
      "%s: CPU %.3f/%.3f · wait %.3f · total %.3f/%.3f ms\n",
      label[i],submit_ms[i][7],submit_ms[i][13],wait_ms[i][7],full_ms[i][7],full_ms[i][13]);
   if(count<0||(size_t)count>=sizeof grouping-written)break;
   written+=(size_t)count;
 }
}
