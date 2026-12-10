#include "tile.h"
#include "langext.h"
#include "main.h"
#include "math.h"
#include "entity.h"

#define RULES_ADD(...) .generate_rules   = (Rule[]){__VA_ARGS__},\
                       .n_generate_rules = countof(((Rule[]){__VA_ARGS__}))

structure(Rule){
    TileType tile_type;
    float weight;
};

TileStatic g_tile_static[] = {
    [TILE_AIR] = {
        .generate_weight = 0.2f,
        .color = {0.1f,0.1f,0.1f},
        RULES_ADD({.tile_type = TILE_AIR,.weight = 4.0f}),
    },
    [TILE_SOLID] = {
        .color = {0.3f,0.3f,0.3f},
        .generate_weight = 0.5f,
        RULES_ADD({.tile_type = TILE_SOLID,.weight = 2.0f}),
    },
    [TILE_GENERATOR_GAS] = {
        .color = {0.6f,0.3f,0.1f},
        .grid_io = true,
        .grid_consumer = true,
        .power_input = 0.0001f
    },
    [TILE_COMBUSTION] = {
        .color = {0.3f,0.6f,0.5f},
        .grid_io = true,
        .grid_producer = true,
        .power_output = 0.0005f
    },
    [TILE_LIGHT] = {
        .color = {0.8f,0.55f,0.2f},
        .grid_io = true,
        .grid_consumer = true,
        .power_input = 0.00001f,
    },
    [TILE_POWER_POLE] = {
        .color = {0.7f,0.7f,0.3f},
        .grid_io = true,
    },
    [TILE_COAL] = {
        .color = {0.1f,0.1f,0.1f},
        .generate_weight = 0.1f,
        RULES_ADD(
                  {.tile_type = TILE_COAL,.weight = 3.0f},
                  {.tile_type = TILE_AIR,.weight = 0.1f}
                 ),
    },
    [TILE_METAL] = {
        .color = {0.7f,0.4f,0.2f},
        .generate_weight = 0.1f,
        RULES_ADD(
                  {.tile_type = TILE_METAL,.weight = 3.0f},
                  {.tile_type = TILE_AIR,.weight = 0.1f}
                 ),
    },
    [TILE_PLANT] = {
        .color = {0.15f,0.7f,0.2f},
        .generate_weight = 0.0125f,
        RULES_ADD({.tile_type = TILE_AIR,.weight = 16.0f}),
    },
    [TILE_NEST] = {
        .color = {0.8f,0.3f,0.2f},
        .generate_weight = 0.002f,
        RULES_ADD({.tile_type = TILE_AIR,.weight = 16.0f}),
    },
};

structure(Chunk){
    uint32 hash;
    Tile* tiles;
};

static Chunk chunk_hashtable[0x1000];

static void indexShuffle(int* arr,int size){
    for(int i = size - 1;i > 0;i--){
        int j = mathRandom() % (i + 1);

        int temp = arr[i];
        arr[i] = arr[j];
        arr[j] = temp;
    }
}

static Chunk* chunkGet(uint32 chunk_hash){
    Chunk* chunk = chunk_hashtable + chunk_hash % countof(chunk_hashtable);
    for(int i = chunk_hash + 1;;i++){
        if(chunk->hash == chunk_hash)
            return chunk;
        if(chunk->hash){
            chunk = chunk_hashtable + i % countof(chunk_hashtable);
            continue;
        }
        return chunk;
    }
    return 0;
}

static Tile* tileGetNoGen(int x,int y){
    unsigned chunk_hash = mathHash((x >> CHUNK_SIZE & 0x7FFF) << 16 | (y >> CHUNK_SIZE & 0x7FFF) | 0x8000);
    Chunk* chunk = chunkGet(chunk_hash);
    if(chunk->hash != chunk_hash)
        return 0;
    return chunk->tiles + ((x & CHUNK_WIDTH - 1) << CHUNK_SIZE | y & CHUNK_WIDTH - 1);
}

