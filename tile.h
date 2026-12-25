#ifndef TILE_H
#define TILE_H

#include "langext.h"
#include "string.h"
#include "powergrid.h"

structure(Color){
    float r,g,b;
};

#define CHUNK_WIDTH (1u << 4u)
#define CHUNK_SIZE (CHUNK_WIDTH * CHUNK_WIDTH)

#define FARM_DIRT_MAX 0x40
#define FARM_GROWN 0x10

#define TILE_LIST \
    X(NONE) X(AIR) X(SOLID) X(GENERATOR_GAS) \
        X(COMBUSTION) X(COAL) X(METAL) X(PLANT) \
        X(POWER_POLE) X(LIGHT) X(NEST) X(BEE_WALL) \
        X(GEYSER) X(WATER) X(PUMP) X(FARM) X(DIRT) \
        X(CHEST) X(WALL) X(DOOR)

typedef enum{
#define X(name) TILE_##name,
    TILE_LIST
#undef X
    TILE_ESIZE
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

#define ITEM_LIST \
    X(POWER_WIRE) X(TORCH) X(BERRY) X(PIPE) \
        X(BUCKET) 

typedef enum{
    ITEM_NONE = TILE_ESIZE - 1,
#define X(name) ITEM_##name,
    ITEM_LIST
#undef X
    ITEM_ESIZE
} ItemType;

structure(Item){
    union{
        int type;
        TileType tile_type;
        ItemType item_type;
    };
    int count;
    float durability;
    bool activated : 1;
};

structure(ItemStatic){
    bool single;
};

structure(TileChest){
    Gas gasses[GAS_ESIZE];
    Item item[0x10];
};

structure(TileAir){
    Gas gasses[GAS_ESIZE];
};

structure(TileGas){
    Gas gasses[GAS_ESIZE];
    
    //water
    float amount;
    
    //door
    bool open;

    //power
    float fuel;
    PowerGrid* grid;
};

structure(Tile){
    TileType type;
    float temperature;
    union{
        //farm
        struct{
            bool plant;
            int8 plant_growth;
            int8 farm_water;
            int8 farm_dirt;
        };

        int spawner_cooldown;
                
        float plant_matter;
        float power_buffer;
        //plant
        float grow;
            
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
    bool low : 1;
    bool floor : 1;
    bool placeable : 1;
    bool has_gas : 1;
};

float tileNeighbourInfluence(TileType neighbour_type,RuleSet ruleset,float weight);
TileType tileChooseTile(float* weights);
PowerGrid* tilePowerGridGet(Tile* tile);
void tilePowerGridSet(Tile* tile,PowerGrid* grid);
Gas* tileGasGet(Tile* tile);

Tile* tileGetInt(int x,int y);
Tile* tileGetFloat(float x,float y);
#define tileGet(X,Y) generic((X,Y),float: tileGetFloat,default:tileGetInt)(X,Y)

void tileSet(Tile* tile,TileType type);
void tileTick(int x,int y);
void tileTickPeriodic(int x,int y);

void chunkDeleteAll(void);
void chunkSerialize(void);
void chunkDeserialize(char* data,int length);

String itemNameGet(int type);

extern String g_tile_names[];
extern String g_item_names[];
extern TileStatic g_tile_static[];
extern ItemStatic g_item_static[];
#endif
