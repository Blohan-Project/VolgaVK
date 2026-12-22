// SPDX-License-Identifier: MIT
VkShaderModuleCreateInfo sm={T(SHADER_MODULE_CREATE_INFO),.codeSize=sizeof program,.pCode=program};
RUN(CreateShaderModule,dev,&sm,NULL,&mod);
VkComputePipelineCreateInfo ci={T(COMPUTE_PIPELINE_CREATE_INFO),.layout=pl,
   .stage={T(PIPELINE_SHADER_STAGE_CREATE_INFO),.stage=VK_SHADER_STAGE_COMPUTE_BIT,.module=mod,.pName="main"}};
double build=now_ms();
RUN(CreateComputePipelines,dev,VK_NULL_HANDLE,1,&ci,NULL,&pipe);
build=now_ms()-build;
LOAD(CreateQueryPool); LOAD(CmdResetQueryPool); LOAD(CmdWriteTimestamp); LOAD(GetQueryPoolResults);
unsigned bits=families[q].timestampValidBits;
if(bits && props.limits.timestampPeriod>0){
   VkQueryPoolCreateInfo qi={T(QUERY_POOL_CREATE_INFO),.queryType=VK_QUERY_TYPE_TIMESTAMP,.queryCount=2};
   if(CreateQueryPool(dev,&qi,NULL,&qp)!=VK_SUCCESS)qp=0;
}
uint64_t mask=bits>=64?UINT64_MAX:((1ull<<bits)-1);
double med[3],worst[3],submit_med[3],gpu_times[RUNS];
int samples=0;
unsigned before[6]={0},after[6]={0};
for(int phase=0;phase<3;phase++){
 RUN(ResetCommandPool,dev,cp,0);
 RUN(BeginCommandBuffer,cb,&begin);
 if(phase){
    if(phase==2 && qp){
       VK_DO(CmdResetQueryPool,cb,qp,0,2);
       VK_DO(CmdWriteTimestamp,cb,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,qp,0);
    }
    VK_DO(CmdBindPipeline,cb,VK_PIPELINE_BIND_POINT_COMPUTE,pipe);
    VK_DO(CmdBindDescriptorSets,cb,VK_PIPELINE_BIND_POINT_COMPUTE,pl,0,1,&set,0,NULL);
    for(int rep=0;rep<(phase==1?1:4);rep++){
       if(rep){
          VkMemoryBarrier waw={T(MEMORY_BARRIER),.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT,.dstAccessMask=VK_ACCESS_SHADER_WRITE_BIT};
          VK_DO(CmdPipelineBarrier,cb,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,0,1,&waw,0,NULL,0,NULL);
       }
       VK_DO(CmdDispatch,cb,N/64,1,1);
    }
    if(phase==2 && qp)VK_DO(CmdWriteTimestamp,cb,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,qp,1);
    VkMemoryBarrier mb={T(MEMORY_BARRIER),.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT,.dstAccessMask=VK_ACCESS_HOST_READ_BIT};
    VK_DO(CmdPipelineBarrier,cb,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&mb,0,NULL,0,NULL);
 }
 RUN(EndCommandBuffer,cb);
 double times[RUNS],submission[RUNS];
 for(int i=-3;i<RUNS;i++){
    if(profile && phase==1 && i==0)profile(-1,before);
    if(phase)memset(ptr,0,SIZE);
    double start=now_ms();
    RUN(QueueSubmit,queue,1,&sub,VK_NULL_HANDLE);
    double sent=now_ms();
    RUN(QueueWaitIdle,queue);
    double end=now_ms();
    if(i>=0){times[i]=end-start;submission[i]=sent-start;}
    if(!phase)continue;
    if(i>=0 && phase==2 && qp){
       uint64_t ticks[2]={0};
       VkResult status;VK_RET(status,GetQueryPoolResults,dev,qp,0,2,sizeof ticks,ticks,8,VK_QUERY_RESULT_64_BIT);
       double elapsed=((ticks[1]-ticks[0])&mask)*props.limits.timestampPeriod*1e-6;
       if(status==VK_SUCCESS && elapsed>0 && elapsed<=times[i]+0.05)
          gpu_times[samples++]=elapsed/4;
    }
    for(uint32_t j=0;j<N;j+=i==RUNS-1?1:4093){
       uint32_t x=j+1;
       for(int k=0;k<256;k++){x^=x<<13;x^=x>>17;x^=x<<5;}
       if(((uint32_t*)ptr)[j]!=x)FAIL("FAIL phase %d run %d index %u",phase,i+4,j);
    }
 }
 if(profile && phase==1)profile(-1,after);
 if(phase==1){
    // Exercise a marker with a binary fence after real compute. Check data
    // before QueueWaitIdle so it cannot mask an early fence signal.
    LOAD(CreateFence); LOAD(WaitForFences); LOAD(ResetFences);
    VkFenceCreateInfo fci={T(FENCE_CREATE_INFO)};
    RUN(CreateFence,dev,&fci,NULL,&fence);
    VkSubmitInfo marker={T(SUBMIT_INFO)};
    for(int run=0;run<12;run++){
       memset(ptr,0,SIZE);
       RUN(QueueSubmit,queue,1,&sub,VK_NULL_HANDLE);
       VkResult ret=QueueSubmit(queue,1,&marker,fence);
       if(ret==VK_SUCCESS)ret=WaitForFences(dev,1,&fence,VK_TRUE,3000000000ull);
       if(ret!=VK_SUCCESS){
          QueueWaitIdle(queue);
          FAIL("FAIL marker %d VkResult %d",run,ret);
       }
       for(uint32_t j=run;j<N;j+=1021){
          uint32_t x=j+1;
          for(int k=0;k<256;k++){x^=x<<13;x^=x>>17;x^=x<<5;}
          if(((uint32_t*)ptr)[j]!=x){
             QueueWaitIdle(queue);
             FAIL("FAIL early fence %d at %u",run,j);
          }
       }
       RUN(ResetFences,dev,1,&fence);
    }
 }
 qsort(times,RUNS,sizeof(double),cmp); qsort(submission,RUNS,sizeof(double),cmp);
 med[phase]=times[RUNS/2];worst[phase]=times[RUNS-1];submit_med[phase]=submission[RUNS/2];
}
#include "submit_compare.inc"
char stamp[64]="n/a",stats[144]="";
if(samples){qsort(gpu_times,samples,sizeof(double),cmp);snprintf(stamp,sizeof stamp,"%.3f ms (%d/15)",gpu_times[samples/2],samples);}
if(profile)snprintf(stats,sizeof stats,"\nCSF mode %u   polls timed out %u\nBatches %u   timeout %u   GPU event %u   reuse %u",
 after[0],after[1]-before[1],after[3]-before[3],after[2]-before[2],after[4]-before[4],after[5]-before[5]);
snprintf(msg,sizeof msg,"PASS   x1 %.3f ms   max %.3f ms\nEmpty %.3f ms   submit %.3f ms\nx4 / op %.3f ms   GPU / op %s\nFence 12/12   Pipeline (first in run) %.2f ms   Vulkan %u.%u.%u%s%s",
 med[1],worst[1],med[0],submit_med[1],med[2]/4,stamp,build,VK_VERSION_MAJOR(props.apiVersion),VK_VERSION_MINOR(props.apiVersion),VK_VERSION_PATCH(props.apiVersion),stats,grouping);
