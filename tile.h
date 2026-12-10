#ifndef TILE_H
#define TILE_H

#include "langext.h"

structure(Color){
    float r,g,b;
};

structure(PowerGrid);

#define CHUNK_SIZE 6u
#define CHUNK_WIDTH (1 << CHUNK_SIZE)

typedef enum{
    TILE_NONE,
    TILE_AIR,
    TILE_SOLID,
    TILE_GENERATOR_GAS,
    TILE_COMBUSTION,
    TILE_COAL,
    TILE_METAL,
    TILE_PLANT,
    TILE_POWER_POLE,
    TILE_LIGHT,
    TILE_NEST,
    TILE_ESIZE,
} TileType;

typedef enum{
    GAS_BREATH,
    GAS_PLANT,
    GAS_BEE_GAS,
    GAS_ESIZE,
} GasType;

structure(Gas){
    float amount;
    float flow[4];
};

structure(Tile){
    TileType type;
    Gas gasses[GAS_ESIZE];
    float fuel;
    float plant_matter;
    float power_buffer;
    float temperature;
    float health;
    float grow;
    PowerGrid* grid;
    int spawner_cooldown;
};

structure(Rule);

structure(TileStatic){
    Color color;

    union{
        float power_output;
        float power_input;
    };

    float generate_weight;
    int n_generate_rules;
    Rule* generate_rules;
    
    bool grid_io : 1;
    bool grid_consumer : 1;
    bool grid_producer : 1;
};

Tile* tileGet(int x,int y);
void tileTick(int x,int y);

extern TileStatic g_tile_static[];

#endif
