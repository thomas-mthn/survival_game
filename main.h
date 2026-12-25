#ifndef MAIN_H
#define MAIN_H

#include "langext.h"
#include "memory.h"
#include "vector2.h"
#include "tile.h"

#define FLOW_FACTOR 0.003f
#define PLAYER_SIZE 0.3f

structure(Surface){
    int screen;
    size_t window;
    void* display;
    Vector2i pixel_size;
    Vector2 aspect_ratio;
};

structure(Settings){
    bool lighting;
    bool vsync;
    bool vulkan;
};

structure(GameTime){
    unsigned tick;
    unsigned time;
    float frame_delta;
};

float randomReal(void);
Vector2 tilePositionTransform(Vector2 position);
void physicsTick(Vector2* position,Vector2* velocity,float size);
void itemAdd(Item* to,Item item);
Item* inventorySlotGet(Item item);
bool intersectSquareSquare(Vector2 square1_pos,Vector2 square2_pos,float square1_size,float square2_size);
unsigned randomSeed(void);

bool tileLineOfSightCorner(Vector2 position_1,Vector2 position_2);
bool lineOfSight(Vector2 position_1,Vector2 position_2);

extern Surface g_surface;
extern MemoryArena g_arena_frame;
extern MemoryArena g_arena_world;
extern AllocatorFreeList g_allocator_world;
extern Settings g_settings;
extern GameTime g_time;
extern unsigned g_random_seed;
extern float g_camera_zoom;

static Vector2i g_neighbours[] = {
    { 1,0},
    {-1,0},
    {0, 1},
    {0,-1},
};

#endif
