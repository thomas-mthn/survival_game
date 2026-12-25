#include "tile.h"
#include "langext.h"
#include "main.h"
#include "math.h"
#include "entity.h"
#include "print.h"
#include "storage.h"
#include "powergrid.h"

String g_tile_names[] = {
#define X(name) STRING_LITERAL(#name),
    TILE_LIST
#undef X
};

String g_item_names[] = {
#define X(name) STRING_LITERAL(#name),
    ITEM_LIST
#undef X
};

String itemNameGet(int type){    
    return type < TILE_ESIZE ? g_tile_names[type] : g_item_names[type - TILE_ESIZE];
}

#define RULES_ADD(...) .rules   = (Rule[]){__VA_ARGS__},\
                       .n_rule = countof(((Rule[]){__VA_ARGS__}))

structure(Rule){
    TileType tile_type;
    float weight;
};

TileStatic g_tile_static[TILE_ESIZE] = {
    [TILE_AIR] = {
        .color = {0.1f,0.1f,0.1f},
        .rule_generate = {
            .base_weight = 0.2f,
            RULES_ADD({.tile_type = TILE_AIR,.weight = 4.0f}),
        },
        .rule_bee = {
            .base_weight = 1.0f,
        },
        .unbreakable = true,
        .floor = true,
    },
    [TILE_SOLID] = {
        .color = {0.3f,0.3f,0.3f},
        .rule_generate = {
            .base_weight = 0.5f,
            RULES_ADD({.tile_type = TILE_SOLID,.weight = 2.0f}),
        },
    },
    [TILE_GENERATOR_GAS] = {
        .color = {0.6f,0.3f,0.1f},
        .grid_io = true,
        .grid_consumer = true,
        .power_input = 0.0001f,
        .low = true,
        .placeable = true,
    },
    [TILE_COMBUSTION] = {
        .color = {0.3f,0.6f,0.5f},
        .grid_io = true,
        .grid_producer = true,
        .power_output = 0.0005f,
        .low = true,
        .placeable = true,
    },
    [TILE_LIGHT] = {
        .color = {0.8f,0.55f,0.2f},
        .grid_io = true,
        .grid_consumer = true,
        .power_input = 0.00001f,
        .low = true,
        .placeable = true,
    },
    [TILE_POWER_POLE] = {
        .color = {0.7f,0.7f,0.3f},
        .grid_io = true,
        .low = true,
        .placeable = true,
    },
    [TILE_COAL] = {
        .color = {0.05f,0.05f,0.05f},
        .rule_generate = {
            .base_weight = 0.1f,
            RULES_ADD(
                      {.tile_type = TILE_COAL,.weight = 3.0f},
                      {.tile_type = TILE_AIR,.weight = 0.1f}
                     ),
        }
    },
    [TILE_METAL] = {
        .color = {0.7f,0.4f,0.2f},
        .rule_generate = {
            .base_weight = 0.1f,
            RULES_ADD(
                      {.tile_type = TILE_METAL,.weight = 3.0f},
                      {.tile_type = TILE_AIR,.weight = 0.1f}
                     ),
        }
    },
    [TILE_PLANT] = {
        .color = {0.15f,0.7f,0.2f},
        .rule_generate = {
            .base_weight = 0.0125f,
            RULES_ADD({.tile_type = TILE_AIR,.weight = 16.0f}),
        }

    },
    [TILE_NEST] = {
        .color = {0.8f,0.3f,0.2f},
        .rule_generate = {
            .base_weight = 0.002f,
            RULES_ADD({.tile_type = TILE_AIR,.weight = 16.0f}),
        }
    },
    [TILE_BEE_WALL] = {
        .color = {0.5f,0.3f,0.15f},
        .rule_bee = {
            .base_weight = 1.0f,
            RULES_ADD({.tile_type = TILE_AIR,.weight = 4.0f},{.tile_type = TILE_BEE_WALL,.weight = 0.0f}),
        }
    },
    [TILE_WATER] = {
        .color = {0.05f,0.3f,0.9f},
        .unbreakable = true,
        .floor = true,
    },
    [TILE_GEYSER] = {
        .color = {0.9f,0.9f,0.9f},
        .unbreakable = true,
        .rule_generate = {
            .base_weight = 0.002f,
            RULES_ADD({.tile_type = TILE_AIR,.weight = 16.0f}),
        },
    },
    [TILE_FARM] = {
        .color = {0.5f,0.3f,0.15f},
        .low = true,
        .placeable = true,
    },
    [TILE_DIRT] = {
        .color = {0.3f,0.2f,0.07f},
        .rule_generate = {
            .base_weight = 0.1f,
            RULES_ADD({.tile_type = TILE_DIRT,.weight = 4.0f}),
        },
    },
    [TILE_CHEST] = {
        .color = {0.3f,0.2f,0.07f},
        .low = true,
        .placeable = true,
    },
    [TILE_WALL] = {
        .color = {0.6f,0.2f,0.1f},
        .placeable = true,
    },
    [TILE_DOOR] = {
        .color = {0.4f,0.1f,0.05f},
        .placeable = true,
    },
};

