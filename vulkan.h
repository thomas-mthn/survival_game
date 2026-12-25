#ifndef VULKAN_H
#define VULKAN_H

#include "vector2.h"

structure(MappedBuffer){
    void* handle;
    void* mapped;
};

void vulkanInit(void);
void vulkanSwapBuffers(void);
void vulkanViewportSet(void);
    
void vulkanRectangle(Vector2 position,Vector2 size,float* color);
void vulkanSegment(Vector2 p1,Vector2 p2,float thickness,float* color);
void vulkanRenderWall(Vector2 position,Vector2 size,Vector2 world_position,Vector2 world_size,int orientation,float* color);
void vulkanRenderCorner(Vector2 position,Vector2 size,Vector2 world_position,int orientation,float* color);
void vulkanRenderFloor(Vector2 position,Vector2 size,float* color,Vector2 world_position);
void vulkanRenderTileLow(Vector2 position,Vector2 size,float* color,Vector2 world_position);

extern MappedBuffer g_lightmap_buffer;

#endif
