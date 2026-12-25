#include <X11/Xlib.h>

#include "vulkan_def.h"
#include "vulkan.h"
#include "library.h"
#include "print.h"
#include "main.h"
#include "storage.h"

static void (*vkGetPhysicalDeviceQueueFamilyProperties)(void* physical_device,uint32* n_queue_family_property,VkQueueFamilyProperties* queue_family_property);
static int (*vkGetPhysicalDeviceSurfaceSupportKHR)(void* physical_device,uint32 queue_family_index,void* surface,VkBool32* supported);
static void (*vkGetDeviceQueue)(void* device,uint32 queueFamilyIndex,uint32 queueIndex,void* pQueue);
static int (*vkCreateDevice)(void* physical_device,VkDeviceCreateInfo* pCreateInfo,void* pAllocator,void* pDevice);
static int (*vkCreateInstance)(VkInstanceCreateInfo* info,void* allocator,void* instance);
static int (*vkCreateXlibSurfaceKHR)(void* instance,VkXlibSurfaceCreateInfoKHR* pCreateInfo,void* pAllocator,void** surface);
static int (*vkEnumeratePhysicalDevices)(void* instance,uint32*  pPhysicalDeviceCount,void* pPhysicalDevices);
static int (*vkCreateShaderModule)(void* device,VkShaderModuleCreateInfo* create_info,void* allocator,void** shader_module);
static int (*vkCreatePipelineLayout)(void* device,VkPipelineLayoutCreateInfo* pCreateInfo,void* pAllocator,void** pPipelineLayout);
static int (*vkCreateGraphicsPipelines)(void* device,void* pipeline_cache,uint32 create_info_countc,VkGraphicsPipelineCreateInfo* create_info,void* allocator,void** pipelines);
static int (*vkGetPhysicalDeviceSurfaceFormatsKHR)(void* physical_device,void* surface,uint32* format_count,VkSurfaceFormatKHR* surface_formats);
static int (*vkGetPhysicalDeviceSurfaceCapabilitiesKHR)(void* physical_device,void* surfrace,VkSurfaceCapabilitiesKHR* pSurfaceCapabilities);
static int (*vkCreateSwapchainKHR)(void* device,VkSwapchainCreateInfoKHR* pCreateInfo,void* allocator,void** pSwapchain);
static int (*vkQueuePresentKHR)(void* queue,VkPresentInfoKHR* pPresentInfo);
static int (*vkAcquireNextImageKHR)(void* device,void* swapchain,uint64 timeout,void* semaphore,void* fence,uint32* image_index);
static int (*vkCreateSemaphore)(void* device,VkSemaphoreCreateInfo* create_info,void* allocator,void* semaphore);
static int (*vkBeginCommandBuffer)(void* command_buffer,VkCommandBufferBeginInfo* pBeginInfo);
static int (*vkEndCommandBuffer)(void* command_buffer);
static int (*vkCreateCommandPool)(void* device,VkCommandPoolCreateInfo*  pCreateInfo,void* allocator,void** pCommandPool);
static int (*vkAllocateCommandBuffers)(void* device,VkCommandBufferAllocateInfo* pAllocateInfo,void** pCommandBuffers);
static int (*vkQueueSubmit)(void* queue,uint32 submit_count,VkSubmitInfo* submits,void* fence);
static int (*vkQueueWaitIdle)(void* queue);
static int (*vkWaitForFences)(void* device,uint32 fence_count,void** fences,VkBool32 wait_all,uint64 timeout);
static int (*vkResetFences)(void* device,uint32 fence_count,void** fences);
static int (*vkCreateFence)(void* device,VkFenceCreateInfo* create_info,void* allocator,void** fence);
static void (*vkCmdClearColorImage)(void* command_buffer,void* image,VkImageLayout imageLayout,VkClearColorValue* pColor,uint32 rangeCount,VkImageSubresourceRange* pRanges);
static void (*vkCmdPipelineBarrier)(void* command_buffer,VkPipelineStageFlags srcStageMask,VkPipelineStageFlags dstStageMask,VkDependencyFlags dependencyFlags,uint32 memoryBarrierCount,VkMemoryBarrier* pMemoryBarriers,uint32 bufferMemoryBarrierCount,VkBufferMemoryBarrier* pBufferMemoryBarriers,uint32 imageMemoryBarrierCount,VkImageMemoryBarrier* pImageMemoryBarriers);
static int (*vkGetSwapchainImagesKHR)(void* device,void* swapchain,uint32* swapchain_image_count,void** swapchain_images);
static void (*vkCmdBindPipeline)(void* command_buffer,VkPipelineBindPoint pipelineBindPoint,void* pipeline);
static int (*vkCreateBuffer)(void* device,VkBufferCreateInfo* pCreateInfo,void* allocator,void** buffer);
static int (*vkAllocateMemory)(void* device,VkMemoryAllocateInfo* pAllocateInfo,void* allocator,void** memory);
static int (*vkMapMemory)(void* device,void* memory,uint64 offset,uint64 size,VkMemoryMapFlags flags,void** data);
static void (*vkGetBufferMemoryRequirements)(void* device,void* buffer,VkMemoryRequirements* memory_requirements);
static void (*vkCmdBindVertexBuffers)(void* command_buffer,uint32 first_binding,uint32 n_binding,void** buffers,uint64* offsets);
static int (*vkBindBufferMemory)(void* device,void* buffer,void* memory,uint64 memory_offset);
static void (*vkGetPhysicalDeviceMemoryProperties)(void* physical_device,VkPhysicalDeviceMemoryProperties* memory_properties);
static void (*vkCmdDraw)(void* command_buffer,uint32 n_vertex,uint32 n_instance,uint32 first_vertex,uint32 first_instance);
static void (*vkCmdBeginRendering)(void* command_buffer,VkRenderingInfo* rendering_info);
static void (*vkCmdEndRendering)(void* command_buffer);
static int (*vkCreateImageView)(void* device,VkImageViewCreateInfo* create_info,void* allocater,void** view);
static int (*vkCreateImage)(void* device,VkImageCreateInfo* info,void* allocator,void** image);
static int (*vkResetCommandBuffer)(void* command_buffer,VkCommandBufferResetFlags flags);
static int (*vkDeviceWaitIdle)(void* device);
static void (*vkCmdSetScissor)(void* command_buffer,uint32 first_scissor,uint32 n_scissor,VkRect2D* scissors);
static void (*vkCmdSetViewport)(void* command_buffer,uint32 first_viewport,uint32 n_viewport,VkViewport* viewports);
static int (*vkBindImageMemory)(void* device,void* image,void* memory,uint64 memory_offset);
static void (*vkGetImageMemoryRequirements)(void* device,void* image,VkMemoryRequirements* memory_requirement);
static void (*vkUpdateDescriptorSets)(void* device,uint32 n_desciptor_write,VkWriteDescriptorSet* descriptor_write,uint32 n_descriptor_copy,VkCopyDescriptorSet* descriptor_copies);
static void (*vkCmdBindDescriptorSets)(void* command_buffer,VkPipelineBindPoint pipeline_bind_point,void* layout,uint32 first_set,uint32 n_descriptor_set,void** descriptor_sets,uint32 n_dynamic_offset,uint32* dynamic_offsets);
static int (*vkAllocateDescriptorSets)(void* device,VkDescriptorSetAllocateInfo* allocation_info,void** descriptor_sets);
static int (*vkCreateDescriptorPool)(void* device,VkDescriptorPoolCreateInfo* create_info,void* allocator,void** descriptor_pool);
static int (*vkCreateDescriptorSetLayout)(void* device,VkDescriptorSetLayoutCreateInfo* create_info,void* allocator,void** descriptor_set_layout);
static void (*vkCmdPushConstants)(void* command_buffer,void* pipeline_layout,VkShaderStageFlags stage_flags,uint32 offset,uint32 size,void* values);
static uint64 (*vkGetBufferDeviceAddress)(void* device,VkBufferDeviceAddressInfo* info);