ItemStatic g_item_static[ITEM_ESIZE] = {
    [ITEM_TORCH] = {
        .single = true,
    }
};

structure(Chunk){
    Tile tiles[CHUNK_SIZE];
};

structure(ChunkHash){
    uint32 hash;
    Chunk* chunk;
};

static ChunkHash chunk_hashtable[0x1000];

void chunkDeleteAll(void){
    memoryZero(chunk_hashtable,sizeof(chunk_hashtable));
}

static void indexShuffle(int* arr,int size){
    for(int i = size - 1;i > 0;i--){
        int j = randomSeed() % (i + 1);

        int temp = arr[i];
        arr[i] = arr[j];
        arr[j] = temp;
    }
}

static ChunkHash* chunkGet(uint32 chunk_hash){
    ChunkHash* chunk = chunk_hashtable + chunk_hash % countof(chunk_hashtable);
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

void chunkSerialize(void){
    int size = 0;
    for(int i = countof(chunk_hashtable);i--;){
        ChunkHash* hash = chunk_hashtable + i;
        if(!hash->chunk)
            continue;
        size += sizeof hash->hash;
        Chunk* chunk = hash->chunk;
        size += countof(chunk->tiles);
#if 0
        for(int j = countof(chunk->tiles);j--;){
            Tile* tile = chunk->tiles + j;
        }
#endif
    }
    char* data = memoryArenaAllocate(&g_arena_frame,size);
    char* data_ptr = data;
    for(int i = countof(chunk_hashtable);i--;){
        ChunkHash* hash = chunk_hashtable + i;
        if(!hash->chunk)
            continue;
        *(uint32*)data_ptr = hash->hash;
        data_ptr += sizeof hash->hash;
        Chunk* chunk = hash->chunk;
        for(int j = countof(chunk->tiles);j--;){
            Tile* tile = chunk->tiles + j;
            *data_ptr++ = tile->type;
        }
    }
    storageFileWrite(data,size,"world/save.wld");
}

void chunkDeserialize(char* data,int length){
    char* end_ptr = data + length;
    while(data < end_ptr){
        uint32 hash = *(uint32*)data;
        data += sizeof hash;
        ChunkHash* c_hash = chunkGet(hash);
        c_hash->hash = hash;
        c_hash->chunk = memoryArenaAllocateZero(&g_arena_world,sizeof *c_hash->chunk);
        Chunk* chunk = c_hash->chunk;
        for(int j = countof(chunk->tiles);j--;){
            tileSet(chunk->tiles + j,*data);
            data += 1;
        }
    }
}

static Tile* tileGetNoGen(int x,int y){
    unsigned chunk_hash = mathHash((x / CHUNK_WIDTH & 0x7FFF) << 16 | (y / CHUNK_WIDTH & 0x7FFF) | 0x8000);
    ChunkHash* chunk = chunkGet(chunk_hash);
    if(chunk->hash != chunk_hash)
        return 0;
    return chunk->chunk->tiles + ((x & CHUNK_WIDTH - 1) * CHUNK_WIDTH | y & CHUNK_WIDTH - 1);
}

float tileNeighbourInfluence(TileType neighbour_type,RuleSet ruleset,float weight){
    for(int l = ruleset.n_rule;l--;){
        Rule* rule = ruleset.rules + l;
        if(rule->tile_type != neighbour_type)
            continue;
        weight *= rule->weight;
    }
    return weight;
}

TileType tileChooseTile(float* weights){
    float acc = 0;
    for(TileType j = countof(g_tile_static);j--;)
        acc += weights[j];
    if(acc <= MATH_EPSILON)
        return TILE_NONE;
    for(TileType j = countof(g_tile_static);j--;)
        weights[j] /= acc;
    float rng = (float)(randomSeed() & 0xFFFF) / 0x10000;
    for(TileType j = countof(g_tile_static);j--;){
        rng -= weights[j];
        if(rng > 0)
            continue;
        return j;
    }
    return TILE_NONE;
}

PowerGrid* tilePowerGridGet(Tile* tile){
    switch(tile->type){
        default:{
            return ((TilePowerIO*)tile->data)->grid;
        } break;
    }
}

void tilePowerGridSet(Tile* tile,PowerGrid* grid){
    switch(tile->type){
        default:{
            ((TilePowerIO*)tile->data)->grid = grid;
        } break;
    }
}

void tileSet(Tile* tile,TileType type){
    if(tile->type == type)
        return;
    TileStatic* tile_s = g_tile_static + tile->type;
    
    if(tile_s->grid_io)
        powerGridTileRemove(tile);
    
    switch(tile->type){
        case TILE_AIR: case TILE_WATER:{
            allocatorFreeListFree(&g_allocator_world,tile->data);
        } break;
        default:{
            TileStatic* tile_s = g_tile_static + tile->type;
            if(tile_s->grid_io)
                allocatorFreeListFree(&g_allocator_world,tile->data);
        } break;
    }
    switch(type){
        case TILE_FARM:{
            tile->plant = false;
            tile->plant_growth = 0;
        } break;
        case TILE_CHEST:{
            tile->data = allocatorFreeListAllocZero(&g_allocator_world,sizeof(TileChest));
        } break;
        case TILE_WATER:{
            tile->data = allocatorFreeListAllocZero(&g_allocator_world,sizeof(TileWater));
        } break;
        case TILE_AIR:{
            tile->data = allocatorFreeListAllocZero(&g_allocator_world,sizeof(TileAir));
        } break;
        default:{
            TileStatic* tile_s = g_tile_static + type;
            if(tile_s->grid_io)
                tile->data = allocatorFreeListAllocZero(&g_allocator_world,sizeof(TilePowerIO));
        } break;
    }
    tile->type = type;
}

Tile* tileGetInt(int x,int y){
    unsigned chunk_hash = mathHash((x / CHUNK_WIDTH & 0x7FFF) << 16 | (y / CHUNK_WIDTH & 0x7FFF) | 0x8000);
    ChunkHash* chunk = chunkGet(chunk_hash);
    if(chunk->hash == chunk_hash)
        return chunk->chunk->tiles + ((x & CHUNK_WIDTH - 1) * CHUNK_WIDTH | y & CHUNK_WIDTH - 1);
    //chunk generation
    chunk->hash = chunk_hash;
    chunk->chunk = memoryArenaAllocateZero(&g_arena_world,sizeof *chunk->chunk);
    int chunk_x = (int)(x & ~(CHUNK_WIDTH - 1)) / (int)CHUNK_WIDTH;
    int chunk_y = (int)(y & ~(CHUNK_WIDTH - 1)) / (int)CHUNK_WIDTH;
    static int indices[CHUNK_SIZE];
    for(int i = CHUNK_SIZE;i--;)
        indices[i] = i;
    indexShuffle(indices,CHUNK_SIZE);
    for(int i = CHUNK_SIZE;i--;){
        Tile* tile = chunk->chunk->tiles + indices[i];
        float tile_weigths[TILE_ESIZE] = {0};
        for(TileType j = countof(g_tile_static);j--;){
            TileStatic* tile_s = g_tile_static + j;
            float weight = tile_s->rule_generate.base_weight;
            for(int k = countof(g_neighbours);k--;){
                int n_x = (x / CHUNK_WIDTH * CHUNK_WIDTH) + indices[i] / CHUNK_WIDTH + g_neighbours[k].x;
                int n_y = (y / CHUNK_WIDTH * CHUNK_WIDTH) + indices[i] % CHUNK_WIDTH + g_neighbours[k].y;
                Tile* neighbour = tileGetNoGen(n_x,n_y);
                if(!neighbour)
                    continue;
                weight = tileNeighbourInfluence(neighbour->type,tile_s->rule_generate,weight);
                weight = tileNeighbourInfluence(j,g_tile_static[neighbour->type].rule_generate,weight);
            }
            tile_weigths[j] = weight;
        }
        tileSet(tile,tileChooseTile(tile_weigths));
    }
#if 1
    if(chunk_x == 0 && chunk_y == 0){
        int spawn_air_size = 1 << 3;
        for(int i = spawn_air_size * spawn_air_size;i--;){
            int x = CHUNK_WIDTH / 2 - spawn_air_size / 2 + i / spawn_air_size;
            int y = CHUNK_WIDTH / 2 - spawn_air_size / 2 + i % spawn_air_size;
            Tile* tile = chunk->chunk->tiles + x * CHUNK_WIDTH + y;
            tileSet(tile,TILE_AIR);
            TileAir* air = tile->data;
            air->gasses[GAS_BREATH].amount = 0.3f;
        }
    }
#endif
    return chunk->chunk->tiles + ((x & CHUNK_WIDTH - 1) * CHUNK_WIDTH | y & CHUNK_WIDTH - 1);
}

Tile* tileGetFloat(float x,float y){
    return tileGetInt(mathFloor(x),mathFloor(y));
}

void tileTickPeriodic(int x,int y){
    Tile* tile = tileGet(x,y);
    switch(tile->type){
        case TILE_NEST:{
#if 0
            tile->spawner_cooldown -= 1;
            if(tile->spawner_cooldown > 0)
                break;
            
            tile->spawner_cooldown = 0x10;
            for(int i = countof(g_neighbours);i--;){
                Tile* neighbour = tileGet(x + g_neighbours[i].x,y + g_neighbours[i].y);
                if(neighbour->type != TILE_AIR)
                    continue;
                Vector2 spawn_position = {x + g_neighbours[i].x + 0.5f,y + g_neighbours[i].y + 0.5f};
                if(entityQuery(spawn_position,1,ENTITY_BEE))
                    continue;
                EntityBee* bee = memoryAllocateZero(sizeof *bee);
                bee->next = g_entity_bees;
                bee->base.position = spawn_position;
                g_entity_bees = bee;
                break;
            }
#endif
        } break;
        case TILE_GEYSER:{
            for(int i = countof(g_neighbours);i--;){
                Tile* neighbour = tileGet(x + g_neighbours[i].x,y + g_neighbours[i].y);
                if(neighbour->type == TILE_AIR)
                    tileSet(neighbour,TILE_WATER);
                if(neighbour->type == TILE_WATER){
                    TileWater* water = neighbour->data;
                    water->amount += 0.001f;
                    water->amount = mathMin(water->amount,1);
                }
            }
        } break;
        case TILE_FARM:{
            if(!tile->plant || tile->plant_growth >= FARM_GROWN || !tile->farm_dirt)
                break;
            if(mathRandom() % 0x10 == 0){
                tile->plant_growth += 1;
                tile->farm_dirt -= 1;
            }
        } break;
    }
}

void tileTick(int x,int y){
    Tile* tile = tileGet(x,y);
    switch(tile->type){
        case TILE_DOOR:{
            if(tile->open){
                tile->openess += 0.01f * g_time.frame_delta;
                tile->openess = mathMax(tile->openess,1);
            }
            else{
                tile->openess -= 0.01f * g_time.frame_delta;
                tile->openess = mathMin(tile->openess,0);
            }
        } break;
        case TILE_WATER:{
            TileWater* water = tile->data;
            if(water->amount <= 0.3f)
                break;
            for(int i = countof(g_neighbours);i--;){
                Tile* neighbour = tileGet(x + g_neighbours[i].x,y + g_neighbours[i].y);
                if(neighbour->type == TILE_AIR){
                    tileSet(neighbour,TILE_WATER);
                    TileWater* neighbour_water = neighbour->data;
                    neighbour_water->amount = water->amount - 0.3f;
                    water->amount = 0.3f; 
                }
                else if(neighbour->type == TILE_WATER){
                    TileWater* neighbour_water = neighbour->data;
                    float flow = water->amount - neighbour_water->amount - 0.3f;
                    if(flow <= 0)
                        continue;
                    neighbour_water->amount += flow;
                }
            }
        } break;
        case TILE_AIR:{
            for(int i = countof(g_neighbours);i--;){
                Tile* side = tileGet(x + g_neighbours[i].x,y + g_neighbours[i].y);
                if(side->type != TILE_AIR)
                    continue;
                TileAir* tile_air = tile->data;
                TileAir* side_air = side->data;
                Gas* tile_breath = tile_air->gasses + GAS_BREATH;
                Gas* tile_plant = tile_air->gasses + GAS_PLANT;
                Gas* side_breath = side_air->gasses + GAS_BREATH;
                Gas* side_plant = side_air->gasses + GAS_PLANT;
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
            float spawn_change = randomReal() * 0x4 / g_time.frame_delta;
            TileAir* air = tile->data;
            if(air->gasses[GAS_BREATH].amount > spawn_change){
                EntityGas* entity = memoryAllocateZero(sizeof *entity);
                entity->life_time = 0x40;
                entity->gas_type = GAS_BREATH;
                entity->position = (Vector2){x + randomReal(),y + randomReal()};
                entity->next = g_entity_gas;
                g_entity_gas = entity;
            }
            spawn_change = randomReal() * 0x4 / g_time.frame_delta;
            if(air->gasses[GAS_PLANT].amount > spawn_change){
                EntityGas* entity = memoryAllocateZero(sizeof *entity);
                entity->life_time = 0x40;
                entity->gas_type = GAS_PLANT;
                entity->position = (Vector2){x + randomReal(),y + randomReal()};
                entity->next = g_entity_gas;
                g_entity_gas = entity;
            }
        } break;
        case TILE_PLANT:{
            for(int i = countof(g_neighbours);i--;){
                Tile* side = tileGet(x + g_neighbours[i].x,y + g_neighbours[i].y);
                if(side->type != TILE_AIR)
                    continue;
                TileAir* air = side->data;
                float inhale = mathMin(air->gasses[GAS_PLANT].amount,0.00015f);
                air->gasses[GAS_PLANT].amount -= inhale;
                air->gasses[GAS_BREATH].amount += inhale;
                tile->grow += inhale;
                if(tile->grow < 1)
                    continue;
                tileSet(side,TILE_PLANT);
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
