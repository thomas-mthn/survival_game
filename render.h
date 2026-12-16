#ifndef RENDER_H
#define RENDER_H

#include "vector2.h"
#include "string.h"
#include "main.h"

typedef enum{
    BORDER_XN = (1 << 0),
    BORDER_XP = (1 << 1),
    BORDER_YN = (1 << 2),
    BORDER_YP = (1 << 3),
} BorderFlags;

Vector2 renderAspectratioTransform(Vector2 v);
Vector2 renderAspectratioReTransform(Vector2 v);

Vector2 guiTransform(Vector2 v);

void renderFrame(Vector2 position,Vector2 size,Color color,float thickness);
void renderSquare(Vector2 position,float size,Color color);
void renderRectangle(Vector2 position,Vector2 size,Color color);
void renderChar(Vector2 position,char c,float scale,Color color,float thickness);
void renderString(Vector2 position,String string,float scale,Color color,float thickness);
void renderValueBar(Vector2 position,Vector2 size,Color color,float value);
void renderSegment(Vector2 p1,Vector2 p2,float thickness,Color color);

void renderTile(Vector2 position,float size,Color* lighting,BorderFlags border);

void renderViewportSet(void);

void guiRectangle(Vector2 position,Vector2 size,Color color);
void guiSquare(Vector2 position,float size,Color color);
void guiFrame(Vector2 position,Vector2 size,Color color,float thickness);
void guiValueBar(Vector2 position,Vector2 size,Color color,float value);
void guiChar(Vector2 position,char c,float scale,Color color,float thickness);
void guiString(Vector2 position,String string,float scale,Color color,float thickness);

#endif
