#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <vulkan/vulkan_core.h>
#include "extensions.h"
int main(void){
 static VkExtensionProperties e[603];
 const char *a="VK_ANDROID_external_memory_android_hardware_buffer";
 const char *b="VK_EXT_queue_family_foreign";
 strcpy(e[97].extensionName,a); strcpy(e[602].extensionName,b);
 assert(!extension_pos(e,2,a)&&!extension_pos(e,2,b));
 assert(extension_pos(e,603,a)==98 && extension_pos(e,603,b)==603);
 assert(!extension_pos(e,602,b)&&!extension_pos(e,0,b));
 assert(!extension_pos(e,603,"VK_EXT_queue_family"));
 puts("old bound 2: missing; full count 603: AHB 98, foreign 603; absent correctly rejected");
}
