#ifndef OPENGL_H
#define OPENGL_H

#include "vector2.h"

void openglInit(void);
void openglSwapBuffers(void);
void openglViewportSet(int width,int height);
void openglVerticalSync(void);

void openglRectangleDraw(Vector2 position,Vector2 size,float* color);
void openglRectangleLightingDraw(Vector2 position,Vector2 size,float* color,int border);
void openglSegmentDraw(Vector2 p1,Vector2 p2,float thickness,float* color);

#endif