static void (*vkDestroyPipeline)(void* device,void* pipeline,void* allocator);
static void (*vkDestroySwapchainKHR)(void* device,void* swapchain,void* allocator);
static void (*vkDestroyImageView)(void* device,void* image_view,void* allocator);

static void* queue;
static void* swapchain;
static void* surface;
static void* device;
static void* physical_device;
static void* acquired;
static void* render_finished;
static void* fence;
static void* command_buffer;
static void* pipeline_layout;
static VkSurfaceCapabilitiesKHR capabilities;
static VkSurfaceFormatKHR format;

static void* descriptor_set;

static MappedBuffer vertex_buffer;

MappedBuffer g_lightmap_buffer;

static uint32 n_image;
static void** images;
static void* views[0x10];

structure(Vertex){
    Vector2 position;
    float color[3];
};

static Vertex vertices[3] = {
    {.position = {-0.5f,-0.5f},.color = {1.0f,0.0f,0.0f}},
    {.position = {0.0f,0.5f},.color = {0.0f,1.0f,0.0f}},
    {.position = {0.5f,-0.5f},.color = {0.0f,0.0f,1.0f}},
};

structure(VertexWall){
    Vector2 position;
    Vector2 uv;
    float color[3];
    Vector2 world_position;
    int orientation;
};

structure(VertexFloor){
    Vector2 position;
    Vector2 uv;
    float color[3];
    float world_position[2];
};

structure(Pipeline){
    void* handle;
    void* vertex_shader;
    void* fragment_shader;
    int n_attribute;
    VkVertexInputAttributeDescription* attributes;
};

static Pipeline pipeline_quad = {
    .n_attribute = 2,
    .attributes = (VkVertexInputAttributeDescription[]){
        { 0,0,VK_FORMAT_R32G32_SFLOAT,   offsetof(Vertex,position) },
        { 1,0,VK_FORMAT_R32G32B32_SFLOAT,offsetof(Vertex,color) },
    },
};

static Pipeline pipeline_wall = {
    .n_attribute = 5,
    .attributes = (VkVertexInputAttributeDescription[]){
        { 0,0,VK_FORMAT_R32G32_SFLOAT,offsetof(VertexWall,position) },
        { 1,0,VK_FORMAT_R32G32_SFLOAT,offsetof(VertexWall,uv) },
        { 2,0,VK_FORMAT_R32G32B32_SFLOAT,offsetof(VertexWall,color) },
        { 3,0,VK_FORMAT_R32G32_SFLOAT,offsetof(VertexWall,world_position) },
        { 4,0,VK_FORMAT_R32_SINT,offsetof(VertexWall,orientation) },
    },
};

static Pipeline pipeline_corner = {
    .n_attribute = 5,
    .attributes = (VkVertexInputAttributeDescription[]){
        { 0,0,VK_FORMAT_R32G32_SFLOAT,offsetof(VertexWall,position) },
        { 1,0,VK_FORMAT_R32G32_SFLOAT,offsetof(VertexWall,uv) },
        { 2,0,VK_FORMAT_R32G32B32_SFLOAT,offsetof(VertexWall,color) },
        { 3,0,VK_FORMAT_R32G32_SFLOAT,offsetof(VertexWall,world_position) },
        { 4,0,VK_FORMAT_R32_SINT,offsetof(VertexWall,orientation) },
    },
};

