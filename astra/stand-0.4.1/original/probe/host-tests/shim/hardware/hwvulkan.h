#pragma once
#define HWVULKAN_DEVICE_0 "vk0"
typedef struct hw_device_t hw_device_t;
typedef struct hw_module_t hw_module_t;
struct hw_module_t {const struct {int (*open)(const hw_module_t*,const char*,hw_device_t**);} *methods;};
struct hw_device_t {int (*close)(hw_device_t*);};
typedef struct {hw_device_t common;PFN_vkGetInstanceProcAddr GetInstanceProcAddr;} hwvulkan_device_t;
