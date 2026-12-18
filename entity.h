#ifndef ENTITY_H
#define ENTITY_H

#include "vector2.h"
#include "main.h"

void entityTick(void);

#define BEE_SIZE 0.1f
#define GAS_SIZE 0.1f
#define ITEM_SIZE 0.1f

structure(EntityPlayer){
    Vector2 position;
    Vector2 velocity;
    float health;
    float gas;
    float food;
};

typedef enum{
    ENTITY_BEE = 1,
    ENTITY_GAS,
} EntityType;

structure(EntityBase){
    EntityBase* query_next;
    Vector2 position;
};

structure(EntityItem){
    EntityItem* next;
    Item item;
    Vector2 position;
    Vector2 velocity;
};

structure(EntityGas){
    EntityGas* next;
    Vector2 position;
    Vector2 velocity;
    GasType gas_type;
    float life_time;
};

structure(BeeMemory){
    uint32 hash;
    int n_visit;
};

typedef enum{
    BEE_STATE_DECISION,
    BEE_STATE_MOVE,
    BEE_STATE_DESTROY,
    BEE_STATE_BUILD,
} BeeState;

structure(EntityBee){
    EntityBase base;
    EntityBee* next;
    Vector2 velocity;
    BeeState state;
    Vector2 destination;
    float progress;
    BeeMemory memory[0x100];
};

extern EntityPlayer g_player;
extern EntityBee* g_entity_bees;
extern EntityItem* g_entity_items;
extern EntityGas* g_entity_gas;

EntityBase* entityQuery(Vector2 position,float query_radius,EntityType type);

#endif
