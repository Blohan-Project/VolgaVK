 LOAD(GetPhysicalDeviceImageFormatProperties2);
 LOAD(GetDeviceProcAddr);
 PFN_vkGetAndroidHardwareBufferPropertiesANDROID GetAndroidHardwareBufferPropertiesANDROID=
   (PFN_vkGetAndroidHardwareBufferPropertiesANDROID)GetDeviceProcAddr(dev,"vkGetAndroidHardwareBufferPropertiesANDROID");
 if(!GetAndroidHardwareBufferPropertiesANDROID)FAIL("Missing device command vkGetAndroidHardwareBufferPropertiesANDROID");
 const VkExternalMemoryHandleTypeFlagBits handle=VK_EXTERNAL_MEMORY_HANDLE_TYPE_ANDROID_HARDWARE_BUFFER_BIT_ANDROID;
 VkPhysicalDeviceExternalImageFormatInfo ei={T(PHYSICAL_DEVICE_EXTERNAL_IMAGE_FORMAT_INFO),.handleType=handle};
 VkPhysicalDeviceImageFormatInfo2 fi={T(PHYSICAL_DEVICE_IMAGE_FORMAT_INFO_2),.pNext=&ei,
    .format=img.format,.type=img.imageType,.tiling=img.tiling,.usage=img.usage};
 VkAndroidHardwareBufferUsageANDROID u={T(ANDROID_HARDWARE_BUFFER_USAGE_ANDROID)};
 VkExternalImageFormatProperties ep={T(EXTERNAL_IMAGE_FORMAT_PROPERTIES),.pNext=&u};
 VkImageFormatProperties2 fp={T(IMAGE_FORMAT_PROPERTIES_2),.pNext=&ep};
 RUN(GetPhysicalDeviceImageFormatProperties2,gpu[0],&fi,&fp);
 if(!(ep.externalMemoryProperties.externalMemoryFeatures&VK_EXTERNAL_MEMORY_FEATURE_IMPORTABLE_BIT))
    FAIL("AHB import unavailable");
 AHardwareBuffer_Desc d={.width=W,.height=H,.layers=1,.format=AHARDWAREBUFFER_FORMAT_R8G8B8A8_UNORM,
   .usage=u.androidHardwareBufferUsage|AHARDWAREBUFFER_USAGE_GPU_COLOR_OUTPUT};
 size_t pos=strlen(name);
 snprintf(name+pos,sizeof(name)-pos,"\nAHB requested=0x%llx",(unsigned long long)d.usage);
 int err=AHardwareBuffer_allocate(&d,&ahbuf);
 if(err||!ahbuf)FAIL("AHardwareBuffer_allocate error %d",err);
 AHardwareBuffer_describe(ahbuf,&d);
 pos=strlen(name);
 snprintf(name+pos,sizeof(name)-pos," actual=0x%llx stride=%u",(unsigned long long)d.usage,d.stride);
 VkAndroidHardwareBufferPropertiesANDROID hp={T(ANDROID_HARDWARE_BUFFER_PROPERTIES_ANDROID)};
 RUN(GetAndroidHardwareBufferPropertiesANDROID,dev,ahbuf,&hp);
 if(!hp.memoryTypeBits)FAIL("No compatible AHB memory type");
 VkExternalMemoryImageCreateInfo ex={T(EXTERNAL_MEMORY_IMAGE_CREATE_INFO),.handleTypes=handle};
 img.pNext=&ex;
 RUN(CreateImage,dev,&img,NULL,&images[i]);
 VkMemoryDedicatedAllocateInfo dedicated={T(MEMORY_DEDICATED_ALLOCATE_INFO),.image=images[i]};
 VkImportAndroidHardwareBufferInfoANDROID imp={T(IMPORT_ANDROID_HARDWARE_BUFFER_INFO_ANDROID),
   .pNext=&dedicated,.buffer=ahbuf};
 VkMemoryAllocateInfo ai={T(MEMORY_ALLOCATE_INFO),.pNext=&imp,.allocationSize=hp.allocationSize,
   .memoryTypeIndex=__builtin_ctz(hp.memoryTypeBits)};
 RUN(AllocateMemory,dev,&ai,NULL,&imm[i]);
