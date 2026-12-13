#include <X11/Xlib.h>

#include "vulkan.h"
#include "library.h"
#include "print.h"
#include "main.h"

typedef enum {
    VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO = 1,
    VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR = 1000004000,
} VkStructureType;

typedef enum{
    VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR = 0x00000001,
} VkInstanceCreateFlags;

structure(VkApplicationInfo){
    VkStructureType    sType;
    const void*        pNext;
    const char*        pApplicationName;
    uint32_t           applicationVersion;
    const char*        pEngineName;
    uint32_t           engineVersion;
    uint32_t           apiVersion;
};

structure(VkInstanceCreateInfo){
    VkStructureType       sType;
    void*                 pNext;
    VkInstanceCreateFlags flags;
    VkApplicationInfo*    pApplicationInfo;
    uint32                enabledLayerCount;
    char**                ppEnabledLayerNames;
    uint32                enabledExtensionCount;
    char**                ppEnabledExtensionNames;
};

structure(VkXlibSurfaceCreateInfoKHR){
    VkStructureType sType;
    void* pNext;
    int flags;
    Display* dpy;
    Window  window;
};

structure(VkDeviceQueueCreateInfo){
    VkStructureType sType;
    void* pNext;
    int flags;
    uint32 queueFamilyIndex;
    uint32 queueCount;
    float* pQueuePriorities;
};

typedef int32 VkBool32;

typedef struct VkPhysicalDeviceFeatures {
    VkBool32    robustBufferAccess;
    VkBool32    fullDrawIndexUint32;
    VkBool32    imageCubeArray;
    VkBool32    independentBlend;
    VkBool32    geometryShader;
    VkBool32    tessellationShader;
    VkBool32    sampleRateShading;
    VkBool32    dualSrcBlend;
    VkBool32    logicOp;
    VkBool32    multiDrawIndirect;
    VkBool32    drawIndirectFirstInstance;
    VkBool32    depthClamp;
    VkBool32    depthBiasClamp;
    VkBool32    fillModeNonSolid;
    VkBool32    depthBounds;
    VkBool32    wideLines;
    VkBool32    largePoints;
    VkBool32    alphaToOne;
    VkBool32    multiViewport;
    VkBool32    samplerAnisotropy;
    VkBool32    textureCompressionETC2;
    VkBool32    textureCompressionASTC_LDR;
    VkBool32    textureCompressionBC;
    VkBool32    occlusionQueryPrecise;
    VkBool32    pipelineStatisticsQuery;
    VkBool32    vertexPipelineStoresAndAtomics;
    VkBool32    fragmentStoresAndAtomics;
    VkBool32    shaderTessellationAndGeometryPointSize;
    VkBool32    shaderImageGatherExtended;
    VkBool32    shaderStorageImageExtendedFormats;
    VkBool32    shaderStorageImageMultisample;
    VkBool32    shaderStorageImageReadWithoutFormat;
    VkBool32    shaderStorageImageWriteWithoutFormat;
    VkBool32    shaderUniformBufferArrayDynamicIndexing;
    VkBool32    shaderSampledImageArrayDynamicIndexing;
    VkBool32    shaderStorageBufferArrayDynamicIndexing;
    VkBool32    shaderStorageImageArrayDynamicIndexing;
    VkBool32    shaderClipDistance;
    VkBool32    shaderCullDistance;
    VkBool32    shaderFloat64;
    VkBool32    shaderInt64;
    VkBool32    shaderInt16;
    VkBool32    shaderResourceResidency;
    VkBool32    shaderResourceMinLod;
    VkBool32    sparseBinding;
    VkBool32    sparseResidencyBuffer;
    VkBool32    sparseResidencyImage2D;
    VkBool32    sparseResidencyImage3D;
    VkBool32    sparseResidency2Samples;
    VkBool32    sparseResidency4Samples;
    VkBool32    sparseResidency8Samples;
    VkBool32    sparseResidency16Samples;
    VkBool32    sparseResidencyAliased;
    VkBool32    variableMultisampleRate;
    VkBool32    inheritedQueries;
} VkPhysicalDeviceFeatures;

structure(VkDeviceCreateInfo){
    VkStructureType                    sType;
    void*                        pNext;
    int                flags;
    uint32                         queueCreateInfoCount;
    VkDeviceQueueCreateInfo*     pQueueCreateInfos;
    uint32                         enabledLayerCount;
    char**                 ppEnabledLayerNames;
    uint32                          enabledExtensionCount;
    char**                 ppEnabledExtensionNames;
    VkPhysicalDeviceFeatures*    pEnabledFeatures;
};

static void (*vkGetDeviceQueue)(void* device,uint32 queueFamilyIndex,uint32 queueIndex,void* pQueue);
static int (*vkCreateDevice)(void* physicalDevice,VkDeviceCreateInfo* pCreateInfo,void* pAllocator,void* pDevice);
static int (*vkCreateInstance)(VkInstanceCreateInfo* info,void* allocator,void* instance);
static int (*vkCreateXlibSurfaceKHR)(void* instance,VkXlibSurfaceCreateInfoKHR* pCreateInfo,void* pAllocator,void* pSurface);
static int (*vkEnumeratePhysicalDevices)(void* instance,uint32*  pPhysicalDeviceCount,void* pPhysicalDevices);

void vulkanInit(){
    void* lib = libraryLoad("libvulkan.so.1");
    struct{
        String name;
        funcptr_t* fn_ptr;
    } functions[] = {
        {.name = STRING_LITERAL("vkCreateInstance"),.fn_ptr = (funcptr_t*)&vkCreateInstance},
        {.name = STRING_LITERAL("vkCreateXlibSurfaceKHR"),.fn_ptr = (funcptr_t*)&vkCreateXlibSurfaceKHR},
        {.name = STRING_LITERAL("vkEnumeratePhysicalDevices"),.fn_ptr = (funcptr_t*)&vkEnumeratePhysicalDevices},
        {.name = STRING_LITERAL("vkCreateDevice"),.fn_ptr = (funcptr_t*)&vkCreateDevice},
        {.name = STRING_LITERAL("vkGetDeviceQueue"),.fn_ptr = (funcptr_t*)&vkGetDeviceQueue},
    };
    for(int i = countof(functions);i--;){
        *functions[i].fn_ptr = libraryFunctionLoad(lib,functions[i].name.data);
        if(!*functions[i].fn_ptr){
            PRINT_LITERAL("vulkan failed to load");
            libraryUnload(lib);
            lib = 0;
            return;
        }
    }
    char* inst_ext[] = { "VK_KHR_surface","VK_KHR_xlib_surface" };
    VkInstanceCreateInfo ii = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .ppEnabledExtensionNames = inst_ext,
        .enabledExtensionCount = countof(inst_ext),
    };
    void* instance;
    void* surface;
    vkCreateInstance(&ii,0,&instance);
    VkXlibSurfaceCreateInfoKHR si = {
        .sType = VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR,
        .dpy = g_surface.display,
        .window = g_surface.window
    };
    vkCreateXlibSurfaceKHR(instance,&si,0,&surface);
#if 1
    void* devices[0x10];
    uint32 n_device = countof(devices);
    vkEnumeratePhysicalDevices(instance,&n_device,devices);
    printNumberNL(n_device);
#endif
    VkDeviceCreateInfo di = {

    };
    void* device;
    vkCreateDevice(devices[0],&di,0,&device);
    
}
