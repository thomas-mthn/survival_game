#include <float.h>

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

structure(EntityTreeNode){
    bool leaf;
    union{
        EntityTreeNode* children[4];
        EntityBase* entities[4];
    };
};

static EntityTreeNode quad_tree_bee = {.leaf = true};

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

static Vector2 root_pos;
static Vector2 root_size;

static void nodeInsert(EntityTreeNode* tree,EntityBase* base){
    for(;;){
        EntityTreeNode* node = tree;
        Vector2 node_pos = root_pos;
        Vector2 node_size = root_size;
        while(!node->leaf){
            int index = (node_pos.x < base->position.x) | (node_pos.y < base->position.y) << 1;
            node_size.x /= 2;
            node_size.y /= 2;
            node_pos.x += node_pos.x < base->position.x ? node_size.x : -node_size.x;
            node_pos.y += node_pos.y < base->position.y ? node_size.y : -node_size.y;
            node = node->children[index];
        }
        for(int i = countof(node->entities);i--;){
            if(!node->entities[i]){
                node->entities[i] = base;
                return;
            }
        }
        ASSERT(node_size.x < MATH_EPSILON || node_size.y < MATH_EPSILON);
        node->leaf = false;
        EntityTreeNode* insert[] = {
            memoryArenaAllocateZero(&g_arena_frame,sizeof **insert),
            memoryArenaAllocateZero(&g_arena_frame,sizeof **insert),
            memoryArenaAllocateZero(&g_arena_frame,sizeof **insert),
            memoryArenaAllocateZero(&g_arena_frame,sizeof **insert),
        };
        for(int i = countof(node->entities);i--;){
            EntityBase* child = node->entities[i];
            int index = (node_pos.x < child->position.x) | (node_pos.y < child->position.y) << 1;
            for(int j = countof(node->entities);j--;){
                if(!insert[index]->entities[j]){
                    insert[index]->entities[j] = child;
                    break;
                }
            }
        }
        for(int i = countof(node->children);i--;){
            insert[i]->leaf = true;
            node->children[i] = insert[i];
        }
    }
}

static bool intersectRectangleCircle(Vector2 rect_pos,Vector2 rect_size,Vector2 circle_pos,float circle_radius){
    float x = mathMax(rect_pos.x - rect_size.x,mathMin(circle_pos.x,rect_pos.x + rect_size.x));
    float y = mathMax(rect_pos.y - rect_size.y,mathMin(circle_pos.y,rect_pos.y + rect_size.y));

    float dx = circle_pos.x - x;
    float dy = circle_pos.y - y;

    float dist2 = dx * dx + dy * dy;

    return dist2 <= circle_radius * circle_radius;
}

static EntityBase* entityTreeQueryRecursive(EntityTreeNode* node,Vector2 node_pos,Vector2 node_size,Vector2 position,EntityBase* list,float query_radius){
    if(node->leaf){
        for(int i = countof(node->entities);i--;){
            if(!node->entities[i])
                break;
            EntityBase* base = node->entities[i];
            if(vector2DistanceSquare(base->position,position) > query_radius)
                continue;
            base->query_next = list;
            list = base;
        }
        return list;
    }
    node_size.x /= 2;
    node_size.y /= 2;
    for(int i = countof(node->children);i--;){
        Vector2 c_pos = node_pos;
        c_pos.x += i & 1 ? node_size.x : -node_size.x;
        c_pos.y += i & 2 ? node_size.y : -node_size.y;
        if(intersectRectangleCircle(c_pos,node_size,position,query_radius))
            list = entityTreeQueryRecursive(node->children[i],c_pos,node_size,position,list,query_radius);
    }
    return list;
}

EntityBase* entityQuery(Vector2 position,float query_radius,EntityType type){
    query_radius *= query_radius;
    return entityTreeQueryRecursive(&quad_tree_bee,root_pos,root_size,position,(EntityBase*){0},query_radius);
}

