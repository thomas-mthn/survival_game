#include "powergrid.h"
#include "memory.h"
#include "lighting.h"
#include "main.h"
#include "print.h"

structure(TileNode){
    TileNode* next;
    Tile* tile;
    Vector2i position;
};

PowerGrid* powergrid_list;

static void gridConsumerAdd(PowerGrid* grid,Tile* tile,Vector2i position){
    TileNode* node = allocatorFreeListAllocZero(&grid->allocator,sizeof *node);
    node->tile = tile;
    node->position = position;
    node->next = grid->consumers;
    grid->consumers = node;
}

static void gridProducerAdd(PowerGrid* grid,Tile* tile,Vector2i position){
    TileNode* node = allocatorFreeListAllocZero(&grid->allocator,sizeof *node);
    node->tile = tile;
    node->position = position;
    node->next = grid->producers;
    grid->producers = node;
}

void powerGridTileRemove(Tile* tile){
    TilePowerIO* power = tile->data;
    PowerGrid* grid = power->grid;
    if(!grid)
        return;
    if(powergrid_list == grid){
        powergrid_list = grid->next;
    }
    else{
        for(PowerGrid* grid = powergrid_list;grid->next;grid = grid->next){
            if(grid->next == grid){
                grid->next = grid->next;
                break;
            }
        }
    }
    for(PowerConnection* connection = grid->connection_list;connection;connection = connection->next){
        ((TilePowerIO*)connection->tile_source->data)->grid = 0;
        ((TilePowerIO*)connection->tile_desination->data)->grid = 0;
    }
    for(PowerConnection* connection = grid->connection_list;connection;connection = connection->next){
        if(connection->tile_source == tile || connection->tile_desination == tile)
            continue;
        powerGridWireAdd(connection->source,connection->destination);
    }
    allocatorFreeListFreeAll(&grid->allocator);
    memoryFree(grid);
}

bool powerGridWireAdd(Vector2i position,Vector2i wire_position){
    Tile* tile = tileGet(position.x,position.y);
    TileStatic* tile_s = g_tile_static + tile->type;
    Vector2 f_pos[] = {
        {wire_position.x,wire_position.y},
        {mathFloor(position.x),mathFloor(position.y)},
    };
    if(vector2DistanceSquare(f_pos[0],f_pos[1]) > 12.0f)
        return false;
    Tile* source = tileGet(wire_position.x,wire_position.y);
    PowerGrid* grid_source = tilePowerGridGet(source);
    PowerGrid* grid_tile = tilePowerGridGet(tile);
    int n_grid = !!grid_source + !!grid_tile;
    PowerGrid* grid_append;
    if(n_grid == 0){
        PowerGrid* grid = memoryAllocateZero(sizeof *grid);
        grid->next = powergrid_list;
        powergrid_list = grid;
        grid_append = grid;
    }
    else if(n_grid == 1 || grid_source == grid_tile){
        grid_append = grid_source ? grid_source : grid_tile;
    }
    else{
        PowerGrid* grid = grid_source;
        for(PowerConnection* connection = grid_tile->connection_list;connection;connection = connection->next){
            tilePowerGridSet(connection->tile_desination,grid);
            tilePowerGridSet(connection->tile_source,grid);
            PowerConnection* c_new = allocatorFreeListAllocZero(&grid->allocator,sizeof *c_new);
            *c_new = *connection;
            c_new->next = grid->connection_list;
            grid->connection_list = c_new;
        }
        for(TileNode* node = grid_tile->consumers;node;node = node->next){
            TileNode* node_new = allocatorFreeListAllocZero(&grid->allocator,sizeof *node_new);
            *node_new = *node;
            node_new->next = grid->consumers;
            grid->consumers = node_new;
        }
        for(TileNode* node = grid_tile->producers;node;node = node->next){
            TileNode* node_new = allocatorFreeListAllocZero(&grid->allocator,sizeof *node_new);
            *node_new = *node;
            node_new->next = grid->producers;
            grid->producers = node_new;                    
        }
        if(powergrid_list == grid_tile){
            powergrid_list = powergrid_list->next;
        }
        else if(powergrid_list){
            for(PowerGrid* g = powergrid_list;g->next;g = g->next){
                if(g->next != grid_tile)
                    continue;
                g->next = g->next->next;
                break;
            }
        }
        allocatorFreeListFreeAll(&grid_tile->allocator);
        memoryFree(grid_tile);
        grid_append = grid;
    }
    PowerConnection* connection = allocatorFreeListAllocZero(&grid_append->allocator,sizeof *connection);
    connection->tile_desination = tile;
    connection->tile_source = source;
    connection->source = wire_position;
    connection->destination = position;
    connection->next = grid_append->connection_list;
    grid_append->connection_list = connection;

    if(!grid_tile){
        grid_tile = grid_append;
        if(tile_s->grid_consumer)
            gridConsumerAdd(grid_append,tile,position);
        if(tile_s->grid_producer)
            gridProducerAdd(grid_append,tile,position);
    }
    if(!grid_source){
        grid_source = grid_append;
        TileStatic* source_s = g_tile_static + source->type;
        if(source_s->grid_consumer)
            gridConsumerAdd(grid_append,source,wire_position);
        if(source_s->grid_producer)
            gridProducerAdd(grid_append,source,wire_position);
    }

    ((TilePowerIO*)tile->data)->grid = grid_append;
    ((TilePowerIO*)source->data)->grid = grid_append;
    
    return true;
}