static Pipeline pipeline_floor = {
    .n_attribute = 4,
    .attributes = (VkVertexInputAttributeDescription[]){
        { 0,0,VK_FORMAT_R32G32_SFLOAT,offsetof(VertexFloor,position) },
        { 1,0,VK_FORMAT_R32G32_SFLOAT,offsetof(VertexFloor,uv) },
        { 2,0,VK_FORMAT_R32G32B32_SFLOAT,offsetof(VertexFloor,color) },
        { 3,0,VK_FORMAT_R32G32_SFLOAT,offsetof(VertexFloor,world_position) },
    },
};

static Pipeline pipeline_tile_low = {
    .n_attribute = 6,
    .attributes = (VkVertexInputAttributeDescription[]){
#if 0
        { 0,0,VK_FORMAT_R32G32_SFLOAT,offsetof(VertexTile,position) },
        { 1,0,VK_FORMAT_R32G32_SFLOAT,offsetof(VertexTile,uv) },
        { 2,0,VK_FORMAT_R32G32B32_SFLOAT,offsetof(VertexTile,color_1) },
        { 3,0,VK_FORMAT_R32G32B32_SFLOAT,offsetof(VertexTile,color_2) },
        { 4,0,VK_FORMAT_R32G32B32_SFLOAT,offsetof(VertexTile,color_3) },
        { 5,0,VK_FORMAT_R32G32B32_SFLOAT,offsetof(VertexTile,color_4) },
#endif
    },
};

static int memoryTypeGet(VkMemoryRequirements* req,uint32 want){
    VkPhysicalDeviceMemoryProperties mem;
    vkGetPhysicalDeviceMemoryProperties(physical_device,&mem);
    uint32 type = 0;
    while(!(req->memoryTypeBits & (1u << type)) || (mem.memoryTypes[type].propertyFlags & want) != want)
        type++;
    return type;
}

static void* msaa_memory;
static void* msaa_view;
static void* msaa;

static void swapchainCreate(void){
    void* old = swapchain;
    n_image = capabilities.minImageCount + 1;
    VkSwapchainCreateInfoKHR info = {
        .type = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .surface = surface,
        .n_min_image = n_image,
        .image_format = format.format,
        .image_color_space = format.colorSpace,
        .image_array_layers = 1,
        .present_mode = VK_PRESENT_MODE_FIFO_KHR,
        .clipped = true,
        .image_extent = {.height = g_surface.pixel_size.y,.width = g_surface.pixel_size.x},
        .image_usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
        .pre_transform = 1,
        .composite_alpha = 1,
        .old_swapchain = old,
    };
    images = memoryAllocateZero((sizeof *images) * n_image);
    vkCreateSwapchainKHR(device,&info,0,&swapchain);
    vkDestroySwapchainKHR(device,old,0);
    vkGetSwapchainImagesKHR(device,swapchain,&n_image,images);
    
    VkImageCreateInfo ci = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = format.format,
        .extent = { g_surface.pixel_size.x, g_surface.pixel_size.y, 1 },
        .mipLevels = 1,
        .arrayLayers = 1,
        .samples = 4,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    vkCreateImage(device,&ci,0,&msaa);
    VkMemoryRequirements req;
    vkGetImageMemoryRequirements(device,msaa,&req);
    int type = memoryTypeGet(&req,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    VkMemoryAllocateInfo ai = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = req.size,
        .memoryTypeIndex = type,
    };

    vkAllocateMemory(device,&ai,0,&msaa_memory);
    vkBindImageMemory(device,msaa,msaa_memory,0);
    
    VkImageViewCreateInfo mv = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = msaa,
        .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format = format.format,
        .subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1 },
    };
    vkCreateImageView(device,&mv,0,&msaa_view);
    
    for(uint32 i = 0;i < n_image;i++){
        VkImageViewCreateInfo v = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .image = images[i],
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = format.format,
            .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1 },
        };
        vkDestroyImageView(device,views[i],0);
        vkCreateImageView(device,&v,0,&views[i]);
    }
}

static uint32 image_index;
static VkImageMemoryBarrier b;

static bool frame_new = true;

static void drawBegin(void){
    if(vkAcquireNextImageKHR(device,swapchain,UINT64_MAX,acquired,fence,&image_index))
        return;
    vkWaitForFences(device,1,&fence,true,UINT64_MAX);
    vkResetFences(device,1,&fence);

    VkCommandBufferBeginInfo begin = {
        .type = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO
    };
    vkBeginCommandBuffer(command_buffer,&begin);
    VkRenderingAttachmentInfo attachment = {
        .type = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .image_view = msaa_view,
        .resolve_mode = VK_RESOLVE_MODE_AVERAGE_BIT,
        .resolve_image_view   = views[image_index],
        .resolve_image_layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .image_layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .load_op = frame_new ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD,
        .store_op = VK_ATTACHMENT_STORE_OP_DONT_CARE,
        .clear_value.color.float32 = { 0,0,0,1 },
    };
    frame_new = false;
    VkRenderingInfo rendering_info = {
        .type = VK_STRUCTURE_TYPE_RENDERING_INFO,
        .render_area.extent = {.height = g_surface.pixel_size.y,.width = g_surface.pixel_size.x},
        .layer_count = 1,
        .n_color_attachment = 1,
        .color_attachments = &attachment,
        
    };
    vkCmdBeginRendering(command_buffer,&rendering_info);
    vkCmdSetScissor(command_buffer,0,1,&(VkRect2D){.extent = {g_surface.pixel_size.x,g_surface.pixel_size.y}});
    vkCmdSetViewport(command_buffer,0,1,&(VkViewport){0,g_surface.pixel_size.y,g_surface.pixel_size.x,-g_surface.pixel_size.y,0,1});
}

