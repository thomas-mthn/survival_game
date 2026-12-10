#ifndef ENTITY_H
#define ENTITY_H

#include "vector2.h"
#include "main.h"

void entityTick(void);

structure(EntityPlayer){
    Vector2 position;
    Vector2 velocity;
    float health;
    float gas;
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
    int life_time;
};

structure(BeeMemory){
    uint32 hash;
    int n_visit;
};

structure(EntityBee){
    EntityBee* next;
    Vector2 position;
    Vector2 velocity;
    enum{
        BEE_STATE_DECISION,
        BEE_STATE_MOVE,
    } state;
    Vector2 destination;
    BeeMemory memory[0x100];
};

extern EntityPlayer g_player;
extern EntityBee* g_entity_bees;
extern EntityItem* g_entity_items;
extern EntityGas* g_entity_gas;

#endif
