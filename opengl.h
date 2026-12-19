#ifndef OPENGL_H
#define OPENGL_H

#include "vector2.h"

void openglInit(void);
void openglSwapBuffers(void);
void openglViewportSet(int width,int height);
void openglVerticalSync(void);

void openglRectangle(Vector2 position,Vector2 size,float* color);
void openglRectangleLighting(Vector2 position,Vector2 size,float* color,int border);
void openglSegment(Vector2 p1,Vector2 p2,float thickness,float* color);

#endif