static void shaderCompile(Pipeline* pipeline,String vertex,String fragment){
    String v_s = STRING_LITERAL("shader/spir-v/");
    String f_s = STRING_LITERAL("shader/spir-v/");
    
    v_s = stringConcat(&g_arena_frame,stringConcat(&g_arena_frame,v_s,vertex),(String)STRING_LITERAL(".spv"));
    f_s = stringConcat(&g_arena_frame,stringConcat(&g_arena_frame,f_s,fragment),(String)STRING_LITERAL(".spv"));
    
    FileContent vert_file = storageFileRead(&g_arena_frame,v_s.data);
    FileContent frag_file = storageFileRead(&g_arena_frame,f_s.data);

    if(!vert_file.content){
        print((String)STRING_LITERAL("cannot find shader: "));
        print(vertex);
    }
    
    if(!frag_file.content){
        print((String)STRING_LITERAL("cannot find shader: "));
        print(fragment);
    }
    
    VkShaderModuleCreateInfo vert_info = {
        .type = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .code_size = vert_file.size,
        .code = vert_file.content,
    };

    VkShaderModuleCreateInfo frag_info = {
        .type = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .code_size = frag_file.size,
        .code = frag_file.content,
    };
    
    vkCreateShaderModule(device,&vert_info,0,&pipeline->vertex_shader);
    vkCreateShaderModule(device,&frag_info,0,&pipeline->fragment_shader);
}

static void pipelineCreate(Pipeline* pipeline,int vertex_memsize){
    VkVertexInputBindingDescription bind = { 0,vertex_memsize,VK_VERTEX_INPUT_RATE_VERTEX};
    VkPipelineShaderStageCreateInfo stages[2] = {
        {
            .type = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_VERTEX_BIT,
            .name = "main",
            .module = pipeline->vertex_shader,
        },
        {
            .type = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
            .name = "main",
            .module = pipeline->fragment_shader,
        },
    };

    VkGraphicsPipelineCreateInfo graphics_info = {
        .type = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .next = &(VkPipelineRenderingCreateInfo){
            VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
            .colorAttachmentCount = 1,
            .pColorAttachmentFormats = &format.format
        },
        .n_stage = 2,
        .stages = stages,
        .vertex_input_state = &(VkPipelineVertexInputStateCreateInfo){
            .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
            .vertexBindingDescriptionCount = 1,
            .pVertexBindingDescriptions = &bind,
            .vertexAttributeDescriptionCount = pipeline->n_attribute,
            .pVertexAttributeDescriptions = pipeline->attributes,
        },
        .input_assembly_state = &(VkPipelineInputAssemblyStateCreateInfo){
            .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
            .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST
        },
        .viewport_state = &(VkPipelineViewportStateCreateInfo){
            .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
            .viewportCount = 1,
            .scissorCount = 1,
        },
        .rasterization_state = &(VkPipelineRasterizationStateCreateInfo){
            .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
            .lineWidth = 1.0f
        },
        .multisample_state = &(VkPipelineMultisampleStateCreateInfo){
            .type = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
            .rasterization_samples = VK_SAMPLE_COUNT_4_BIT,            
        },
        .color_blend_state = &(VkPipelineColorBlendStateCreateInfo){
            .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
            .attachmentCount = 1,
            .pAttachments = &(VkPipelineColorBlendAttachmentState){ .colorWriteMask = 0xF }
        },
        .dynamic_state = &(VkPipelineDynamicStateCreateInfo){
            .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
            .dynamicStateCount = 2,
            .pDynamicStates = (VkDynamicState[]){
                VK_DYNAMIC_STATE_VIEWPORT,
                VK_DYNAMIC_STATE_SCISSOR,
            },
        },
        .layout = pipeline_layout
    };
    vkDestroyPipeline(device,pipeline->handle,0);
    vkCreateGraphicsPipelines(device,0,1,&graphics_info,0,&pipeline->handle);
}

static MappedBuffer bufferCreate(int size,VkBufferUsageFlags usage_flags){
    MappedBuffer buffer;

    VkBufferCreateInfo bi = {
        .type = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = size,
        .usage = usage_flags
    };

    vkCreateBuffer(device,&bi,0,&buffer.handle);
    
    VkMemoryRequirements req;
    vkGetBufferMemoryRequirements(device,buffer.handle,&req);
    int type = memoryTypeGet(&req,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VkMemoryAllocateInfo allocation_info = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = req.size,
        .memoryTypeIndex = type,
    };
    void* memory;
    vkAllocateMemory(device,&allocation_info,0,&memory);
    vkBindBufferMemory(device,buffer.handle,memory,0);
    vkMapMemory(device,memory,0,~0,0,(void**)&buffer.mapped);
    return buffer;
}

static uint64 address;