Tile* tileGet(int x,int y){
    unsigned chunk_hash = mathHash((x >> CHUNK_SIZE & 0x7FFF) << 16 | (y >> CHUNK_SIZE & 0x7FFF) | 0x8000);
    Chunk* chunk = chunkGet(chunk_hash);
    if(chunk->hash == chunk_hash)
        return chunk->tiles + ((x & CHUNK_WIDTH - 1) << CHUNK_SIZE | y & CHUNK_WIDTH - 1);

    chunk->hash = chunk_hash;
    chunk->tiles = virtualAllocate(CHUNK_WIDTH * CHUNK_WIDTH * sizeof(*chunk->tiles));
    int chunk_x = x & ~(CHUNK_WIDTH - 1);
    int chunk_y = y & ~(CHUNK_WIDTH - 1);
    static int indices[CHUNK_WIDTH * CHUNK_WIDTH];
    for(int i = CHUNK_WIDTH * CHUNK_WIDTH;i--;)
        indices[i] = i;
    indexShuffle(indices,CHUNK_WIDTH * CHUNK_WIDTH);
    for(int i = CHUNK_WIDTH * CHUNK_WIDTH;i--;){
        Tile* tile = chunk->tiles + indices[i];
        float tile_weigths[TILE_ESIZE] = {0};
        for(TileType j = countof(g_tile_static);j--;){
            TileStatic* tile_s = g_tile_static + j;
            float weight = tile_s->generate_weight;
            for(int k = countof(g_neighbours);k--;){
                int n_x = (x >> CHUNK_SIZE << CHUNK_SIZE) + indices[i] / CHUNK_WIDTH + g_neighbours[k].x;
                int n_y = (y >> CHUNK_SIZE << CHUNK_SIZE) + indices[i] % CHUNK_WIDTH + g_neighbours[k].y;
                Tile* neighbour = tileGetNoGen(n_x,n_y);
                if(!neighbour)
                    continue;
                for(int l = tile_s->n_generate_rules;l--;){
                    Rule* rule = tile_s->generate_rules + l;
                    if(rule->tile_type != neighbour->type)
                        continue;
                    weight *= rule->weight;
                }
                TileStatic* neighbour_static = g_tile_static + neighbour->type;
                for(int l = neighbour_static->n_generate_rules;l--;){
                    Rule* rule = neighbour_static->generate_rules + l;
                    if(rule->tile_type != j)
                        continue;
                    weight *= rule->weight;
                }
            }
            tile_weigths[j] = weight;
        }
        float acc = 0;
        for(TileType j = countof(g_tile_static);j--;)
            acc += tile_weigths[j];
        for(TileType j = countof(g_tile_static);j--;)
            tile_weigths[j] /= acc;
        float rng = randomReal();
        for(TileType j = countof(g_tile_static);j--;){
            rng -= tile_weigths[j];
            if(rng > 0)
                continue;
            tile->type = j;
            break;
        }
    tiletype_set:
        tile->temperature = 20;
        tile->health = 1;
    }

    if(!chunk_x && !chunk_y){
        for(int i = 8 * 8;i--;){
            int x = CHUNK_WIDTH / 2 - 8 / 2 + i / 8;
            int y = CHUNK_WIDTH / 2 - 8 / 2 + i % 8;
            Tile* tile = chunk->tiles + x * CHUNK_WIDTH + y;
            tile->type = TILE_AIR;
            tile->gasses[GAS_BREATH].amount = 0.3f;
        }
    }

    return chunk->tiles + ((x & CHUNK_WIDTH - 1) << CHUNK_SIZE | y & CHUNK_WIDTH - 1);
}

