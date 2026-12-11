#include "entity.h"
#include "print.h"
#include "tile.h"

EntityItem* g_entity_items;
EntityGas* g_entity_gas;
EntityBee* g_entity_bees;
EntityPlayer g_player = {
    .position = {CHUNK_WIDTH / 2,CHUNK_WIDTH / 2},
    .health = 1,
    .gas = 1
};

static BeeMemory* memoryGet(EntityBee* entity,uint32 hash){
    uint32 index = hash;
    for(int j = countof(entity->memory);j--;){
        BeeMemory* memory = entity->memory + index % countof(entity->memory);
        if(memory->hash == hash || !memory->hash)
            return memory;
        index += 1;
    }
    return 0;
}

void entityTick(void){
    for(EntityBee* entity = g_entity_bees,*previous = 0;entity;){
        physicsTick(&entity->position,&entity->velocity,BEE_SIZE);
        switch(entity->state){
            case BEE_STATE_DECISION:{
                BeeMemory* memories[countof(g_neighbours)] = {0};
                bool is_air[countof(g_neighbours)] = {0};
                for(int i = countof(g_neighbours);i--;){
                    int x = entity->position.x + g_neighbours[i].x;
                    int y = entity->position.y + g_neighbours[i].y;
                    is_air[i] = tileGet(x,y)->type == TILE_AIR;
                    uint32 hash = mathHash(x & 0xFFFF | (y & 0xFFFF) << 16u);
                    BeeMemory* memory = memoryGet(entity,hash);
                    memories[i] = memory;
                    if(memory && !memory->hash)
                        memory->hash = hash;
                }
                float edit_score[countof(g_neighbours)] = {0};
                BeeState state[countof(g_neighbours)] = {0};
                TileType tile_type = TILE_NONE;
                for(int i = countof(memories);i--;){
                    if(!memories[i])
                        continue;
                    int x = entity->position.x + g_neighbours[i].x;
                    int y = entity->position.y + g_neighbours[i].y;
                    TileStatic* tile_s = g_tile_static + tileGet(x,y)->type;

                    float tile_weigths[TILE_ESIZE] = {0};
                    for(TileType j = TILE_ESIZE;j--;){
                        TileStatic* tile_s = g_tile_static + j;
                        float weight = tile_s->rule_bee.base_weight;
                        for(int k = countof(g_neighbours);k--;){
                            uint32 hash = mathHash(x + g_neighbours[k].x & 0xFFFF | (y + g_neighbours[k].y & 0xFFFF) << 16u);
                            BeeMemory* memory = memoryGet(entity,hash);
                            if(!memory->hash)
                                continue;
                            Tile* neighbour = tileGet(x + g_neighbours[k].x,y + g_neighbours[k].y);
                            weight = tileNeighbourInfluence(neighbour->type,tile_s->rule_bee,weight);
                            weight = tileNeighbourInfluence(j,g_tile_static[neighbour->type].rule_bee,weight);
                        }
                        tile_weigths[j] = weight;
                    }
                    float score_normalize[countof(tile_weigths)];
                    memoryCopy(score_normalize,tile_weigths,sizeof tile_weigths);
                    tile_type = tileChooseTile(score_normalize);
                    if(tile_type != TILE_NONE)
                        edit_score[i] = tile_weigths[tile_type];
                    
                    if(is_air[i]){
                        float move_score = 32 / (memories[i]->n_visit + 1.0f + randomReal() * MATH_EPSILON);
                        if(edit_score[i] < move_score){
                            edit_score[i] = move_score;
                            state[i] = BEE_STATE_MOVE;
                        }
                        else{
                            state[i] = BEE_STATE_BUILD;
                        }
                    }
                }
                float highest_score = edit_score[countof(memories) - 1];
                int highest_index = countof(memories) - 1;
                for(int i = countof(memories) - 1;i--;){
                    if(highest_score >= edit_score[i])
                        continue;
                    highest_score = edit_score[i];
                    highest_index = i;
                }
                int x = entity->position.x + g_neighbours[highest_index].x;
                int y = entity->position.y + g_neighbours[highest_index].y;
                entity->destination = (Vector2){x + 0.5f,y + 0.5f};
                if(is_air[highest_index]){
                    entity->state = state[highest_index];
                    if(entity->state == BEE_STATE_BUILD){
                        if(intersectSquareSquare(entity->position,entity->destination,BEE_SIZE,0.5f)){
                            entity->state = BEE_STATE_MOVE;
                            memories[highest_index]->n_visit += 1;
                        }
                        else{
                            Tile* tile = tileGet(entity->destination.x,entity->destination.y);
                            tileSet(tile,tile_type);
                            tile->health = 0;
                        }
                    }
                    else{
                        memories[highest_index]->n_visit += 1;
                    }
                }
                else{
                    entity->state = BEE_STATE_DESTROY;
                }
            } break;
            case BEE_STATE_BUILD:{
                Tile* tile = tileGet(entity->destination.x,entity->destination.y);
                tile->health += 0.001f;
                if(tile->health < 1)
                    break;
                tile->health = 1;
                entity->state = BEE_STATE_DECISION;
            } break;
            case BEE_STATE_DESTROY:{
                if(!tileDamage(entity->destination.x,entity->destination.y,0.001f))
                    entity->state = BEE_STATE_DECISION;
            } break;
            case BEE_STATE_MOVE:{
                if(vector2DistanceSquare(entity->position,entity->destination) < 0.25f){
                    entity->state = BEE_STATE_DECISION;
                    break;
                }
                Vector2 direction = vector2Direction(entity->position,entity->destination);
                direction.x *= 0.001f;
                direction.y *= 0.001f;
                entity->velocity.x += direction.x;
                entity->velocity.y += direction.y;
            } break;
        }
        previous = entity;
        entity = entity->next;
    }
    for(EntityItem* entity = g_entity_items,*previous = 0;entity;){
        physicsTick(&entity->position,&entity->velocity,ITEM_SIZE);
        if(vector2DistanceSquare(g_player.position,entity->position) > 4.0f)
            goto next_node;
        Vector2 relative = {
            g_player.position.x - entity->position.x,
            g_player.position.y - entity->position.y
        };
        Vector2 direction = vector2Normalize(relative);
        float distance = vector2DistanceSquare(g_player.position,entity->position);
        float strength = 0.01f / distance;
        entity->velocity.x += direction.x * strength;
        entity->velocity.y += direction.y * strength;
        if(vector2DistanceSquare(g_player.position,entity->position) < 0.125f){
            inventoryAdd(entity->item);
            if(previous)
                previous->next = entity->next;
            else
                g_entity_items = entity->next;
            EntityItem* item_free = entity;
            entity = entity->next;
            memoryFree(item_free);
            continue;
        }
    next_node:
        previous = entity;
        entity = entity->next;
    }
    for(EntityGas* entity = g_entity_gas,*previous = 0;entity;){
        entity->life_time -= 1;
        if(entity->life_time < 0){
            if(previous)
                previous->next = entity->next;
            else
                g_entity_gas = entity->next;
            EntityGas* item_free = entity;
            entity = entity->next;
            memoryFree(item_free);
            continue;
        }

        Tile* tile = tileGet(entity->position.x,entity->position.y);
        TileAir* air = tile->data;
        for(int i = countof(air->gasses[0].flow);i--;){
            float fraction = mathFract(entity->position.a[i > 1]);
            if(i & 1)
                fraction = -fraction;
            entity->velocity.a[i > 1] += air->gasses[entity->gas_type].flow[i] * fraction * 3.0f;
        }
        physicsTick(&entity->position,&entity->velocity,GAS_SIZE);
        previous = entity;
        entity = entity->next;
    }
}