void vulkanInit(void){
    void* lib = libraryLoad("libvulkan.so.1");
    struct{
        String name;
        funcptr_t* fn_ptr;
    } functions[] = {
        {.name = STRING_LITERAL("vkGetPhysicalDeviceQueueFamilyProperties"),.fn_ptr = (funcptr_t*)&vkGetPhysicalDeviceQueueFamilyProperties},
        {.name = STRING_LITERAL("vkGetPhysicalDeviceSurfaceSupportKHR"),.fn_ptr = (funcptr_t*)&vkGetPhysicalDeviceSurfaceSupportKHR},
        {.name = STRING_LITERAL("vkCreateInstance"),.fn_ptr = (funcptr_t*)&vkCreateInstance},
        {.name = STRING_LITERAL("vkEnumeratePhysicalDevices"),.fn_ptr = (funcptr_t*)&vkEnumeratePhysicalDevices},
        {.name = STRING_LITERAL("vkCreateDevice"),.fn_ptr = (funcptr_t*)&vkCreateDevice},
        {.name = STRING_LITERAL("vkGetDeviceQueue"),.fn_ptr = (funcptr_t*)&vkGetDeviceQueue},
        {.name = STRING_LITERAL("vkCreateShaderModule"),.fn_ptr = (funcptr_t*)&vkCreateShaderModule},
        {.name = STRING_LITERAL("vkCreatePipelineLayout"),.fn_ptr = (funcptr_t*)&vkCreatePipelineLayout},
        {.name = STRING_LITERAL("vkCreateGraphicsPipelines"),.fn_ptr = (funcptr_t*)&vkCreateGraphicsPipelines},
        {.name = STRING_LITERAL("vkCreateSemaphore"),.fn_ptr = (funcptr_t*)&vkCreateSemaphore},
        {.name = STRING_LITERAL("vkCreateFence"),.fn_ptr = (funcptr_t*)&vkCreateFence},
        {.name = STRING_LITERAL("vkCreateCommandPool"),.fn_ptr = (funcptr_t*)&vkCreateCommandPool},
        {.name = STRING_LITERAL("vkAllocateCommandBuffers"),.fn_ptr = (funcptr_t*)&vkAllocateCommandBuffers},
        {.name = STRING_LITERAL("vkCreateBuffer"),.fn_ptr = (funcptr_t*)&vkCreateBuffer},
        {.name = STRING_LITERAL("vkAllocateMemory"),.fn_ptr = (funcptr_t*)&vkAllocateMemory},
        {.name = STRING_LITERAL("vkMapMemory"),.fn_ptr = (funcptr_t*)&vkMapMemory},
        {.name = STRING_LITERAL("vkBindBufferMemory"),.fn_ptr = (funcptr_t*)&vkBindBufferMemory},
        {.name = STRING_LITERAL("vkGetBufferMemoryRequirements"),.fn_ptr = (funcptr_t*)&vkGetBufferMemoryRequirements},
        {.name = STRING_LITERAL("vkGetPhysicalDeviceMemoryProperties"),.fn_ptr = (funcptr_t*)&vkGetPhysicalDeviceMemoryProperties},
        {.name = STRING_LITERAL("vkCreateImageView"),.fn_ptr = (funcptr_t*)&vkCreateImageView},
        {.name = STRING_LITERAL("vkDeviceWaitIdle"),.fn_ptr = (funcptr_t*)&vkDeviceWaitIdle},
        {.name = STRING_LITERAL("vkCreateImage"),.fn_ptr = (funcptr_t*)&vkCreateImage},
        {.name = STRING_LITERAL("vkBindImageMemory"),.fn_ptr = (funcptr_t*)&vkBindImageMemory},
        {.name = STRING_LITERAL("vkGetImageMemoryRequirements"),.fn_ptr = (funcptr_t*)&vkGetImageMemoryRequirements},
        {.name = STRING_LITERAL("vkUpdateDescriptorSets"),.fn_ptr = (funcptr_t*)&vkUpdateDescriptorSets},
        {.name = STRING_LITERAL("vkAllocateDescriptorSets"),.fn_ptr = (funcptr_t*)&vkAllocateDescriptorSets},
        {.name = STRING_LITERAL("vkCreateDescriptorPool"),.fn_ptr = (funcptr_t*)&vkCreateDescriptorPool},
        {.name = STRING_LITERAL("vkCreateDescriptorSetLayout"),.fn_ptr = (funcptr_t*)&vkCreateDescriptorSetLayout},
        {.name = STRING_LITERAL("vkGetBufferDeviceAddress"),.fn_ptr = (funcptr_t*)&vkGetBufferDeviceAddress},

        {.name = STRING_LITERAL("vkBeginCommandBuffer"),.fn_ptr = (funcptr_t*)&vkBeginCommandBuffer},
        {.name = STRING_LITERAL("vkEndCommandBuffer"),.fn_ptr = (funcptr_t*)&vkEndCommandBuffer},
        {.name = STRING_LITERAL("vkResetCommandBuffer"),.fn_ptr = (funcptr_t*)&vkResetCommandBuffer},
        {.name = STRING_LITERAL("vkQueueSubmit"),.fn_ptr = (funcptr_t*)&vkQueueSubmit},
        {.name = STRING_LITERAL("vkQueueWaitIdle"),.fn_ptr = (funcptr_t*)&vkQueueWaitIdle},
        {.name = STRING_LITERAL("vkWaitForFences"),.fn_ptr = (funcptr_t*)&vkWaitForFences},
        {.name = STRING_LITERAL("vkResetFences"),.fn_ptr = (funcptr_t*)&vkResetFences},
        {.name = STRING_LITERAL("vkCmdClearColorImage"),.fn_ptr = (funcptr_t*)&vkCmdClearColorImage},
        {.name = STRING_LITERAL("vkCmdPipelineBarrier"),.fn_ptr = (funcptr_t*)&vkCmdPipelineBarrier},
        {.name = STRING_LITERAL("vkCmdBindPipeline"),.fn_ptr = (funcptr_t*)&vkCmdBindPipeline},
        {.name = STRING_LITERAL("vkCmdBindVertexBuffers"),.fn_ptr = (funcptr_t*)&vkCmdBindVertexBuffers},
        {.name = STRING_LITERAL("vkCmdEndRendering"),.fn_ptr = (funcptr_t*)&vkCmdEndRendering},
        {.name = STRING_LITERAL("vkCmdBeginRendering"),.fn_ptr = (funcptr_t*)&vkCmdBeginRendering},
        {.name = STRING_LITERAL("vkCmdDraw"),.fn_ptr = (funcptr_t*)&vkCmdDraw},
        {.name = STRING_LITERAL("vkCmdSetScissor"),.fn_ptr = (funcptr_t*)&vkCmdSetScissor},
        {.name = STRING_LITERAL("vkCmdSetViewport"),.fn_ptr = (funcptr_t*)&vkCmdSetViewport},
        {.name = STRING_LITERAL("vkCmdBindDescriptorSets"),.fn_ptr = (funcptr_t*)&vkCmdBindDescriptorSets},
        {.name = STRING_LITERAL("vkCmdPushConstants"),.fn_ptr = (funcptr_t*)&vkCmdPushConstants},
        
        {.name = STRING_LITERAL("vkCreateXlibSurfaceKHR"),.fn_ptr = (funcptr_t*)&vkCreateXlibSurfaceKHR},
        {.name = STRING_LITERAL("vkGetPhysicalDeviceSurfaceCapabilitiesKHR"),.fn_ptr = (funcptr_t*)&vkGetPhysicalDeviceSurfaceCapabilitiesKHR},
        {.name = STRING_LITERAL("vkGetPhysicalDeviceSurfaceFormatsKHR"),.fn_ptr = (funcptr_t*)&vkGetPhysicalDeviceSurfaceFormatsKHR},
        {.name = STRING_LITERAL("vkCreateSwapchainKHR"),.fn_ptr = (funcptr_t*)&vkCreateSwapchainKHR},
        {.name = STRING_LITERAL("vkGetSwapchainImagesKHR"),.fn_ptr = (funcptr_t*)&vkGetSwapchainImagesKHR},
        {.name = STRING_LITERAL("vkAcquireNextImageKHR"),.fn_ptr = (funcptr_t*)&vkAcquireNextImageKHR},
        {.name = STRING_LITERAL("vkQueuePresentKHR"),.fn_ptr = (funcptr_t*)&vkQueuePresentKHR},

        {.name = STRING_LITERAL("vkDestroyPipeline"),.fn_ptr = (funcptr_t*)&vkDestroyPipeline},
        {.name = STRING_LITERAL("vkDestroySwapchainKHR"),.fn_ptr = (funcptr_t*)&vkDestroySwapchainKHR},
        {.name = STRING_LITERAL("vkDestroyImageView"),.fn_ptr = (funcptr_t*)&vkDestroyImageView},
    };
    for(int i = countof(functions);i--;){
        *functions[i].fn_ptr = libraryFunctionLoad(lib,functions[i].name.data);
        if(!*functions[i].fn_ptr){
            PRINT_LITERAL("vulkan failed to load");
            print(functions[i].name);
            libraryUnload(lib);
            lib = 0;
            return;
        }
    }
    g_surface.window = XCreateSimpleWindow(g_surface.display,RootWindow(g_surface.display,g_surface.screen),0,0,g_surface.pixel_size.x,g_surface.pixel_size.y,0,0,0);
    XStoreName(g_surface.display,g_surface.window,"survival game");
    XSelectInput(g_surface.display,g_surface.window,ExposureMask | KeyPressMask | PointerMotionMask | ButtonPressMask | ButtonReleaseMask | StructureNotifyMask);
    XMapWindow(g_surface.display,g_surface.window);
    char* inst_ext[] = { "VK_KHR_surface","VK_KHR_xlib_surface" };
    VkApplicationInfo app = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .apiVersion = VK_MAKE_API_VERSION(0,1,3,0),
    };
    VkInstanceCreateInfo ii = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo = &app,
        .ppEnabledExtensionNames = inst_ext,
        .enabledExtensionCount = countof(inst_ext),
    };
    void* instance;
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
    uint32 queue_count = 0;
    physical_device = *devices;
    vkGetPhysicalDeviceQueueFamilyProperties(physical_device,&queue_count,0);
    VkQueueFamilyProperties queue_properties[32];
    vkGetPhysicalDeviceQueueFamilyProperties(physical_device,&queue_count,queue_properties);

    uint32 queue_family = UINT32_MAX;

    for (uint32 i = 0; i < queue_count; i++) {
        VkBool32 present_supported = false;

        vkGetPhysicalDeviceSurfaceSupportKHR(
                                             physical_device,
                                             i,
                                             surface,
                                             &present_supported
                                            );

        bool graphics_supported =
            (queue_properties[i].queueFlags &
             VK_QUEUE_GRAPHICS_BIT) != 0;

        if (graphics_supported && present_supported) {
            queue_family = i;
            break;
        }
    }
