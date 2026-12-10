#ifndef MAIN_H
#define MAIN_H

#include "langext.h"
#include "memory.h"

structure(Vector2i){
    int x;
    int y;
};

structure(Color){
    float r,g,b;
};

structure(Surface){
    int screen;
    size_t window;
    void* display;
    Vector2i pixel_size;
};

float randomReal(void);

extern Surface g_surface;
extern MemoryArena g_arena_frame;

static Vector2i g_neighbours[] = {
    { 1,0},
    {-1,0},
    {0, 1},
    {0,-1},
};

#endif
