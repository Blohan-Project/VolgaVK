"""Compile the actual PanVK copy, sync and unmap routines with small host fixtures."""
import pathlib,subprocess,tempfile,sys
s=pathlib.Path(sys.argv[1]).read_text()
def routine(name):
    a=s.index('static void\n'+name+'(')
    return s[a:s.index('\n}',a)+2]+'\n'
code=r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#define PANVK_MAX_PLANES 3
#define ASSERTED
#define DRM_FORMAT_MOD_LINEAR 0
#define DRM_FORMAT_MOD_ARM_16X16_BLOCK_U_INTERLEAVED 1
#define VK_HOST_IMAGE_COPY_MEMCPY_BIT 1
#define PAN_INTERLEAVE_NONE 0
#define DIV_ROUND_UP(x,y) (((x)+(y)-1)/(y))
typedef unsigned VkHostImageCopyFlags, VkFormat;
typedef struct {unsigned aspectMask,mipLevel,baseArrayLayer,layerCount;} VkImageSubresourceLayers;
typedef struct {unsigned x,y,z;} Offset;
typedef struct {VkImageSubresourceLayers srcSubresource,dstSubresource; Offset srcOffset,dstOffset;struct {unsigned width,height,depth;} extent;} VkImageCopy2;
struct pan_image_slice_layout {uint64_t offset_B,size_B; struct {unsigned row_stride_B,surface_stride_B;} tiled_or_linear;};
struct pan_image_layout {uint64_t array_stride_B;struct pan_image_slice_layout slices[3];};
struct pan_kmod_bo {int unused;};
struct mem {struct pan_kmod_bo *bo;};
struct panvk_image_plane {struct {struct pan_image_layout layout;} plane;uint64_t mem_offset;struct mem *mem;};
struct panvk_image {struct {unsigned drm_format_mod,format,samples;} vk;struct panvk_image_plane planes[3];};
enum pipe_format {RGBA=1};
enum pan_kmod_bo_sync_type {FLUSH};
struct util_format_description {struct {unsigned width,height,bits;} block;};
static struct util_format_description fmt={{1,1,32}};
#define panvk_plane_index(img,m) ((m)-1)
#define vk_format_get_aspect_format(f,a) (f)
#define vk_format_to_pipe_format(f) (f)
#define util_format_description(f) ((void)(f),&fmt)
#define vk_image_subresource_layer_count(img,r) ((r)->layerCount)
#define pan_store_tiled_image(d,s,...) ((void)(s),abort())
#define pan_load_tiled_image(d,s,...) ((void)(d),abort())
#define pan_copy_tiled_image(...) abort()
static int maps;
#define os_munmap(p,len) (++maps,0)
static uint64_t sync_offset;
#define pan_kmod_queue_bo_map_sync(bo,o,p,n,t) (sync_offset=(o))
''' + routine('panvk_copy_image_to_image') + routine('image_sync_subres') + routine('munmap_planes') + r'''
static int fails;
static void check(bool ok,const char *name) {
 printf("%s %s\n",ok?"PASS":"FAIL",name); fails+=!ok;
}
int main(void) {
 unsigned char a[8192], b[8192], ref[8192];
 for(unsigned i=0;i<sizeof(a);i++) a[i]=(i*19+i/29)%251;
 struct panvk_image src={.vk={0,1,1}},dst=src;
 for(unsigned k=0;k<2;k++){
  struct pan_image_layout *sl=&src.planes[k].plane.layout,*dl=&dst.planes[k].plane.layout;
  sl->array_stride_B=1024;dl->array_stride_B=1536;
  sl->slices[1]=(struct pan_image_slice_layout){512,128,{32,128}};
  dl->slices[1]=(struct pan_image_slice_layout){768,192,{48,192}};
  sl->slices[0]=(struct pan_image_slice_layout){0,256,{64,256}};
  dl->slices[0]=sl->slices[0];
 }
 for(unsigned n=0;n<4;n++) {
  unsigned m=n%2,layer=n/2,aspect=1+m;
  VkImageCopy2 r={{aspect,m,layer,1},{aspect,m,2*layer,1},{1,1,0},{2,0,0},{3,2,1}};
  memset(b,255,sizeof(b));memcpy(ref,b,sizeof(b));
  for(int y=0;y<2;y++)memcpy(ref+3072*layer+768*m+8+y*(m?48:64),
    a+1024*layer+512*m+4+(y+1)*(m?32:64),12);
  panvk_copy_image_to_image(&dst,NULL,b,&src,NULL,a,&r,0);
  check(!memcmp(b,ref,sizeof(b)),(const char*[]){"base","unequal row pitch + mip offsets","array stride","second plane + mip + array"}[n]);
 }
 VkImageSubresourceLayers sr={1,1,2,1};
 src.planes[0].mem_offset=1ull<<32;
 image_sync_subres(&src,a,&sr,FLUSH);
 check(sync_offset==(1ull<<32)+2560,"64-bit sync offset");
 void *ptrs[]={a,a,b};
 munmap_planes(&src,ptrs);
 check(maps==2&&!ptrs[0]&&!ptrs[1]&&!ptrs[2],"unmap shared plane once");
 return fails;
}
'''
with tempfile.TemporaryDirectory() as d:
    subprocess.run(['cc','-std=gnu11','-Wall','-Werror','-O2','-x','c','-','-o',d+'/check'],input=code,text=True,check=True)
    sys.exit(subprocess.run([d+'/check']).returncode)