#endif
    vkGetPhysicalDeviceQueueFamilyProperties(physical_device,&queue_count,0);
    
    char* dev_ext[] = { "VK_KHR_swapchain" };
    float priority = 1.0f;
    VkDeviceQueueCreateInfo qi = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex = queue_family,
        .queueCount = 1,
        .pQueuePriorities = &priority,
    };

    VkPhysicalDeviceVulkan12Features features12 = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
        .bufferDeviceAddress = true,
    };
    VkPhysicalDeviceVulkan13Features f13 = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
        .pNext = &features12,
        .dynamicRendering = true,
    };
    VkDeviceCreateInfo di = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .pNext = &f13,
        .enabledExtensionCount = countof(dev_ext),
        .ppEnabledExtensionNames = dev_ext,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &qi,
    };
    vkCreateDevice(physical_device,&di,0,&device);
    vkGetDeviceQueue(device,0,0,&queue);

    VkPushConstantRange range = {
        .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
        .offset = 0,
        .size = 8,
    };
    
    VkPipelineLayoutCreateInfo pipeline_info = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .pPushConstantRanges = &range,
        .pushConstantRangeCount = 1,
    };
    
    vkCreatePipelineLayout(device,&pipeline_info,0,&pipeline_layout);
    
    VkSurfaceFormatKHR list[64];
    uint32 n = countof(list);
    vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device,surface,&n,list);
    format = list[0];
    for(uint32 i = n;i--;){
        if(list[i].format != VK_FORMAT_B8G8R8A8_UNORM)
            continue;
        format = list[i];
        break;
    }

    shaderCompile(&pipeline_quad,(String)STRING_LITERAL("quad_vert"),(String)STRING_LITERAL("quad_frag"));
    shaderCompile(&pipeline_wall,(String)STRING_LITERAL("wall_vert"),(String)STRING_LITERAL("wall_frag"));
    shaderCompile(&pipeline_corner,(String)STRING_LITERAL("wall_vert"),(String)STRING_LITERAL("corner_frag"));
    shaderCompile(&pipeline_floor,(String)STRING_LITERAL("floor_vert"),(String)STRING_LITERAL("floor_frag"));
    shaderCompile(&pipeline_tile_low,(String)STRING_LITERAL("floor_vert"),(String)STRING_LITERAL("tile_low_frag"));

    pipelineCreate(&pipeline_wall,sizeof(VertexWall));
    pipelineCreate(&pipeline_corner,sizeof(VertexWall));
    pipelineCreate(&pipeline_quad,sizeof(Vertex));
    pipelineCreate(&pipeline_floor,sizeof(VertexFloor));
    pipelineCreate(&pipeline_tile_low,sizeof(VertexFloor));
    
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical_device,surface,&capabilities);
    
    VkSemaphoreCreateInfo semi = {.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
#if 0
    vkCreateSemaphore(device,&semi,0,&acquired);
    vkCreateSemaphore(device,&semi,0,&render_finished);
#endif
    
    VkFenceCreateInfo fi = { .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
    vkCreateFence(device,&fi,0,&fence);
                  
    void* pool;
    VkCommandPoolCreateInfo pi = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
        .queueFamilyIndex = 0,
    };
    vkCreateCommandPool(device,&pi,0,&pool);
    VkCommandBufferAllocateInfo ai = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = pool,
        .commandBufferCount = 1,
    };
    vkAllocateCommandBuffers(device,&ai,&command_buffer);
    swapchainCreate();
    
    vertex_buffer = bufferCreate(0x4000000,VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
    g_lightmap_buffer = bufferCreate(0x40000 * (5 * 4),VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT);

    VkBufferDeviceAddressInfo addr_info = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
        .buffer = g_lightmap_buffer.handle,
    };
    address = vkGetBufferDeviceAddress(device,&addr_info);
    
    drawBegin();
}

