#include "tile.h"
#include "langext.h"
#include "main.h"
#include "math.h"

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
            break;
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
