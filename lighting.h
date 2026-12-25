#ifndef LIGHTING_H
#define LIGHTING_H

#include "tile.h"
#include "vector2.h"

void lightingUpload(void);

Color lightingApply(Vector2 positio);

Color lightingFloorGet(Vector2 position,int x,int y,int tile_x,int tile_y);
Color lightingTileGet(Vector2 position,int x,int y,int index);

void lightingListAdd(Vector2 position,Color luminance);
void lightingListClear(void);

#endif
