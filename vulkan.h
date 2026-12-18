#ifndef VULKAN_H
#define VULKAN_H

#include "vector2.h"

void vulkanInit(void);
void vulkanSwapBuffers(void);
void vulkanViewportSet(void);
    
void vulkanRectangleDraw(Vector2 position,Vector2 size,float* color);
void vulkanSegmentDraw(Vector2 p1,Vector2 p2,float thickness,float* color);
void vulkanRectangleLightingDraw(Vector2 position,Vector2 size,float* color,int border);

#endif