void entityTick(void){
    Vector2 root_pos_min = {FLT_MAX,FLT_MAX};
    Vector2 root_pos_max = {FLT_MIN,FLT_MIN};
    for(int i = countof(quad_tree_bee.children);i--;)
        quad_tree_bee.children[i] = 0;
    quad_tree_bee.leaf = true;
    Vector2 pos_min = {FLT_MAX,FLT_MAX};
    Vector2 pos_max = {FLT_MIN,FLT_MIN};
    for(EntityBee* entity = g_entity_bees;entity;entity = entity->next){
        pos_min.x = mathMin(entity->base.position.x,pos_min.x);
        pos_min.y = mathMin(entity->base.position.y,pos_min.y);
        pos_max.x = mathMax(entity->base.position.x,pos_max.x);
        pos_max.y = mathMax(entity->base.position.y,pos_max.y);
    }
    root_size = (Vector2){(pos_max.x - pos_min.x) / 2,(pos_max.y - pos_min.y) / 2};
    root_pos = (Vector2){pos_min.x + root_size.x,pos_min.y + root_size.y};
    
    for(EntityBee* entity = g_entity_bees;entity;entity = entity->next)
        nodeInsert(&quad_tree_bee,&entity->base);

    for(EntityBee* entity = g_entity_bees,*previous = 0;entity;){
        physicsTick(&entity->base.position,&entity->velocity,BEE_SIZE);
#if 1
        switch(entity->state){
            case BEE_STATE_DECISION:{
                EntityBase* bee_near = entityQuery(entity->base.position,4.0f,ENTITY_BEE);
                BeeMemory* memories[countof(g_neighbours)] = {0};
                bool is_air[countof(g_neighbours)] = {0};
                for(int i = countof(g_neighbours);i--;){
                    int x = entity->base.position.x + g_neighbours[i].x;
                    int y = entity->base.position.y + g_neighbours[i].y;
                    is_air[i] = tileGet(x,y)->type == TILE_AIR;
                    uint32 hash = mathHash(x & 0xFFFF | (y & 0xFFFF) << 16u);
                    BeeMemory* memory = memoryGet(entity,hash);
                    memories[i] = memory;
                    if(memory && !memory->hash)
                        memory->hash = hash;
                }
                float edit_score[countof(g_neighbours)] = {0};
                BeeState state[countof(g_neighbours)] = {0};
                TileType tile_type[countof(g_neighbours)] = {0};
                for(int i = countof(memories);i--;){
                    if(!memories[i])
                        continue;
                    int x = entity->base.position.x + g_neighbours[i].x;
                    int y = entity->base.position.y + g_neighbours[i].y;
                    TileType current_type = tileGet(x,y)->type;
                    TileStatic* tile_s = g_tile_static + current_type;
                    if(current_type != TILE_AIR && current_type != TILE_SOLID)
                        continue;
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
                    for(TileType j = TILE_ESIZE;j--;){
                        if(j == current_type)
                            continue;
                        tile_weigths[j] -= tile_weigths[current_type];
                        tile_weigths[j] = mathMax(tile_weigths[j],0);
                    }
                    tile_weigths[current_type] = 0;

                    if(!is_air[i]){
                        for(EntityBase* base = bee_near;base;base = base->query_next){
                            EntityBee* bee = (void*)base;
                            if(bee->state != BEE_STATE_BUILD && bee->state != BEE_STATE_DESTROY)
                                continue;
                            if((int)bee->destination.x == x && (int)bee->destination.y == y)
                                goto memory_next;
                        }
                    }
                    float score_normalize[countof(tile_weigths)];
                    memoryCopy(score_normalize,tile_weigths,sizeof tile_weigths);
                    tile_type[i] = tileChooseTile(score_normalize);
                    if(tile_type[i] != TILE_NONE)
                        edit_score[i] = tile_weigths[tile_type[i]];
                    
                    if(is_air[i]){
                        float move_score = 32 / (memories[i]->n_visit + 1.0f + randomReal() * MATH_EPSILON);
                        if(edit_score[i] < move_score){
                            edit_score[i] = move_score;
                            state[i] = BEE_STATE_MOVE;
                        }
                        else{
                            for(EntityBase* base = bee_near;base;base = base->query_next){
                                EntityBee* bee = (void*)base;
                                if(bee->state != BEE_STATE_BUILD && bee->state != BEE_STATE_DESTROY)
                                    continue;
                                if((int)bee->destination.x == x && (int)bee->destination.y == y){
                                    edit_score[i] = move_score;
                                    state[i] = BEE_STATE_MOVE;
                                    goto memory_next;
                                }
                            }
                            state[i] = BEE_STATE_BUILD;
                        }
                    }
                memory_next:;
                }
                float highest_score = edit_score[countof(memories) - 1];
                int highest_index = countof(memories) - 1;
                for(int i = countof(memories) - 1;i--;){
                    if(highest_score >= edit_score[i])
                        continue;
                    highest_score = edit_score[i];
                    highest_index = i;
                }
                if(highest_score < MATH_EPSILON)
                    break;
                int x = entity->base.position.x + g_neighbours[highest_index].x;
                int y = entity->base.position.y + g_neighbours[highest_index].y;
                entity->destination = (Vector2){x + 0.5f,y + 0.5f};
                if(is_air[highest_index]){
                    entity->state = state[highest_index];
                    if(entity->state == BEE_STATE_BUILD){
                        if(intersectSquareSquare(entity->base.position,entity->destination,BEE_SIZE,0.5f)){
                            entity->state = BEE_STATE_MOVE;
                            memories[highest_index]->n_visit += 1;
                        }
                        else{
                            Tile* tile = tileGet(entity->destination.x,entity->destination.y);
                            tileSet(tile,tile_type[highest_index]);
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
                if(tile->type == TILE_AIR){
                    entity->state = BEE_STATE_DECISION;
                    break;
                }
                tile->health += 0.001f;
                if(tile->health < 1)
                    break;
                tile->health = 1;
                entity->state = BEE_STATE_DECISION;
            } break;
            case BEE_STATE_DESTROY:{
                if(tileDamage(entity->destination.x,entity->destination.y,0.001f))
                    entity->state = BEE_STATE_DECISION;
            } break;
            case BEE_STATE_MOVE:{
                if(vector2DistanceSquare(entity->base.position,entity->destination) < 0.25f){
                    entity->state = BEE_STATE_DECISION;
                    break;
                }
                Vector2 direction = vector2Direction(entity->base.position,entity->destination);
                direction.x *= 0.04f;
                direction.y *= 0.04f;
                entity->velocity.x += direction.x * g_time.frame_delta;
                entity->velocity.y += direction.y * g_time.frame_delta;
            } break;
        }
#endif
        previous = entity;
        entity = entity->next;
    }
    for(EntityItem* entity = g_entity_items,*previous = 0;entity;){
        physicsTick(&entity->position,&entity->velocity,ITEM_SIZE);
        if(vector2DistanceSquare(g_player.position,entity->position) > 4.0f)
            goto next_node;
        Vector2 direction = vector2Direction(entity->position,g_player.position);
        float distance = vector2DistanceSquare(g_player.position,entity->position);
        float strength = 0.1f / distance;
        entity->velocity.x += direction.x * strength * g_time.frame_delta;
        entity->velocity.y += direction.y * strength * g_time.frame_delta;
        if(vector2DistanceSquare(entity->position,g_player.position) < 0.125f){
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
        entity->life_time -= g_time.frame_delta;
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
        if(tile->type == TILE_AIR){
            TileAir* air = tile->data;
            for(int i = countof(air->gasses[0].flow);i--;){
                float fraction = mathFract(entity->position.a[i > 1]);
                if(i & 1)
                    fraction = -fraction;
                entity->velocity.a[i > 1] += air->gasses[entity->gas_type].flow[i] * fraction * 30.0f * g_time.frame_delta;
            }
        }
        physicsTick(&entity->position,&entity->velocity,GAS_SIZE);
        previous = entity;
        entity = entity->next;
    }
}
