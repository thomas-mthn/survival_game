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
    TILE_BEE_WALL,
    TILE_GEYSER,
    TILE_WATER,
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

structure(TileAir){
    Gas gasses[GAS_ESIZE];
};

structure(Tile){
    TileType type;
    float temperature;
    union{
        struct{
            float health;
            union{
                int spawner_cooldown;
                float plant_matter;
                float power_buffer;
                float grow;
                struct{
                    float fuel;
                    PowerGrid* grid;
                };
            };
        };
        void* data;
    };
};

structure(Rule);

structure(RuleSet){
    float base_weight;
    int n_rule;
    Rule* rules;
};

structure(TileStatic){
    Color color;

    union{
        float power_output;
        float power_input;
    };

    RuleSet rule_generate;
    RuleSet rule_bee;
    
    bool grid_io : 1;
    bool grid_consumer : 1;
    bool grid_producer : 1;
};

float tileNeighbourInfluence(TileType neighbour_type,RuleSet ruleset,float weight);
TileType tileChooseTile(float* weights);
float* tileHealthGet(Tile* tile);
bool tileDamage(int x,int y,float damage);
Tile* tileGet(int x,int y);
void tileSet(Tile* tile,TileType type);
void tileTick(int x,int y);

extern TileStatic g_tile_static[];

#endif
