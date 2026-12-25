#ifndef RENDER_H
#define RENDER_H

#include "vector2.h"
#include "string.h"
#include "main.h"

typedef enum{
    RENDER_MIDDLE,
    RENDER_LEFT_UNDER,
    RENDER_RIGHT_UNDER,
    RENDER_LEFT_UPPER,
    RENDER_RIGHT_UPPER,
} RenderTransformation;

Vector2 renderAspectratioTransform(Vector2 v);
Vector2 renderAspectratioReTransform(Vector2 v);
Vector2 renderTransform(Vector2 v,RenderTransformation t);

void renderFrame(Vector2 position,Vector2 size,Color color,float thickness,RenderTransformation transformation);
void renderSquare(Vector2 position,float size,Color color,RenderTransformation transformation);
void renderRectangle(Vector2 position,Vector2 size,Color color,RenderTransformation transformation);
void renderChar(Vector2 position,char c,float scale,Color color,float thickness,RenderTransformation transformation);
void renderString(Vector2 position,String string,float scale,Color color,float thickness,RenderTransformation transformation);
void renderValueBar(Vector2 position,Vector2 size,Color color,float value,RenderTransformation transformation);
void renderSegment(Vector2 p1,Vector2 p2,float thickness,Color color,RenderTransformation transformation);

void renderFloor(Vector2 position,float size,Color* lighting,Vector2 world_position);
void renderTileLow(Vector2 position,float size,Color* lighting,Vector2 world_position);
void renderWall(Vector2 position,Vector2 size,Vector2 world_position,Vector2 world_size,int orientation,Color color);
void renderCorner(Vector2 position,Vector2 size,Vector2 world_position,int orientation,Color color);

void renderViewportSet(void);

#endif