static int vertex_pointer;
static int vertex_counter;

static uint64 vertex_buffer_offset;

static void drawCall(Pipeline* pipeline){
    vkCmdBindPipeline(command_buffer,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline->handle);
    vkCmdPushConstants(command_buffer,pipeline_layout,VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof address,&address);
    vkCmdBindVertexBuffers(command_buffer,0,1,&vertex_buffer.handle,&vertex_buffer_offset);
    vertex_buffer_offset = vertex_pointer;
    vkCmdDraw(command_buffer,vertex_counter,1,0,0);
    vertex_counter = 0;
}

static Pipeline* current_pipeline = &pipeline_quad;

static void quadDraw(void* vertices,Pipeline* pipeline,int vertex_size){
    if(pipeline != current_pipeline){
        if(current_pipeline)
            drawCall(current_pipeline);
        current_pipeline = pipeline;
    }
    memoryCopy((char*)vertex_buffer.mapped + vertex_pointer,vertices,vertex_size * 6);
    vertex_pointer += vertex_size * 6;
    vertex_counter += 6;
}

void vulkanRenderCorner(Vector2 position,Vector2 size,Vector2 world_position,int orientation,float* color){
    int indices[] = {0,1,2,3,1,2};
    VertexWall vertices[countof(indices)];
    float positions[][2] = {
        {position.x - size.x,position.y - size.y},
        {position.x - size.x,position.y + size.y},
        {position.x + size.x,position.y - size.y},
        {position.x + size.x,position.y + size.y},
    };
    float uv[][2] = {
        {0,0},
        {0,1},
        {1,0},
        {1,1},
    };
    int rotate[][4] = {
        {1,3,0,2},
        {1,0,3,2},  
        {0,1,2,3},
        {0,2,1,3},
    };
    if(orientation >> 2 == 1){
        int temp = rotate[orientation & 3][0];
        rotate[orientation & 3][0] = rotate[orientation & 3][1];
        rotate[orientation & 3][1] = temp;
        
        temp = rotate[orientation & 3][2];
        rotate[orientation & 3][2] = rotate[orientation & 3][3];
        rotate[orientation & 3][3] = temp;
    }
    if(orientation >> 2 == 0){
        int temp = rotate[orientation & 3][1];
        rotate[orientation & 3][1] = rotate[orientation & 3][3];
        rotate[orientation & 3][3] = temp;
        
        temp = rotate[orientation & 3][2];
        rotate[orientation & 3][2] = rotate[orientation & 3][0];
        rotate[orientation & 3][0] = temp;
    }
    for(int i = countof(indices);i--;){
        vertices[i] = (VertexWall){
            .position = {positions[indices[i]][0],positions[indices[i]][1]},
            .uv = {uv[rotate[orientation & 3][indices[i]]][0],uv[rotate[orientation & 3][indices[i]]][1]},
            .world_position = {world_position.x,world_position.y},
            .orientation = orientation,
            .color = {color[0],color[1],color[2]},
        };
    }
    quadDraw(vertices,&pipeline_corner,sizeof(VertexWall));
}

