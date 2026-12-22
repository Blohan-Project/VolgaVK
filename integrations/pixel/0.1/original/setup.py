from pathlib import Path
p=Path("work/cpp/CMakeLists.txt")
s=p.read_text().split('# Add Fake Input')[0].replace("add_subdirectory(patchelf)","").replace("add_subdirectory(adrenotools)","").replace('        adrenotools','        dl')
p.write_text(s)
p=p.parent/'winlator/vulkan.c'
s=p.read_text().replace('#include "../adrenotools/include/adrenotools/driver.h"','')
s=s[:s.index('static char *get_native_library_dir')]+'''// Pixel edition: settings query the OS. Game selection is per container.
static void init_original_vulkan(void) {
    vulkan_handle = dlopen("libvulkan.so", RTLD_LOCAL | RTLD_NOW);
    __android_log_print(ANDROID_LOG_INFO,"VolgaPixel","Settings: system Vulkan %s",vulkan_handle?"loaded":"unavailable");
}
static void init_vulkan(JNIEnv *env,jobject context,const char *name){init_original_vulkan();}

'''+s[s.index('static VkResult create_instance'):]
p.write_text(s)
