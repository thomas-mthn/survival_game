#ifndef VULKAN_H
#define VULKAN_H

#include "vector2.h"

void vulkanInit(void);
void vulkanSwapBuffers(void);
void vulkanViewportSet(void);
    
void vulkanRectangle(Vector2 position,Vector2 size,float* color);
void vulkanSegment(Vector2 p1,Vector2 p2,float thickness,float* color);
void vulkanRectangleLighting(Vector2 position,Vector2 size,float* color,int border);
void vulkanRenderFloor(Vector2 position,Vector2 size,float* color);
void vulkanRenderTileLow(Vector2 position,Vector2 size,float* color);

#endif