void vulkanRenderWall(Vector2 position,Vector2 size,Vector2 world_position,Vector2 world_size,int orientation,float* color){
    int indices[] = {0,1,2,3,1,2};
    VertexWall vertices[countof(indices)];
    float positions[][2] = {
        {position.x - size.x,position.y - size.y},
        {position.x - size.x,position.y + size.y},
        {position.x + size.x,position.y - size.y},
        {position.x + size.x,position.y + size.y},
    };
    world_size.x *= 0.5f;
    world_size.y *= 0.5f;
    float world_positions[][2] = {
        {world_position.x - world_size.x,world_position.y - world_size.y},
        {world_position.x - world_size.x,world_position.y + world_size.y},
        {world_position.x + world_size.x,world_position.y - world_size.y},
        {world_position.x + world_size.x,world_position.y + world_size.y},
    };
    float uv[][2] = {
        {0,0},
        {0,1},
        {1,0},
        {1,1},
    };
    int rotate[][4] = {
        {1,3,0,2},
        {1,2,3,0},
        {0,1,2,3},
        {0,2,1,3},
    };
    for(int i = countof(indices);i--;){
        vertices[i] = (VertexWall){
            .position = {positions[indices[i]][0],positions[indices[i]][1]},
            .uv = {uv[rotate[orientation][indices[i]]][0],uv[rotate[orientation][indices[i]]][1]},
            .world_position = {world_positions[indices[i]][0],world_positions[indices[i]][1]},
            .orientation = orientation,
            .color = {color[0],color[1],color[2]},
        };
    }
    quadDraw(vertices,&pipeline_wall,sizeof(VertexWall));
}

static void renderFloorOrTileLow(Vector2 position,Vector2 size,float* color,bool is_floor,Vector2 world_position){
    int indices[] = {0,1,2,3,1,2};
    VertexFloor vertices[countof(indices)];
    float positions[][2] = {
        {position.x - size.x,position.y - size.y},
        {position.x - size.x,position.y + size.y},
        {position.x + size.x,position.y - size.y},
        {position.x + size.x,position.y + size.y},
    };
    float uv[][2] = {
        {0,0},
        {0,1},
        {1,0},
        {1,1},
    };
    float world_pos[][2] = {
        {world_position.x - 0.5f,world_position.y - 0.5f},
        {world_position.x - 0.5f,world_position.y + 0.5f},
        {world_position.x + 0.5f,world_position.y - 0.5f},
        {world_position.x + 0.5f,world_position.y + 0.5f},
    };
    for(int i = countof(indices);i--;){
        vertices[i] = (VertexFloor){
            .position = {positions[indices[i]][0],positions[indices[i]][1]},
            .uv = {uv[indices[i]][0],uv[indices[i]][1]},
            .color = {color[0],color[1],color[2]},
            .world_position = {world_pos[indices[i]][0],world_pos[indices[i]][1]},
        };
    }
    quadDraw(vertices,is_floor ? &pipeline_floor : &pipeline_tile_low,sizeof(VertexFloor));
}

void vulkanRenderFloor(Vector2 position,Vector2 size,float* color,Vector2 world_position){
    renderFloorOrTileLow(position,size,color,true,world_position);
}

void vulkanRenderTileLow(Vector2 position,Vector2 size,float* color){
    renderFloorOrTileLow(position,size,color,false,(Vector2){0});
}

void vulkanRectangle(Vector2 position,Vector2 size,float* color){
    Vertex vertices[] = {
        {position.x - size.x,position.y - size.y,color[0],color[1],color[2]},
        {position.x - size.x,position.y + size.y,color[0],color[1],color[2]},
        {position.x + size.x,position.y - size.y,color[0],color[1],color[2]},
        {position.x + size.x,position.y + size.y,color[0],color[1],color[2]},
        {position.x - size.x,position.y + size.y,color[0],color[1],color[2]},
        {position.x + size.x,position.y - size.y,color[0],color[1],color[2]},
    };
    quadDraw(vertices,&pipeline_quad,sizeof(Vertex));
}

void vulkanSegment(Vector2 p1,Vector2 p2,float thickness,float* color){
    Vector2 direction = vector2Direction(p1,p2);
        
    Vector2 quadd[] = {
        vector2Add(p1,vector2MulS(vector2Rotate(direction,1.0f / 8 * 3),thickness)),
        vector2Add(p1,vector2MulS(vector2Rotate(direction,1.0f / 8 * 5),thickness)),
        vector2Add(p2,vector2MulS(vector2Rotate(direction,1.0f / 8 * 7),thickness)),
        vector2Add(p2,vector2MulS(vector2Rotate(direction,1.0f / 8 * 1),thickness)),
    };
    Vertex vertices[6];
    int indices[] = {0,1,2,2,3,0};
    for(int i = countof(vertices);i--;){
        vertices[i] = (Vertex){
            .position = {quadd[indices[i]].x,quadd[indices[i]].y},
            .color = {color[0],color[1],color[2]},
        };
    }
    quadDraw(vertices,&pipeline_quad,sizeof(Vertex));
}

void vulkanSwapBuffers(void){
    if(current_pipeline)
        drawCall(current_pipeline);
    current_pipeline = 0;
    vertex_buffer_offset = 0;
    vkCmdEndRendering(command_buffer);

    vertex_pointer = 0;

    VkSubmitInfo submit = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .commandBufferCount = 1,
        .pCommandBuffers = &command_buffer,
    };
    vkEndCommandBuffer(command_buffer);
    vkQueueSubmit(queue,1,&submit,fence);
    vkWaitForFences(device,1,&fence,true,UINT64_MAX);
    vkResetFences(device,1,&fence);
    
    vkQueueWaitIdle(queue);
    VkPresentInfoKHR present = {
        .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .swapchainCount = 1,
        .pSwapchains = &swapchain,
        .pImageIndices = &image_index,
    };
    if(vkQueuePresentKHR(queue,&present))
        return;
        
    drawBegin();
    frame_new = true;
}

void vulkanViewportSet(void){
    vkDeviceWaitIdle(device);

    vkResetCommandBuffer(command_buffer,0);
    vertex_pointer = 0;
    vertex_counter = 0;

    swapchainCreate();
    drawBegin();
}