void tileTick(int x,int y){
    Tile* tile = tileGet(x,y);

    switch(tile->type){
        case TILE_NEST:{
            tile->spawner_cooldown -= 1;
            if(tile->spawner_cooldown > 0)
                break;
            tile->spawner_cooldown = 0x1000;
            for(int i = countof(g_neighbours);i--;){
                Tile* neighbour = tileGet(x + g_neighbours[i].x,y + g_neighbours[i].y);
                if(neighbour->type != TILE_AIR)
                    continue;
                EntityBee* bee = memoryAllocateZero(sizeof *bee);
                bee->next = g_entity_bees;
                bee->position = (Vector2){x + g_neighbours[i].x + 0.5f,y + g_neighbours[i].y + 0.5f};
                g_entity_bees = bee;
                break;
            }
        } break;
        case TILE_AIR:{
            for(int i = countof(g_neighbours);i--;){
                Tile* side = tileGet(x + g_neighbours[i].x,y + g_neighbours[i].y);
                if(side->type != TILE_AIR)
                    continue;
                Gas* tile_breath = tile->gasses + GAS_BREATH;
                Gas* tile_plant = tile->gasses + GAS_PLANT;
                Gas* side_breath = side->gasses + GAS_BREATH;
                Gas* side_plant = side->gasses + GAS_PLANT;
                float flow = tile_breath->amount + tile_plant->amount - side_breath->amount - side_plant->amount;
                if(flow > 0){
                    flow *= FLOW_FACTOR;
                    float sum = tile_breath->amount + tile_plant->amount;
                    float gas = tile_breath->amount / sum;
                    float plant_gas = tile_plant->amount / sum;
                    tile_breath->amount -= gas * flow;
                    tile_plant->amount -= plant_gas * flow;
                    side_breath->amount += gas * flow;
                    side_plant->amount += plant_gas * flow;
                    tile_breath->flow[i] += gas * flow;
                    tile_plant->flow[i] += plant_gas * flow;
                    side_breath->flow[i ^ 1] -= gas * flow;
                    side_plant->flow[i ^ 1] -= plant_gas * flow;
                }
                float sum = tile_breath->amount + tile_plant->amount;
                if(sum < MATH_EPSILON)
                    continue;
                float gas_1 = tile_breath->amount / sum;
                float plant_gas_1 = tile_plant->amount / sum;
                sum = side_breath->amount + side_plant->amount;
                if(sum < MATH_EPSILON)
                    continue;
                float gas_2 = side_breath->amount / sum;
                float plant_gas_2 = side_plant->amount / sum;

                float flow_gas = (gas_1 - gas_2) * tile_breath->amount * FLOW_FACTOR * 0.5f;
                tile_breath->amount -= flow_gas;
                side_breath->amount += flow_gas;

                float flow_gas_plant = (plant_gas_1 - plant_gas_2) * tile_plant->amount * FLOW_FACTOR * 0.5f;
                tile_plant->amount -= flow_gas_plant;
                side_plant->amount += flow_gas_plant;

                tile_breath->flow[i] += flow_gas;
                tile_plant->flow[i] += flow_gas_plant;

                side_breath->flow[i ^ 1] -= flow_gas;
                side_plant->flow[i ^ 1] -= flow_gas_plant;
            }
        } break;
        case TILE_PLANT:{
            for(int i = countof(g_neighbours);i--;){
                Tile* side = tileGet(x + g_neighbours[i].x,y + g_neighbours[i].y);
                if(side->type != TILE_AIR)
                    continue;
                float inhale = mathMin(side->gasses[GAS_PLANT].amount,0.00015f);
                side->gasses[GAS_PLANT].amount -= inhale;
                side->gasses[GAS_BREATH].amount += inhale;
                tile->grow += inhale;
                if(tile->grow < 1)
                    continue;
                side->type = TILE_PLANT;
                side->grow = 0;
                tile->grow = 0;
            }
        } break;
    }
    for(int i = countof(g_neighbours);i--;){
        Tile* side = tileGet(x + g_neighbours[i].x,y + g_neighbours[i].y);
        float flow = tile->temperature - side->temperature;
        flow *= FLOW_FACTOR;
        tile->temperature -= flow;
        side->temperature += flow;
    }
}
