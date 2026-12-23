#ifndef POWERGRID_H
#define POWERGRID_H

#include "vector2.h"
#include "memory.h"

structure(Tile);
structure(TileNode);

structure(PowerConnection){
    PowerConnection* next;
    Tile* tile_source;
    Tile* tile_desination;
    Vector2i source;
    Vector2i destination;
};

structure(PowerGrid){
    PowerGrid* next;
    AllocatorFreeList allocator;
    TileNode* consumers;
    TileNode* producers;
    PowerConnection* connection_list;
    float satisfaction;
};

void powerGridTileRemove(Tile* tile);
bool powerGridWireAdd(Vector2i position,Vector2i wire_position);
void powerGridTick(void);

extern PowerGrid* powergrid_list;

#endif
