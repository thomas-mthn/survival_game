#ifndef TILE_H
#define TILE_H

#include "langext.h"

structure(Color){
    float r,g,b;
};

structure(PowerGrid);

#define CHUNK_WIDTH (1u << 4u)
#define CHUNK_SIZE (CHUNK_WIDTH * CHUNK_WIDTH)

#define FARM_DIRT_MAX 0x40
#define FARM_GROWN 0x10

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
    TILE_PUMP,
    TILE_FARM,
    TILE_DIRT,
    TILE_CHEST,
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

typedef enum{
    ITEM_POWER_WIRE = TILE_ESIZE,
    ITEM_TORCH,
    ITEM_BERRY,
    ITEM_PIPE,
    ITEM_BUCKET,
} ItemType;

structure(Item){
    union{
        int type;
        TileType tile_type;
        ItemType item_type;
    };
    int count;
    bool activated : 1;
};

structure(TileChest){
    float health;
    Item item[0x10];
};

structure(TileAir){
    Gas gasses[GAS_ESIZE];
};

structure(TileWater){
    Gas gasses[GAS_ESIZE];
    float amount;
};

structure(TilePowerIO){
    float health;
    float fuel;
    PowerGrid* grid;
};

structure(Tile){
    TileType type;
    float temperature;
    union{
        struct{
            float health;
            union{
                //farm
                struct{
                    bool plant;
                    int8 plant_growth;
                    int8 farm_water;
                    int8 farm_dirt;
                };
                //nest
                int spawner_cooldown;
                
                float plant_matter;
                float power_buffer;
                //plant
                float grow;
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
    bool unbreakable : 1;
};

float tileNeighbourInfluence(TileType neighbour_type,RuleSet ruleset,float weight);
TileType tileChooseTile(float* weights);
float* tileHealthGet(Tile* tile);
PowerGrid* tilePowerGridGet(Tile* tile);
void tilePowerGridSet(Tile* tile,PowerGrid* grid);
bool tileDamage(int x,int y,float damage);
Tile* tileGet(int x,int y);
void tileSet(Tile* tile,TileType type);
void tileTick(int x,int y);
void tileTickPeriodic(int x,int y);

extern TileStatic g_tile_static[];

#endif