static float gasPressure(Tile* tile){
    float pressure = 0;
    for(int i = GAS_ESIZE;i--;){
        TileAir* air = tile->data;
        pressure += air->gasses[i].amount;
    }
    return pressure;
}

void powerGridTick(void){
    for(PowerGrid* grid = powergrid_list;grid;grid = grid->next){
        float input = 0;
        float output = 0;
        for(TileNode* node = grid->producers;node;node = node->next){
            TilePowerIO* combustion = node->tile->data;
            float power = mathMin(g_tile_static[node->tile->type].power_output,combustion->fuel);
            if(power <= 0)
                continue;
            output += power;
        }
        for(TileNode* node = grid->consumers;node;node = node->next){
            float need;
            switch(node->tile->type){
                case TILE_GENERATOR_GAS:{
                    need = 0;
                    for(int i = countof(g_neighbours);i--;){
                        Tile* neighbour = tileGet(node->position.x + g_neighbours[i].x,node->position.y + g_neighbours[i].y);
                        float pressure = gasPressure(neighbour);
                        pressure *= 0.25f;
                        need += mathMax(0.25f - pressure,0);
                    }
                } break;
                default:{
                    need = 1;
                } break;
            }
            input += g_tile_static[node->tile->type].power_input * need;
        }
        float input_fraction = output ? mathMin(output / input,1) : 0;
        float output_fraction = input ? mathMin(input / output,1) : 0;
        for(TileNode* node = grid->producers;node;node = node->next){
            TilePowerIO* combustion = node->tile->data;
            combustion->fuel -= g_tile_static[node->tile->type].power_output * output_fraction;
            combustion->fuel = mathMax(combustion->fuel,0);
        }
        for(TileNode* node = grid->consumers;node;node = node->next){
            switch(node->tile->type){
                case TILE_GENERATOR_GAS:{
                    for(int i = countof(g_neighbours);i--;){
                        Tile* neighbour = tileGet(node->position.x + g_neighbours[i].x,node->position.y + g_neighbours[i].y);
                        if(neighbour->type != TILE_AIR)
                            continue;
                        TileAir* air = neighbour->data;
                        if(air->gasses[GAS_BREATH].amount > 1)
                            continue;
                        air->gasses[GAS_BREATH].amount = mathMix(air->gasses[GAS_BREATH].amount,1,0.0005f * input_fraction);
                    }
                    node->tile->temperature += 0.01f * input_fraction;
                } break;
                case TILE_LIGHT:{
                    Color lum = {10.0f * input_fraction,7.0f * input_fraction,2.0f * input_fraction};
                    if(input_fraction < MATH_EPSILON)
                        break;
                    lightingListAdd((Vector2){node->position.x + 0.5f,node->position.y + 0.5f},lum);
                } break;
            }
        }
        grid->satisfaction = input_fraction;
    }
}
