#include "entity.h"
#include "print.h"

EntityItem* g_entity_items;
EntityGas* g_entity_gas;
EntityBee* g_entity_bees;
EntityPlayer g_player = {
    .position = {CHUNK_WIDTH / 2,CHUNK_WIDTH / 2},
    .health = 1,
    .gas = 1
};

void entityTick(void){
    for(EntityBee* entity = g_entity_bees,*previous = 0;entity;){
        physicsTick(&entity->position,&entity->velocity,0.1f);
        switch(entity->state){
            case BEE_STATE_DECISION:{
                BeeMemory* memories[countof(g_neighbours)] = {0};
                for(int i = countof(g_neighbours);i--;){
                    int x = entity->position.x + g_neighbours[i].x;
                    int y = entity->position.y + g_neighbours[i].y;
                    if(tileGet(x,y)->type != TILE_AIR)
                        continue;
                    uint32 hash = mathHash(x & 0xFFFF | (y & 0xFFFF) << 16u);
                    uint32 index = hash;
                    
                    for(int j = countof(entity->memory);j--;){
                        BeeMemory* memory = entity->memory + index % countof(entity->memory);
                        if(memory->hash == hash){
                            memories[i] = memory;
                            break;
                        }
                        if(!memory->hash){
                            memory->hash = hash;
                            memories[i] = memory;
                            break;
                        }
                        index += 1;
                    }
                }
                int min_visit = INT_MAX;
                for(int i = countof(memories);i--;){
                    if(!memories[i])
                        continue;
                    if(memories[i]->n_visit < min_visit)
                        min_visit = memories[i]->n_visit;
                }
                int n_canidate = 0;
                for(int i = countof(memories);i--;){
                    if(!memories[i])
                        continue;
                    if(memories[i]->n_visit == min_visit)
                        n_canidate += 1;
                }
                if(!n_canidate)
                    break;
                int rng = mathRandom() % n_canidate;
                for(int i = countof(memories);i--;){
                    if(!memories[i] || memories[i]->n_visit != min_visit)
                        continue;
                    rng -= 1;
                    if(rng >= 0)
                        continue;
                    
                    int x = entity->position.x + g_neighbours[i].x;
                    int y = entity->position.y + g_neighbours[i].y;
                    entity->destination = (Vector2){x + 0.5f,y + 0.5f};
                    entity->state = BEE_STATE_MOVE;
                    memories[i]->n_visit += 1;
                    break;
                }
                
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
        physicsTick(&entity->position,&entity->velocity,0.1f);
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

        for(int i = countof(tile->gasses[0].flow);i--;){
            float fraction = mathFract(entity->position.a[i > 1]);
            if(i & 1)
                fraction = -fraction;
            entity->velocity.a[i > 1] += tile->gasses[entity->gas_type].flow[i] * fraction * 3.0f;
        }
        physicsTick(&entity->position,&entity->velocity,0.003f);
        previous = entity;
        entity = entity->next;
    }
}
