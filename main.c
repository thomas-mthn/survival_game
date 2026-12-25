#include <X11/Xlib.h>

#include "main.h"
#include "storage.h"
#include "memory.h"
#include "print.h"
#include "opengl.h"
#include "vulkan.h"
#include "math.h"
#include "vector2.h"
#include "syscall.h"
#include "render.h"
#include "tile.h"
#include "entity.h"
#include "lighting.h"
#include "powergrid.h"

Surface g_surface = {
    
};

MemoryArena g_arena_frame = {.min_capacity = 0x100000};
MemoryArena g_arena_world;
AllocatorFreeList g_allocator_world;

typedef enum{
    KEY_ESCAPE = 9,
    KEY_1,KEY_2,KEY_3,KEY_4,KEY_5,KEY_6,KEY_7,KEY_8,KEY_9,KEY_0,
    KEY_OEM_4,KEY_OEM_2,KEY_BACK,KEY_TAB,
    KEY_Q,KEY_W,KEY_E,KEY_R,KEY_T,KEY_Y,KEY_U,KEY_I,KEY_O,KEY_P,
    KEY_OEM_6,KEY_OEM_1,KEY_RETURN,KEY_LCONTROL,
    KEY_A,KEY_S,KEY_D,KEY_F,KEY_G,KEY_H,KEY_J,KEY_K,KEY_L,
    KEY_OEM_PLUS,KEY_OEM_3,KEY_OEM_7,KEY_LSHIFT,KEY_OEM_5,
    KEY_Z,KEY_X,KEY_C,KEY_V,KEY_B,KEY_N,KEY_M,
    KEY_OEM_COMMA,KEY_OEM_PERIOD,KEY_OEM_MINUS,KEY_RSHIFT,KEY_MULTIPLY,
    KEY_LMENU,KEY_SPACE,KEY_CAPITAL,
    KEY_F1,KEY_F2,KEY_F3,KEY_F4,KEY_F5,KEY_F6,KEY_F7,KEY_F8,KEY_F9,KEY_F10,
    KEY_NUMLOCK,KEY_SCROLL,KEY_HOME,KEY_UP_OLD,KEY_PRIOR,KEY_SUBTRACT,
    KEY_LEFT_OLD,KEY_CLEAR,KEY_RIGHT_OLD,KEY_ADD,KEY_END,KEY_DOWN_OLD,KEY_NEXT,
    KEY_INSERT,KEY_DELETE = 119,
    KEY_OEM_10 = (0x56 + 8),KEY_F11,KEY_F12,
} Key;

#define KEY_UP    111
#define KEY_LEFT  113
#define KEY_RIGHT 114
#define KEY_DOWN  116

#define KEY_LBUTTON 191
#define KEY_RBUTTON 192
#define KEY_MBUTTON 193

static char g_key[32];

static bool keyDown(Key key){
    return g_key[key / 8] & 1 << key % 8;
}

static bool intersectRectanglePoint(Vector2 rect_pos,Vector2 rect_size,Vector2 point){
    bool x = mathAbs(rect_pos.x - point.x) <= rect_size.x;
    bool y = mathAbs(rect_pos.y - point.y) <= rect_size.y;
	return x && y;
}

bool intersectSquareSquare(Vector2 square1_pos,Vector2 square2_pos,float square1_size,float square2_size){
    bool x = mathAbs(square1_pos.x - square2_pos.x) <= square1_size + square2_size;
    bool y = mathAbs(square1_pos.y - square2_pos.y) <= square1_size + square2_size;
    return x && y;
}

Settings g_settings = {
    .lighting = true,
    .vsync = true,
    .vulkan = true,
};

structure(GasStatic){
    Color color;
};

static GasStatic gas_static[] = {
    [GAS_BREATH] = {.color = {0.05f,0.5f,1.0f}},
    [GAS_PLANT] = {.color = {0.2f,1.0f,0.2f}},
    [GAS_BEE_GAS] = {.color = {0.8f,0.8f,0.2f}},
};

float g_camera_zoom = 10;

static Item item_hold;
static Item inventory[10] = {
#if 0
    {.count = 0xFF,.type = TILE_PLANT},
    {.count = 0xFF,.type = TILE_COMBUSTION},
    {.count = 0xFF,.type = ITEM_POWER_WIRE},
    {.count = 0xFF,.type = TILE_COAL},
    {.count = 0xFF,.type = TILE_DOOR},
    {.count = 0xFF,.type = TILE_LIGHT,},
    {.count = 1,.type = ITEM_TORCH,.activated = true,.durability = 1},
    {.count = 0xFF,.type = TILE_METAL},
#else
    {.count = 1,.type = ITEM_TORCH,.activated = true,.durability = 1},
#endif
};

#define INVENTORY_POSITION_X 0.15f
#define INVENTORY_POSITION_Y 0.15f

#define INVENTORY_OFFSET 0.15f

#define INVENTORY_HOLD_POS {0.64f,0.313f}

static Vector2 cursor_position;

typedef enum{
    OVERLAY_NORMAL,
    OVERLAY_GAS,
    OVERLAY_PLANT_GAS,
    OVERLAY_TEMPERATURE,
} Overlay;

static Overlay overlay; 

static TileType tile_place = TILE_COAL;

GameTime g_time;

structure(Ray){
	Vector2 pos;
	Vector2 dir;
	Vector2 delta;
	Vector2 side;

	Vector2i step;
	Vector2i square_pos;

	int square_side;
};

static Ray rayInit(Vector2 position,Vector2 direction){
	Ray ray = {
        .pos = (Vector2){position.x,position.y},
        .dir = (Vector2){direction.x,direction.y},
    };
    
    ray.delta = (Vector2){	
        mathReciprocal(mathAbs(direction.x)),
        mathReciprocal(mathAbs(direction.y)),
    };
	ray.step.x = direction.x < 0 ? -1 : 1;
	ray.step.y = direction.y < 0 ? -1 : 1;

	Vector2 fract_pos = {mathFract(ray.pos.x),mathFract(ray.pos.y)};

	ray.side.x = (direction.x < 0 ? fract_pos.x : 1 - fract_pos.x) * ray.delta.x;
	ray.side.y = (direction.y < 0 ? fract_pos.y : 1 - fract_pos.y) * ray.delta.y;

	ray.square_pos.x = mathFloor(ray.pos.x);
	ray.square_pos.y = mathFloor(ray.pos.y);

    ray.square_side = 0;
    
	return ray;
}

static void rayIterate(Ray* ray){
	if(ray->side.x < ray->side.y){
        ray->square_pos.x += ray->step.x;
        ray->side.x += ray->delta.x;
        ray->square_side = 0;
        return;
	}
	ray->square_pos.y += ray->step.y;
	ray->side.y += ray->delta.y;
	ray->square_side = 1;
}

static float tileSizeTransformFloat(float size){
    return size / g_camera_zoom * 0.5f;
}

static Vector2 tileSizeTransformVector2(Vector2 size){
    return (Vector2){size.x / g_camera_zoom * 0.5f,size.y / g_camera_zoom * 0.5f};
}

#define tileSizeTransform(X) generic((X),Vector2: tileSizeTransformVector2, default: tileSizeTransformFloat)(X)

Vector2 tilePositionTransform(Vector2 position){
    return (Vector2){
        (position.x - g_player.position.x) / g_camera_zoom,
        (position.y - g_player.position.y) / g_camera_zoom
    };
}

static Vector2 renderPositionTransform(Vector2 position){
    position = renderAspectratioReTransform(position);
    return (Vector2){
        position.x * g_camera_zoom + g_player.position.x,
        position.y * g_camera_zoom + g_player.position.y
    };
}

float randomReal(void){
    return (float)(mathRandom() & 0xFFFF) / 0x10000;
}

void physicsTick(Vector2* position,Vector2* velocity,float size){
    bool friction[2] = {0};
    bool water[2] = {0};
    
    int x_min = mathFloor(position->x - size);
    int x_max = mathFloor(position->x + size);
    int y_min = mathFloor(position->y - size);
    int y_max = mathFloor(position->y + size);
    
    for(int x = x_min;x <= x_max;x++){
        for(int y = y_min;y <= y_max;y++){
            Tile* tile = tileGet(x,y);
            switch(tile->type){
                case TILE_DOOR:{
                    TileGas* door = tile->data;
                    if(door->open)
                        continue;
                } break;
                case TILE_AIR:{

                } continue;
                case TILE_WATER:{

                } continue;
            }
            //stuck
            float f_x = mathFract(position->x);
            float f_y = mathFract(position->y);
            float x_v = f_x < 0.5f ? f_x : 1.0f - f_x;
            float y_v = f_y < 0.5f ? f_y : 1.0f - f_y;
            if(x_v < y_v)
                position->x += (f_x > 0.5f ? 0.1f : -0.1f) * g_time.frame_delta;
            else
                position->y += (f_y > 0.5f ? 0.1f : -0.1f) * g_time.frame_delta;
            return;
        }
    }
    
    position->x += velocity->x * g_time.frame_delta;
    x_min = mathFloor(position->x - size);
    x_max = mathFloor(position->x + size);
    y_min = mathFloor(position->y - size);
    y_max = mathFloor(position->y + size);
        
    for(int x = x_min;x <= x_max;x++){
        for(int y = y_min;y <= y_max;y++){
            Tile* tile = tileGet(x,y);
            switch(tile->type){
                case TILE_DOOR:{
                    TileGas* door = tile->data;
                    if(door->open)
                        continue;
                } break;
                case TILE_AIR:{

                } continue;
                case TILE_WATER:{

                } continue;
            }
            position->x -= velocity->x * g_time.frame_delta;
            velocity->x = 0;
            friction[0] = true;
            goto collision_0;
        }
    }
 collision_0:
    position->y += velocity->y * g_time.frame_delta;
    x_min = mathFloor(position->x - size);
    x_max = mathFloor(position->x + size);
    y_min = mathFloor(position->y - size);
    y_max = mathFloor(position->y + size);
        
    for(int x = x_min;x <= x_max;x++){
        for(int y = y_min;y <= y_max;y++){
            Tile* tile = tileGet(x,y);
            switch(tile->type){
                case TILE_DOOR:{
                    TileGas* door = tile->data;
                    if(door->open)
                        continue;
                } break;
                case TILE_AIR:{

                } continue;
                case TILE_WATER:{

                } continue;
            }
            position->y -= velocity->y * g_time.frame_delta;
            velocity->y = 0;
            friction[1] = true;
            goto collision_1;
        }
    }
 collision_1:; 
    float friction_x = friction[1] ? 2.0f : water[1] ? 5.0f : 0.95f;
    float friction_y = friction[0] ? 2.0f : water[0] ? 5.0f : 0.95f;
    velocity->x *= 1 / (1 + g_time.frame_delta * friction_x);
    velocity->y *= 1 / (1 + g_time.frame_delta * friction_y);
}

static void renderItem(Item* item,Vector2 position,bool gui,RenderTransformation transformation){
    if(item->type < TILE_ESIZE){
        renderSquare(position,0.025f,g_tile_static[item->type].color,transformation);
    }
    else{
        if(item->durability > MATH_EPSILON && item->durability < 1 - MATH_EPSILON){
            renderValueBar((Vector2){position.x,position.y - 0.035f},(Vector2){0.04f,0.01f},(Color){0.8f,0.2f,0.2f},item->durability,transformation);
        }
        switch(item->item_type){
            case ITEM_BUCKET:{
                renderChar((Vector2){position.x + 0.01f,position.y},'U',0.05f,(Color){0.7f,0.7f,0.7f},0.05f,transformation);
                if(item->activated)
                    renderSquare((Vector2){position.x - 0.003f,position.y},0.01f,(Color){0.1f,0.3f,0.8f},transformation);
            } break;
            case ITEM_BERRY:{
                renderChar((Vector2){position.x + 0.01f,position.y},'O',0.05f,(Color){0.6f,0.2f,0.8f},0.05f,transformation);
            } break;
            case ITEM_POWER_WIRE:{
                renderChar((Vector2){position.x + 0.01f,position.y},'/',0.05f,(Color){0.7f,0.4f,0.2f},0.05f,transformation);
            } break;
            case ITEM_TORCH:{
                renderChar((Vector2){position.x + 0.01f,position.y},'/',0.05f,(Color){0.5f,0.4f,0.1f},0.05f,transformation);
                renderChar((Vector2){position.x + 0.019f,position.y + 0.02f},'#',0.03f,(Color){0.9f,0.9f,0.1f},0.05f,transformation);
                renderChar((Vector2){position.x + 0.021f,position.y + 0.024f},'#',0.03f,(Color){0.9f,0.4f,0.1f},0.05f,transformation);
            } break;
        }
    }
}

static void renderInventorySlot(Item* slot,Vector2 position,bool hover,RenderTransformation transformation){
    Color frame_color = slot->activated ? (Color){0.2f,0.8f,0.2f} : (Color){0.2f,0.2f,0.2f};
    if(hover && intersectRectanglePoint(renderTransform(position,transformation),renderAspectratioTransform((Vector2){0.06f,0.06f}),cursor_position)){
        frame_color.r += 0.2f;
        frame_color.g += 0.2f;
        frame_color.b += 0.2f;
    }
    renderFrame(position,(Vector2){0.06f,0.06f},frame_color,0.005f,transformation);
    renderSquare(position,0.05f,(Color){0},transformation);
    
    if(!slot->count)
        return;

    renderItem(slot,position,true,transformation);

    if(slot->count == 1)
        return;
    
    String number = stringNumberToString(&g_arena_frame,slot->count);
    renderString((Vector2){position.x - 0.042f,position.y + 0.055f},number,0.03f,(Color){1.0f,1.0f,1.0f},0.06f,transformation);
}

typedef enum{
    MENU_NONE,
    MENU_CRAFT,
    MENU_PAUSE,
    MENU_CONSOLE,
} MenuType;

static MenuType menu_state;

structure(CraftingRecipy){
    Item cost[2];
    Item result;
};

#define N_PAGE_RECIPY 4

static int crafting_menu_page;

static CraftingRecipy crafting_recipies[] = {
    {.cost = {{.type = TILE_METAL,.count = 4}},.result = {.type = TILE_COMBUSTION,.count = 1}},
    {.cost = {{.type = TILE_METAL,.count = 4}},.result = {.type = TILE_GENERATOR_GAS,.count = 1}},
    {.cost = {{.type = TILE_METAL,.count = 1}},.result = {.type = ITEM_POWER_WIRE,.count = 1}},
    {.cost = {{.type = TILE_METAL,.count = 2}},.result = {.type = ITEM_BUCKET,.count = 1}},
    {.cost = {{.type = TILE_METAL,.count = 2}},.result = {.type = TILE_CHEST,.count = 1}},
    {.cost = {{.type = TILE_DIRT,.count = 2}},.result = {.type = TILE_FARM,.count = 1}},
    {.cost = {{.type = TILE_COAL,.count = 2}},.result = {.type = ITEM_TORCH,.count = 1}},
    {.cost = {{.type = TILE_METAL,.count = 2}},.result = {.type = TILE_WALL,.count = 1}},
    {.cost = {{.type = TILE_METAL,.count = 4}},.result = {.type = TILE_DOOR,.count = 1}},
};

static struct{
    bool exist;
    Item item;
    Item* from;
} item_held;

void itemAdd(Item* to,Item item){
    if(to->type == item.type)
        to->count += item.count;
    else
        *to = item;
}

Item* inventorySlotGet(Item item){
    if((item.type < TILE_ESIZE || !g_item_static[item.item_type].single)){
        for(int i = 0;i < countof(inventory);i++){
            Item* slot = inventory + i;
            if(slot->type == item.type)
                return slot;
        }
    }
    for(int i = 0;i < countof(inventory);i++){
        Item* slot = inventory + i;
        if(!slot->count)
            return slot;
           
    }
    return 0;
}

static void inventoryMove(Item* slot){
    if(item_held.item.type == slot->type){
        slot->count += item_held.item.count;
        return;
    }
    *item_held.from = *slot;
    *slot = item_held.item;
}

static struct{
    bool exist;
    Vector2i position;
} wire_block1;

static Tile* tile_clicked;

static bool craftingCraftable(CraftingRecipy recipy){
    for(int i = countof(inventory);i--;){
        Item* slot = inventory + i;
        if(!slot->count)
            continue;
        if(slot->type == recipy.cost[0].type){
            int n_pay = mathMin(recipy.cost[0].count,slot->count);
            recipy.cost[0].count -= n_pay;
        }
    }
    Item* slot = &item_hold;
    if(slot->count){
        if(slot->type == recipy.cost[0].type){
            int n_pay = mathMin(recipy.cost[0].count,slot->count);
            recipy.cost[0].count -= n_pay;
        }
    }
    return !recipy.cost[0].count  && !recipy.cost[1].count;
}

#define CRAFT_BOX_SIZE 0.25f

static void mouseLeftClick(void){
    switch(menu_state){
        case MENU_CRAFT:{
            CraftingRecipy recipy;
            int recipy_index;
            for(int i = N_PAGE_RECIPY;i--;){
                recipy_index = i + crafting_menu_page * N_PAGE_RECIPY;
                float offset = i * CRAFT_BOX_SIZE - (N_PAGE_RECIPY - 1) * CRAFT_BOX_SIZE / 2;
                offset = -offset;
                if(intersectRectanglePoint(renderAspectratioTransform((Vector2){0,offset}),renderAspectratioTransform((Vector2){0.32f,0.09f}),cursor_position)){
                    recipy = crafting_recipies[recipy_index];
                    goto purchase;
                }
            }
            break;
        purchase:
            recipy = crafting_recipies[recipy_index];
            Item* free_slot = inventorySlotGet(recipy.result);
            if(!free_slot || !craftingCraftable(recipy))
                break;
            
            for(int i = countof(inventory);i--;){
                Item* slot = inventory + i;
                if(!slot->count)
                    continue;
                if(slot->type == recipy.cost[0].type){
                    int n_pay = mathMin(recipy.cost[0].count,slot->count);
                    recipy.cost[0].count -= n_pay;
                    slot->count -= n_pay;
                }
            }
            Item* slot = &item_hold;
            if(slot->count){
                if(slot->type == recipy.cost[0].type){
                    int n_pay = mathMin(recipy.cost[0].count,slot->count);
                    recipy.cost[0].count -= n_pay;
                    slot->count -= n_pay;
                }
            }
            itemAdd(free_slot,recipy.result);
        } break;
        case MENU_NONE:{
            for(int i = countof(inventory);i--;){
                Item* slot = inventory + i;
                float offset = i * INVENTORY_OFFSET;
                if(!intersectRectanglePoint(renderTransform((Vector2){INVENTORY_POSITION_X + offset,INVENTORY_POSITION_Y},RENDER_LEFT_UNDER),renderAspectratioTransform((Vector2){0.06f,0.06f}),cursor_position) || !inventory[i].count)
                    continue;
                item_held.exist = true;
                item_held.item = inventory[i];
                item_held.from = inventory + i;
                inventory[i].count = 0;
                break;
            }
            if(intersectRectanglePoint(renderTransform((Vector2)INVENTORY_HOLD_POS,RENDER_LEFT_UNDER),renderAspectratioTransform((Vector2){0.06f,0.06f}),cursor_position) && item_hold.count){
                item_held.exist = true;
                item_held.item = item_hold;
                item_held.from = &item_hold;
                item_hold.count = 0;
                break;
            }
            if(tile_clicked){
                switch(tile_clicked->type){
                    case TILE_CHEST:{
                        TileChest* chest = tile_clicked->data;
                        for(int i = 0x10;i--;){
                            int x = i / 4;
                            int y = i % 4;
                            if(!intersectRectanglePoint(renderAspectratioTransform((Vector2){x * 0.15f - 0.15f * 1.5f,y * 0.15f - 0.15f * 1.5f}),renderAspectratioTransform((Vector2){0.06f,0.06f}),cursor_position))
                                continue;
                            item_held.exist = true;
                            item_held.item = chest->item[i];
                            item_held.from = chest->item + i;
                            chest->item[i].count = 0;
                            break;
                        }
                    } break;
                }
                break;
            }
            Vector2 position = renderPositionTransform(cursor_position);
            Tile* tile = tileGet(position.x,position.y);
            TileStatic* tile_s = g_tile_static + tile->type;
            switch(tile->type){
                case TILE_DOOR:{
                    TileGas* door = tile->data;
                    door->open ^= true;
                } break;
                case TILE_CHEST:{
                    tile_clicked = tile;
                } break;
            }
            if(!item_hold.count)
                break;

            switch(item_hold.type){
                case ITEM_BERRY:{
                    float satisfaction = 0.2f;
                    if(g_player.food + satisfaction > 1)
                        break;
                    g_player.food += satisfaction;
                    item_hold.count -= 1;
                } break;
                case ITEM_TORCH:{
                    item_hold.activated ^= true;
                } break;
                case ITEM_POWER_WIRE:{
                    if(!tile_s->grid_io){
                        if(wire_block1.exist)
                            wire_block1.exist = false;
                        break;
                    }
                    if(!wire_block1.exist){
                        wire_block1.position.x = position.x;
                        wire_block1.position.y = position.y;
                    }
                    else{
                        if(!powerGridWireAdd((Vector2i){mathFloor(position.x),mathFloor(position.y)},wire_block1.position))
                            break;
                    }
                    wire_block1.exist ^= true;
                } break;
                case ITEM_BUCKET:{
                    if(item_hold.activated){
                        switch(tile->type){
                            case TILE_AIR: case TILE_WATER:{
                                tileSet(tile,TILE_WATER);
                                TileGas* water = tile->data;
                                water->amount += 0.1f;
                                item_hold.activated = false;
                            } break;
                            case TILE_FARM:{
                                if(tile->farm_water + 0x10 > FARM_DIRT_MAX)
                                    break;
                                tile->farm_water += 0x10;
                                item_hold.activated = false;
                            } break;
                        }
                        if(tile->type != TILE_AIR && tile->type != TILE_WATER)
                            break;
                    }
                    else{
                        if(tile->type != TILE_WATER)
                            break;
                        TileGas* water = tile->data;
                        if(water->amount <= 0.1f)
                            break;
                        item_hold.activated = true;
                        water->amount -= 0.1f;
                    }
                } break;
                default:{
                    switch(tile->type){
                        case TILE_FARM:{
                            switch(item_hold.tile_type){
                                case TILE_PLANT:{
                                    tile->plant = true;
                                    item_hold.count -= 1;
                                } break;
                                case TILE_DIRT:{
                                    if(tile->farm_dirt + 0x10 > FARM_DIRT_MAX)
                                        break;
                                    tile->farm_dirt += 0x10;
                                    item_hold.count -= 1;
                                } break;
                                default:{
                                    if(tile->plant && tile->plant_growth == FARM_GROWN){\
                                        Item append = {.item_type = ITEM_BERRY,.count = 1};
                                        Item* free_slot = inventorySlotGet(append);
                                        if(!free_slot)
                                            break;
                                        tile->plant_growth = 0;
                                        itemAdd(free_slot,append);
                                    }
                                } break;
                            }
                        } break;
                        case TILE_GENERATOR_GAS:{
                            if(item_hold.type != TILE_PLANT)
                                break;
                            if(tile->plant_matter > 0.5f)
                                break;
                            tile->plant_matter += 0.5f;
                            item_hold.count -= 1;
                        } break;
                        case TILE_COMBUSTION:{
                            TileGas* combustion = tile->data;
                            switch(item_hold.type){
                                case TILE_COAL:{
                                    if(combustion->fuel > 0.5f)
                                        break;
                                    combustion->fuel += 0.5f;
                                    item_hold.count -= 1;
                                } break;
                            }
                        } break;
                        case TILE_AIR:{
                            if(item_hold.type >= TILE_ESIZE || !g_tile_static[item_hold.tile_type].placeable)
                                break;
                            tileSet(tile,item_hold.type);
                            item_hold.count -= 1;
                        } break;
                    }
                } break;
            }
        } break;
    }
}    

static void inputMouseSet(Key button,bool value){
    g_key[button / 8] = g_key[button / 8] & ~(1 << button % 8) | value << button % 8;
}

static bool tileTranslucent(Tile* tile){
    TileStatic* tile_s = g_tile_static + tile->type;
    if(tile_s->floor || tile_s->low)
        return true;
    if(tile->type == TILE_DOOR)
        return ((TileGas*)tile->data)->open;
    return false;
}

bool tileLineOfSightCorner(Vector2 position_1,Vector2 position_2){
    Vector2 dir = vector2Direction(position_1,position_2);
    Vector2 begin_pos = {position_1.x,position_1.y};

    begin_pos.x += dir.x * MATH_EPSILON;
    begin_pos.y += dir.y * MATH_EPSILON;

    Ray ray = rayInit(begin_pos,dir);
    
    int n_it = mathAbs(mathFloor(position_2.x) - ray.square_pos.x) + mathAbs(mathFloor(position_2.y) - ray.square_pos.y);
    for(int j = n_it;j--;){
        Tile* tile = tileGet(ray.square_pos.x,ray.square_pos.y);
        if(!tileTranslucent(tile))
            return false;
        rayIterate(&ray);
    }
    return true;
}

bool lineOfSight(Vector2 position_1,Vector2 position_2){
    Vector2 dir = vector2Direction(position_1,position_2);
    Vector2 begin_pos = {position_1.x,position_1.y};
    Ray ray = rayInit(begin_pos,dir);
    
    int n_it = mathAbs(mathFloor(position_2.x) - ray.square_pos.x) + mathAbs(mathFloor(position_2.y) - ray.square_pos.y);
    for(int j = n_it;j--;){
        if(ray.square_pos.x == mathFloor(position_1.x) && ray.square_pos.y == mathFloor(position_1.y)){
            rayIterate(&ray);
            continue;
        }
        Tile* tile = tileGet(ray.square_pos.x,ray.square_pos.y);
        if(!tileTranslucent(tile))
            return false;
        rayIterate(&ray);
    }
    return true;
}

structure(ConsoleContent){
    ConsoleContent* next;
    String content;
};

static struct{
    char buffer[0x100];
    char* index;
    uint32 timestamp_input;
    ConsoleContent* content;
    MemoryArena arena;
} console = {.index = console.buffer};

typedef enum{
    KEY_TRANSLATE_BACK = 1,
    KEY_TRANSLATE_UP,
    KEY_TRANSLATE_DOWN,
    KEY_TRANSLATE_LEFT,
    KEY_TRANSLATE_RIGHT,
} KeyTranslate;

static KeyTranslate keyTranslate(Key key){
    KeyTranslate key_char_table[] = {
        [KEY_A] = 'A',[KEY_B] = 'B',[KEY_C] = 'C',[KEY_D] = 'D',[KEY_E] = 'E',[KEY_F] = 'F',
        [KEY_G] = 'G',[KEY_H] = 'H',[KEY_I] = 'I',[KEY_J] = 'J',[KEY_K] = 'K',[KEY_L] = 'L',
        [KEY_M] = 'M',[KEY_N] = 'N',[KEY_O] = 'O',[KEY_P] = 'P',[KEY_Q] = 'Q',[KEY_R] = 'R',
        [KEY_S] = 'S',[KEY_T] = 'T',[KEY_U] = 'U',[KEY_V] = 'V',[KEY_W] = 'W',[KEY_X] = 'X',
        [KEY_Y] = 'Y',[KEY_Z] = 'Z',
        [KEY_1] = '1',[KEY_2] = '2',[KEY_3] = '3',[KEY_4] = '4',[KEY_5] = '5',
        [KEY_6] = '6',[KEY_7] = '7',[KEY_8] = '8',[KEY_9] = '9',[KEY_0] = '0',
        [KEY_SPACE] = ' ',[KEY_RETURN] = '\n',
        [KEY_OEM_7] = '`',[KEY_OEM_4] = '-',[KEY_OEM_2] = '=',[KEY_OEM_6] = '[',[KEY_OEM_1] = ']',
        [KEY_OEM_PLUS] = ';',[KEY_OEM_5] = '\\',[KEY_OEM_3] = '\'',[KEY_OEM_COMMA] = ',',
        [KEY_OEM_PERIOD] = '.',[KEY_OEM_MINUS] = '/',[KEY_RETURN] = '\n',[KEY_BACK] = KEY_TRANSLATE_BACK,
        [KEY_TAB] = '\t',[KEY_UP] = KEY_TRANSLATE_UP,[KEY_DOWN] = KEY_TRANSLATE_DOWN,
        [KEY_LEFT] = KEY_TRANSLATE_LEFT,[KEY_RIGHT] = KEY_TRANSLATE_RIGHT,
    };
    KeyTranslate key_char_shift_table[] = {
        [KEY_1] = '!',[KEY_2] = '@',[KEY_3] = '#',[KEY_4] = '$',[KEY_5] = '%',
        [KEY_6] = '^',[KEY_7] = '&',[KEY_8] = '*',[KEY_9] = '(',[KEY_0] = ')',
        [KEY_OEM_7] = '~',[KEY_OEM_4] = '_',[KEY_OEM_2] = '+',[KEY_OEM_6] = '{',[KEY_OEM_1] = '}',
        [KEY_OEM_PLUS] = ':',[KEY_OEM_5] = '|',[KEY_OEM_3] = '"',[KEY_OEM_COMMA] = '<',
        [KEY_OEM_PERIOD] = '>',[KEY_OEM_MINUS] = '?'
    };
    if(key >= countof(key_char_table) || !key_char_table[key])
        return 0;
                
    bool shift = keyDown(KEY_LSHIFT) && key < countof(key_char_shift_table); 
    return shift ? key_char_shift_table[key] : key_char_table[key];
}

#define COMMAND_LIST \
    X(LIGHTING) X(VSYNC) X(RDBACKEND) X(SPAWN) \
        X(SAVE) X(GIVE)

typedef enum{
#define X(name) COMMAND_##name,
    COMMAND_LIST
#undef X
} CommandType;

static String commands[] = {
#define X(name) STRING_LITERAL(#name),
    COMMAND_LIST
#undef X
};

static unsigned getTick(void){
    TimeSpec ts;
    systemTimeGet(&ts);

    uint64 ns = (uint64)ts.seconds * 1000000000ULL + ts.nano_seconds;

    return ns / 1000;
}

unsigned g_random_seed = 2463534242u;

unsigned randomSeed(void){
    g_random_seed = mathHash(g_random_seed);
    return g_random_seed;
}

static void gameReset(void){
    chunkDeleteAll();
    memoryArenaFree(&g_arena_world);
    allocatorFreeListFreeAll(&g_allocator_world);
    g_player = (EntityPlayer){
        .food = 1,
        .gas = 0.25f,
        .health = 1,
        .position = (Vector2){-(int)(CHUNK_WIDTH / 2),-(int)(CHUNK_WIDTH / 2)},
    };
}

int main(void){
    g_random_seed = getTick();
    printDebug((String)STRING_LITERAL("debug mode\n"));
    g_surface.pixel_size = (Vector2i){0x400,0x400};
    g_surface.aspect_ratio = renderAspectratioReTransform((Vector2){1,1});
    g_surface.display = XOpenDisplay(0);

    if(!g_surface.display)
        return 0;

    if(g_settings.vulkan)
        vulkanInit();
    else
        openglInit();

    FileContent file = storageFileRead(&g_arena_frame,"world/save.wld");
    if(file.content)
        chunkDeserialize(file.content,file.size);
    
    XEvent event;
 
    unsigned prev_time = getTick();
    unsigned periodic_timestamp = getTick();
    for(;;){
        while(XPending(g_surface.display)){
			XNextEvent(g_surface.display,&event);
            enum{
                MOUSE_LEFT = 1,
                MOUSE_MIDDLE,
                MOUSE_RIGHT,
                MOUSE_SCROLL_UP,
                MOUSE_SCROLL_DOWN,
                MOUSE_SCROLL_LEFT,
                MOUSE_SCROLL_RIGHT,
                MOUSE_BACK,   
                MOUSE_FORWARD,
            };
			switch(event.type){
                case ConfigureNotify:{
                    g_surface.pixel_size = (Vector2i){event.xconfigure.width,event.xconfigure.height};
                    g_surface.aspect_ratio = renderAspectratioReTransform((Vector2){1,1});
                    renderViewportSet();
                } break;
                case ButtonPress:{
                    switch(event.xbutton.button){
                        case MOUSE_LEFT:{
                            mouseLeftClick();
                        } break;
                        case MOUSE_SCROLL_DOWN:{
                            g_camera_zoom *= 1.1f;
                            g_camera_zoom = mathMin(g_camera_zoom,100);
                        } break;
                        case MOUSE_SCROLL_UP:{
                            g_camera_zoom *= 0.9f;
                            g_camera_zoom = mathMax(g_camera_zoom,3);
                        } break;
                    }
                } break;
                case MotionNotify:{
                    cursor_position.x = (float)event.xmotion.x / g_surface.pixel_size.x * 2 - 1.0f;
                    cursor_position.y = -((float)event.xmotion.y / g_surface.pixel_size.y * 2 - 1.0f);
                } break;
                case ButtonRelease:{
                    switch(event.xbutton.button){
                        case MOUSE_LEFT:{
                            if(!item_held.exist)
                                break;
                            for(int i = countof(inventory);i--;){
                                Item* slot = inventory + i;
                                float offset = i * INVENTORY_OFFSET;
                                if(!intersectRectanglePoint(renderTransform((Vector2){INVENTORY_POSITION_X + offset,INVENTORY_POSITION_Y},RENDER_LEFT_UNDER),renderAspectratioTransform((Vector2){0.06f,0.06f}),cursor_position))
                                    continue;
                                inventoryMove(slot);
                                goto item_moved;
                            }
                            if(intersectRectanglePoint(renderTransform((Vector2)INVENTORY_HOLD_POS,RENDER_LEFT_UNDER),renderAspectratioTransform((Vector2){0.06f,0.06f}),cursor_position)){
                                inventoryMove(&item_hold);
                                goto item_moved;
                            }
                            if(tile_clicked){
                                switch(tile_clicked->type){
                                    case TILE_CHEST:{
                                        TileChest* chest = tile_clicked->data;
                                        for(int i = 0x10;i--;){
                                            int x = i / 4;
                                            int y = i % 4;
                                            if(!intersectRectanglePoint(renderAspectratioTransform((Vector2){x * 0.15f - 0.15f * 1.5f,y * 0.15f - 0.15f * 1.5f}),renderAspectratioTransform((Vector2){0.06f,0.06f}),cursor_position))
                                                continue;
                                            inventoryMove(chest->item + i);
                                            goto item_moved;
                                        }
                                    } break;
                                }
                            }
                            *item_held.from = item_held.item;
                        item_moved:
                            item_held.exist = false;
                            
                        } break;
                    }
                } break;
                case KeyPress:{
                    if(menu_state == MENU_CONSOLE){
                        switch(event.xkey.keycode){
                            default:{
                                if(console.index - console.buffer >= countof(console.buffer))
                                    break;
                                KeyTranslate key = keyTranslate(event.xkey.keycode);
                                console.timestamp_input = g_time.time;
                                switch(key){
                                    case KEY_TRANSLATE_BACK:{
                                        if(console.buffer == console.index)
                                            break;
                                        console.index -= 1;
                                    } break;
                                    case '\n':{
                                        String command = {.data = console.buffer,.size = console.index - console.buffer};
                                        print(command);
                                        for(CommandType i = countof(commands);i--;){
                                            if(!stringCompareSizeInsensitive(command,commands[i]))
                                                continue;
                                            switch(i){
                                                case COMMAND_GIVE:{
                                                    String item_name = stringWordNext(command);
                                                    for(ItemType j = ITEM_ESIZE - 1;j--;){
                                                        String name = itemNameGet(j);
                                                        if(!name.size || !stringCompareSizeInsensitive(item_name,name))
                                                            continue;
                                                        Item append = {.type = j,.count = 1};
                                                        Item* slot = inventorySlotGet(append);
                                                        itemAdd(slot,append);
                                                        goto item_found;
                                                    }
                                                    print((String)STRING_LITERAL("item not found\n"));
                                                    goto executed;
                                                item_found:;
                                                } break;
                                                case COMMAND_SAVE:{
                                                    chunkSerialize();
                                                } break;
                                                case COMMAND_SPAWN:{
                                                    EntityBee* bee = memoryAllocateZero(sizeof *bee);
                                                    bee->next = g_entity_bees;
                                                    bee->base.position = g_player.position;
                                                    g_entity_bees = bee;
                                                } break;
                                                case COMMAND_RDBACKEND:{
                                                    g_settings.vulkan ^= true;
                                                } break;
                                                case COMMAND_LIGHTING:{
                                                    g_settings.lighting ^= true;
                                                } break;
                                                case COMMAND_VSYNC:{
                                                    g_settings.vsync ^= true;
                                                    PRINT_VAR(g_settings.vsync);
                                                    if(!g_settings.vulkan)
                                                        openglVerticalSync();
                                                } break;
                                            }
                                            ConsoleContent* content = memoryArenaAllocate(&console.arena,sizeof *content);
                                            content->content = stringCreate(&console.arena,console.index - console.buffer);
                                            memoryCopy(content->content.data,console.buffer,content->content.size);
                                            content->next = console.content;
                                            console.content = content;
                                        
                                            console.index = console.buffer;
                                            goto executed;
                                        }
                                        print((String)STRING_LITERAL("command not found\n"));
                                    executed:;
                                    } break;
                                    default:{
                                        *console.index++ = key;
                                    } break;
                                }
                            } break;
                        }
                    }
                    switch(event.xkey.keycode){
                        case KEY_DOWN:{
                            if(menu_state != MENU_CRAFT)
                                break;
                            crafting_menu_page += 1;
                            crafting_menu_page %= countof(crafting_recipies) / N_PAGE_RECIPY + 1;
                        } break;
                        case KEY_UP:{
                            if(menu_state != MENU_CRAFT)
                                break;
                            crafting_menu_page -= 1;
                            if(crafting_menu_page < 0)
                                crafting_menu_page = countof(crafting_recipies) / N_PAGE_RECIPY;
                        } break;
                        case KEY_OEM_7:{
                            menu_state = MENU_CONSOLE;
                        } break;
                        case KEY_ESCAPE:{
                            if(tile_clicked){
                                tile_clicked = 0;
                                break;
                            }
                            if(wire_block1.exist){
                                wire_block1.exist = false;
                                break;
                            }
                            menu_state = menu_state == MENU_NONE ? MENU_PAUSE : MENU_NONE;
                        } break;
                        case KEY_C:{
                            if(menu_state != MENU_NONE)
                                break;
                            menu_state = MENU_CRAFT;
                        } break;
                        case KEY_0: case KEY_1: case KEY_2: case KEY_3: case KEY_4:
                        case KEY_5: case KEY_6: case KEY_7: case KEY_8: case KEY_9:{
                            if(menu_state != MENU_NONE)
                                break;
                            int index = (int[]){
                                [KEY_0] = 9,[KEY_1] = 0,[KEY_2] = 1,[KEY_3] = 2,[KEY_4] = 3,
                                [KEY_5] = 4,[KEY_6] = 5,[KEY_7] = 6,[KEY_8] = 7,[KEY_9] = 8,
                            } [event.xkey.keycode];
                            Item temp = item_hold;
                            item_hold = inventory[index];
                            inventory[index] = temp;
                        } break;
                        case KEY_F1: case KEY_F2: case KEY_F3: case KEY_F4:{
                            if(menu_state != MENU_NONE)
                                break;
                            overlay = (Overlay[]){
                                [KEY_F1] = OVERLAY_NORMAL,
                                [KEY_F2] = OVERLAY_GAS,
                                [KEY_F3] = OVERLAY_PLANT_GAS,
                                [KEY_F4] = OVERLAY_TEMPERATURE,
                            } [event.xkey.keycode];
                        } break;
                    }
                } break;
			}
		}
        XQueryKeymap(g_surface.display,g_key);
        unsigned mouse_keys;
        int dummy_int;
        Window dummy_window;
        XQueryPointer(g_surface.display,g_surface.window,&dummy_window,&dummy_window,&dummy_int,&dummy_int,&dummy_int,&dummy_int,&mouse_keys);

        inputMouseSet(KEY_LBUTTON,mouse_keys & 0x100);
        inputMouseSet(KEY_MBUTTON,mouse_keys & 0x200);
        inputMouseSet(KEY_RBUTTON,mouse_keys & 0x400);

        g_time.time = getTick();
        g_time.frame_delta = (float)(g_time.time - prev_time) / 0x10000;

#define SIM_SIZE 0x40
        
        for(int x = g_player.position.x - SIM_SIZE;x < g_player.position.x + SIM_SIZE;x++){
            for(int y = g_player.position.y - SIM_SIZE;y < g_player.position.y + SIM_SIZE;y++){
                Tile* tile = tileGet(x,y);
                Gas* gas = tileGasGet(tile);
                if(!gas)
                    continue;
                for(int i = GAS_ESIZE;i--;)
                    memoryZero(gas[i].flow,sizeof gas[i].flow);
            }
        }

        bool periodic = g_time.time - periodic_timestamp > 0x100000;
        
        if(periodic)
            periodic_timestamp += 0x100000;
        
        for(int x = g_player.position.x - SIM_SIZE;x < g_player.position.x + SIM_SIZE;x++){
            for(int y = g_player.position.y - SIM_SIZE;y < g_player.position.y + SIM_SIZE;y++){
                tileTick(x,y);
                if(periodic)
                    tileTickPeriodic(x,y);
            }
        }
        
        entityTick();
        powerGridTick();

        Tile* g_player_tile = tileGet(g_player.position.x,g_player.position.y);
        Gas* gas = tileGasGet(g_player_tile);
        if(gas){
            g_player.gas -= 0.0002f;
            float inhale = 0.0004f;
            inhale = mathMin(inhale - (g_player.gas + inhale - 0.25f),inhale);
            inhale = mathMin(gas[GAS_BREATH].amount,inhale);
            g_player.gas += inhale;
            gas[GAS_BREATH].amount -= inhale;
            gas[GAS_PLANT].amount += inhale;
        
            if(g_player.gas < 0){
                gameReset();
                continue;
            }
        }
        
        physicsTick(&g_player.position,&g_player.velocity,PLAYER_SIZE);

        if(menu_state == MENU_NONE){
            if(keyDown(KEY_A))
                g_player.velocity.x -= 0.3f * g_time.frame_delta;
            if(keyDown(KEY_D))
                g_player.velocity.x += 0.3f * g_time.frame_delta;
            if(keyDown(KEY_S))
                g_player.velocity.y -= 0.3f * g_time.frame_delta;
            if(keyDown(KEY_W))
                g_player.velocity.y += 0.3f * g_time.frame_delta;

            if(keyDown(KEY_RBUTTON)){
                Vector2 map_pos = renderPositionTransform(cursor_position);
                float dist = vector2DistanceSquare(map_pos,g_player.position);
                if(dist < 8 && lineOfSight(map_pos,g_player.position)){
                    Tile* tile = tileGet(map_pos.x,map_pos.y);
                    if(tile->type != TILE_AIR){
                        if(tile->type != TILE_SOLID){
                            EntityItem* item = memoryAllocateZero(sizeof *item);
                            item->item.type = tile->type;
                            item->item.count = 1;
                            item->position.x = mathFloor(map_pos.x) + 0.5f;
                            item->position.y = mathFloor(map_pos.y) + 0.5f;
                            
                            item->next = g_entity_items;
                            g_entity_items = item;
                        }
                        tileSet(tile,TILE_AIR);
                    }
                }
            }
        }

        g_player.food -= 0.00005f * g_time.frame_delta;
        if(g_player.food < 0){
            gameReset();
            continue;
        }

        if(item_hold.item_type == ITEM_TORCH && item_hold.activated){
            lightingListAdd(g_player.position,(Color){10.0f,7.0f,3.0f});
        }
        else{
            for(int i = countof(inventory);i--;){
                Item* item = inventory + i;
                if(item->type != ITEM_TORCH || !item->activated)
                    continue;
                lightingListAdd(g_player.position,(Color){10.0f,7.0f,3.0f});
                break;
            }
        }

        for(int i = countof(inventory);i--;){
            Item* item = inventory + i;
            if(item->item_type == ITEM_TORCH && item->activated){
                item->durability -= 0.0003f * g_time.frame_delta;
                if(item->durability < 0){
                    item->count = 0;
                    item->type = ITEM_NONE;
                }
            }
        }
        if(item_hold.item_type == ITEM_TORCH && item_hold.activated){
            item_hold.durability -= 0.0003f * g_time.frame_delta;
            if(item_hold.durability < 0){
                item_hold.count = 0;
                item_hold.type = ITEM_NONE;
            }
        }

        //rendering
        int x_min = g_player.position.x - g_camera_zoom * g_surface.aspect_ratio.x;
        int x_max = g_player.position.x + g_camera_zoom * g_surface.aspect_ratio.x;
        int y_min = g_player.position.y - g_camera_zoom * g_surface.aspect_ratio.y;
        int y_max = g_player.position.y + g_camera_zoom * g_surface.aspect_ratio.y;

        for(int x = x_min - 1;x <= x_max;x++){
            for(int y = y_min - 1;y <= y_max;y++){
                Vector2 tile_pos = tilePositionTransform((Vector2){x + 0.5f,y + 0.5f});
                Tile* tile = tileGet(x,y);

                if(overlay == OVERLAY_TEMPERATURE){
                    renderSquare(tile_pos,tileSizeTransform(1),(Color){tile->temperature * 0.02f,tile->temperature * 0.02f,tile->temperature * 0.02f},RENDER_MIDDLE);
                    continue;
                }

                if(g_settings.lighting){
                    if(g_tile_static[tile->type].low){
                        Vector2 corner_pos[] = {
                            {x,y},
                            {x,y + 1},
                            {x + 1,y},
                            {x + 1,y + 1},
                        };
                        Color lighting[countof(corner_pos)] = {0};
                        for(int j = countof(corner_pos);j--;){
                            lighting[j] = lightingApply(corner_pos[j]);
                            lighting[j].r *= g_tile_static[tile->type].color.r;
                            lighting[j].g *= g_tile_static[tile->type].color.g;
                            lighting[j].b *= g_tile_static[tile->type].color.b;
                        }
                        Vector2 pos = tilePositionTransform((Vector2){x + 0.25f,y + 0.25f});
                        Vector2 world_pos = {x + 0.5f,y + 0.5f};
                        renderTileLow(pos,tileSizeTransform(1.0f),lighting,world_pos);
                    }
                    else{
                        TileStatic* tile_s = g_tile_static + tile->type;

                        for(int j = N_LIGHTMAP * N_LIGHTMAP;j--;){
                            int jx = j / N_LIGHTMAP;
                            int jy = j % N_LIGHTMAP;
                            lightingFloorGet((Vector2){x + jx * LIGHTMAP_SIZE,y + jy * LIGHTMAP_SIZE},x * N_LIGHTMAP + jx,y * N_LIGHTMAP + jy,x,y);
                        }
                        
                        if(tile_s->floor || tile->type == TILE_DOOR && ((TileGas*)tile->data)->open){
                            Vector2 world_pos = {x + 0.5f,y + 0.5f};
                            Vector2 t_pos = {x + 0.5f,y + 0.5f};
                            Vector2 pos = tilePositionTransform(t_pos);
                            renderFloor(pos,tileSizeTransform(1.0f),(void*)&tile_s->color,world_pos);
                            continue;
                        }
                        else{
                            int c_indices[] = {0,2,1,5,3,7,4,6};
                                
                            Vector2i offsets[] = {
                                {0,0},{0,1},
                                {0,0},{1,0},
                                {0,0},{1,0},
                                {0,0},{0,1},
                            };
                            for(int j = countof(c_indices);j--;){
                                lightingTileGet((Vector2){x + c_indices[j] / 2 / 2 * 0.5f,y + c_indices[j] / 2 % 2 * 0.5f},x * 2 + offsets[j].x,y * 2 + offsets[j].y,j);
                            }
                            
                            Vector2 world_pos = {x + 0.5f,y + 0.5f};
                            Vector2 t_pos = {x + 0.5f,y + 0.5f};
                            Vector2 pos = tilePositionTransform(t_pos);
                            int border = 0;
                            for(int j = countof(g_neighbours);j--;){
                                Vector2i neighbours[] = {
                                    { 1,1},
                                    {-1,-1},
                                    {-1, 1},
                                    {1,-1},
                                };
                                border |= (tileGet(x + g_neighbours[j].x,y + g_neighbours[j].y)->type == TILE_AIR) << j;
                                border |= (tileGet(x + neighbours[j].x,y + neighbours[j].y)->type == TILE_AIR) << j + 4;
                            }
                            if(border & 0x01){
                                Vector2 t_pos = {x + 0.875f,y + 0.5f};
                                Vector2 size = {0.25f,1.0f};
                                if(border & 0x04){
                                    t_pos.y -= 0.125f;
                                    size.y -= 0.25f;
                                    
                                    Vector2 c_t_pos = {x + 0.875f,y + 0.875f};
                                    Vector2 c_size = {0.25f,0.25f};
                                    Vector2 pos = tilePositionTransform(c_t_pos);
                                    renderCorner(pos,tileSizeTransform(c_size),c_t_pos,3 | 2 << 2,tile_s->color);
                                }
                                if(border & 0x08){
                                    t_pos.y += 0.125f;
                                    size.y -= 0.25f;
                                    
                                    Vector2 c_t_pos = {x + 0.875f,y + 0.125f};
                                    Vector2 c_size = {0.25f,0.25f};
                                    Vector2 pos = tilePositionTransform(c_t_pos);
                                    renderCorner(pos,tileSizeTransform(c_size),c_t_pos,3 | 1 << 2,tile_s->color);
                                }
                                Vector2 pos = tilePositionTransform(t_pos);
                                renderWall(pos,tileSizeTransform(size),t_pos,size,3,tile_s->color);
                            }
                            if(border & 0x02){
                                Vector2 t_pos = {x + 0.125f,y + 0.5f};
                                Vector2 size = {0.25f,1.0f};

                                if(border & 0x04){
                                    t_pos.y -= 0.125f;
                                    size.y -= 0.25f;
                                    
                                    Vector2 c_t_pos = {x + 0.125f,y + 0.875f};
                                    Vector2 c_size = {0.25f,0.25f};
                                    Vector2 pos = tilePositionTransform(c_t_pos);
                                    renderCorner(pos,tileSizeTransform(c_size),c_t_pos,0 | 2 << 2,tile_s->color);
                                }
                                if(border & 0x08){
                                    t_pos.y += 0.125f;
                                    size.y -= 0.25f;
                                    
                                    Vector2 c_t_pos = {x + 0.125f,y + 0.125f};
                                    Vector2 c_size = {0.25f,0.25f};
                                    Vector2 pos = tilePositionTransform(c_t_pos);
                                    renderCorner(pos,tileSizeTransform(c_size),c_t_pos,0 | 1 << 2,tile_s->color);
                                }
                                Vector2 pos = tilePositionTransform(t_pos);
                                renderWall(pos,tileSizeTransform(size),t_pos,size,0,tile_s->color);
                            }
                            if(border & 0x04){
                                Vector2 t_pos = {x + 0.5f,y + 0.875f};
                                Vector2 size = {1.0f,0.25f};
                                if(border & 0x01){
                                    t_pos.x -= 0.125f;
                                    size.x -= 0.25f;
                                    
                                    Vector2 c_t_pos = {x + 0.875f,y + 0.875f};
                                    Vector2 c_size = {0.25f,0.25f};
                                    Vector2 pos = tilePositionTransform(c_t_pos);
                                    renderCorner(pos,tileSizeTransform(c_size),c_t_pos,2 | 3 << 2,tile_s->color);
                                }
                                if(border & 0x02){
                                    t_pos.x += 0.125f;
                                    size.x -= 0.25f;
                                    
                                    Vector2 c_t_pos = {x + 0.125f,y + 0.875f};
                                    Vector2 c_size = {0.25f,0.25f};
                                    Vector2 pos = tilePositionTransform(c_t_pos);
                                    renderCorner(pos,tileSizeTransform(c_size),c_t_pos,2 | 0 << 2,tile_s->color);
                                }
                                Vector2 pos = tilePositionTransform(t_pos);
                                
                                renderWall(pos,tileSizeTransform(size),t_pos,size,2,tile_s->color);
                            }
                            if(border & 0x08){
                                Vector2 t_pos = {x + 0.5f,y + 0.125f};
                                Vector2 size = {1.0f,0.25f};
                                if(border & 0x01){
                                    t_pos.x -= 0.125f;
                                    size.x -= 0.25f;
                                    
                                    Vector2 c_t_pos = {x + 0.875f,y + 0.125f};
                                    Vector2 c_size = {0.25f,0.25f};
                                    Vector2 pos = tilePositionTransform(c_t_pos);
                                    renderCorner(pos,tileSizeTransform(c_size),c_t_pos,1 | 3 << 2,tile_s->color);
                                }
                                if(border & 0x02){
                                    t_pos.x += 0.125f;
                                    size.x -= 0.25f;
                                    
                                    Vector2 c_t_pos = {x + 0.125f,y + 0.125f};
                                    Vector2 c_size = {0.25f,0.25f};
                                    Vector2 pos = tilePositionTransform(c_t_pos);
                                    renderCorner(pos,tileSizeTransform(c_size),c_t_pos,1 | 0 << 2,tile_s->color);
                                }
                                Vector2 pos = tilePositionTransform(t_pos);
                                renderWall(pos,tileSizeTransform(size),t_pos,size,1,tile_s->color);
                            }
                            for(int i = 4;i--;){
                                int tx = i / 2;
                                int ty = i % 2;
                                Vector2 corner_pos[] = {
                                    {x + tx * 0.5f,y + ty * 0.5f},
                                    {x + tx * 0.5f,y + 0.5f + ty * 0.5f},
                                    {x + tx * 0.5f + 0.5f,y + ty * 0.5f},
                                    {x + tx * 0.5f + 0.5f,y + 0.5f + ty * 0.5f},
                                };
                                Vector2i offsets[] = {
                                    {0,0},{0,1},
                                    {0,0},{1,0},
                                    {0,0},{1,0},
                                    {0,0},{0,1},
                                };
                                int c_indices[] = {0,2,1,5,3,7,4,6};
                            
                                for(int j = countof(c_indices);j--;)
                                    lightingTileGet(corner_pos[c_indices[j] / 2],x * 2 + tx + offsets[j].x,y * 2 + ty + offsets[j].y,j);
                            }
                        }
                     
                    }
                }
                else{
                    switch(tile->type){
                        case TILE_WATER:{
                            Color color = g_tile_static[tile->type].color;
                            TileGas* water = tile->data;
                            color.r *= 1 - water->amount * 0.5f;
                            color.g *= 1 - water->amount * 0.5f;
                            color.b *= 1 - water->amount * 0.5f;
                            renderSquare(tile_pos,tileSizeTransform(1),color,RENDER_MIDDLE);
                        } break;
                        default:{
                            renderSquare(tile_pos,tileSizeTransform(1),g_tile_static[tile->type].color,RENDER_MIDDLE);
                        } break;
                    }
                }

                switch(tile->type){
                    case TILE_FARM:{
                        Color base_color = {0.2f,0.8f,0.2f};
                        Vector2 size = {0.15f,(tile->plant_growth + 4) * 0.012f};
                        Vector2 plant_pos[] = {
                            {x + 0.3f,y + 0.5f},
                            {x + 0.7f,y + 0.3f},
                            {x + 0.7f,y + 0.7f},
                        };
                        Vector2 size_transform = tileSizeTransform(size);
                        Vector2 berry_size = tileSizeTransform(((Vector2){0.075f,0.075f}));
                        if(tile->farm_water){
                            Vector2 size = tileSizeTransform(((Vector2){0.1f,0.1f}));
                            renderRectangle(tilePositionTransform((Vector2){x + 0.5f,y + 0.5f}),size,(Color){0.1f,0.3f,0.8f},RENDER_MIDDLE);
                        }
                        for(int i = countof(plant_pos);i--;){
                            Color color = lightingApply(plant_pos[i]);
                            color.r *= base_color.r;
                            color.g *= base_color.g;
                            color.b *= base_color.b;
                            if(tile->farm_dirt){
                                Vector2 size = tileSizeTransform(((Vector2){0.23f,0.23f}));
                                renderRectangle(tilePositionTransform(plant_pos[i]),size,g_tile_static[TILE_DIRT].color,RENDER_MIDDLE);
                            }
                            if(!tile->plant)
                                continue;
                            plant_pos[i].y += size.y;
                            renderRectangle(tilePositionTransform(plant_pos[i]),size_transform,color,RENDER_MIDDLE);
                            if(tile->plant_growth != FARM_GROWN)
                                continue;
                            Color berry_color = lightingApply(plant_pos[i]);
                            berry_color.r *= 0.9f;
                            berry_color.g *= 0.2f;
                            berry_color.b *= 0.6f;
                            Vector2 berry_pos[] = {
                                {plant_pos[i].x - 0.075f,plant_pos[i].y},
                                {plant_pos[i].x + 0.075f,plant_pos[i].y + 0.075f},
                            };
                            renderRectangle(tilePositionTransform(berry_pos[0]),berry_size,berry_color,RENDER_MIDDLE);
                            renderRectangle(tilePositionTransform(berry_pos[1]),berry_size,berry_color,RENDER_MIDDLE);
                        }
                    } break;
                    case TILE_AIR:{
                        switch(overlay){
                            case OVERLAY_GAS:{
                                TileAir* air = tile->data;
                                Color color = gas_static[GAS_BREATH].color;
                                renderSquare(tile_pos,tileSizeTransform(1.0f),(Color){color.r * air->gasses[GAS_BREATH].amount,color.g * air->gasses[GAS_BREATH].amount,color.b * air->gasses[GAS_BREATH].amount},RENDER_MIDDLE);
                            } break;
                            case OVERLAY_PLANT_GAS:{
                                TileAir* air = tile->data;
                                Color color = gas_static[GAS_PLANT].color;
                                renderSquare(tile_pos,tileSizeTransform(1.0f),(Color){color.b * air->gasses[GAS_PLANT].amount,color.g * air->gasses[GAS_PLANT].amount,color.b * air->gasses[GAS_PLANT].amount},RENDER_MIDDLE);
                            } break;
                        }
                    } break;
                    case TILE_GENERATOR_GAS:{
                        Vector2 position = tilePositionTransform((Vector2){x + 0.2f,y + 0.8f});
                        renderFrame(position,(Vector2){0.01f + 0.004f,0.01f + 0.004f},(Color){0.1f,0.1f,0.1f},0.002f,RENDER_MIDDLE);
                        PowerGrid* grid = tilePowerGridGet(tile);
                        if(!grid)
                            renderSquare(position,0.01f,(Color){0.3f,0.3f,0.3f},RENDER_MIDDLE);
                        else if(grid->satisfaction >= 1 - MATH_EPSILON)
                            renderSquare(position,0.01f,(Color){0.3f,0.8f,0.3f},RENDER_MIDDLE);
                        else if(grid->satisfaction <= MATH_EPSILON)
                            renderSquare(position,0.01f,(Color){0.8f,0.3f,0.3f},RENDER_MIDDLE);
                        else
                            renderSquare(position,0.01f,(Color){0.8f,0.8f,0.3f},RENDER_MIDDLE);
                    } break;
                    case TILE_COMBUSTION:{
                        TileGas* combustion = tile->data;
                        Vector2 position = tilePositionTransform((Vector2){x + 0.5f,y + 0.8f});
                        renderValueBar(position,tileSizeTransform(((Vector2){0.8f,0.2f})),(Color){0.3f,0.8f,0.3f},combustion->fuel,RENDER_MIDDLE);
                    } break;
                    case TILE_PLANT:{
                        if(tile->grow){
                            Vector2 size = {0.8f,0.2f};
                            Vector2 position = tilePositionTransform((Vector2){x + 0.5f,y + 0.8f});
                            renderValueBar(position,tileSizeTransform(size),(Color){0.3f,0.3f,0.8f},tile->grow,RENDER_MIDDLE);
                        }
                    } break;
                }
            }
        }
        
        for(EntityItem* entity = g_entity_items;entity;entity = entity->next){
            Color color = lightingApply(entity->position);
            color.r *= g_tile_static[entity->item.type].color.r;
            color.g *= g_tile_static[entity->item.type].color.g;
            color.b *= g_tile_static[entity->item.type].color.b;
            renderSquare(tilePositionTransform(entity->position),tileSizeTransform(ITEM_SIZE),color,RENDER_MIDDLE);
        }

        for(EntityGas* entity = g_entity_gas;entity;entity = entity->next){
            Color color = lightingApply(entity->position);
            color.r *= gas_static[entity->gas_type].color.r;
            color.g *= gas_static[entity->gas_type].color.g;
            color.b *= gas_static[entity->gas_type].color.b;
            renderSquare(tilePositionTransform(entity->position),tileSizeTransform(GAS_SIZE),color,RENDER_MIDDLE);
        }

        for(EntityBee* entity = g_entity_bees;entity;entity = entity->next){
            Color color = lightingApply(entity->base.position);
            color.r *= 0.8f;
            color.g *= 0.8f;
            color.b *= 0.1f;
            renderSquare(tilePositionTransform(entity->base.position),tileSizeTransform(BEE_SIZE),color,RENDER_MIDDLE);
            if(entity->state == BEE_STATE_DESTROY || entity->state == BEE_STATE_BUILD){
                renderSegment(tilePositionTransform(entity->base.position),tilePositionTransform(entity->destination),tileSizeTransform(0.03f),(Color){0.0f,0.7f,0.8f},RENDER_MIDDLE);
                renderValueBar(tilePositionTransform(entity->destination),tileSizeTransform(((Vector2){0.8f,0.2f})),(Color){0.2f,0.8f,0.2f},entity->progress,RENDER_MIDDLE);
            }
        }

        Color player_color = lightingApply((Vector2){g_player.position.x + 0.5f,g_player.position.y + 0.5f});
        player_color.r *= 0.3f;
        player_color.g *= 0.5f;
        player_color.b *= 0.5f;
        renderSquare((Vector2){0},tileSizeTransform(PLAYER_SIZE * 2),player_color,RENDER_MIDDLE);

        if(wire_block1.exist){
            Vector2 position_1 = tilePositionTransform((Vector2){wire_block1.position.x + 0.5f,wire_block1.position.y + 0.5f});
            renderSegment(position_1,(Vector2){cursor_position.x * g_surface.aspect_ratio.x,cursor_position.y * g_surface.aspect_ratio.y},0.005f,(Color){0.8f,0.6f,0.1f},RENDER_MIDDLE);
        }

        //PRINT_VAR(powergrid_list);
        
        for(PowerGrid* grid = powergrid_list;grid;grid = grid->next){
            for(PowerConnection* connection = grid->connection_list;connection;connection = connection->next){
                Vector2 source = tilePositionTransform((Vector2){connection->source.x + 0.5f,connection->source.y + 0.5f});
                Vector2 dest   = tilePositionTransform((Vector2){connection->destination.x + 0.5f,connection->destination.y + 0.5f});
                unsigned v = mathHash((intptr_t)grid);
                Color debug = {(float)(v >> 0 & 0xFF) / 0x100,(float)(v >> 8 & 0xFF) / 0x100,(float)(v >> 16 & 0xFF) / 0x100};
                renderSegment(source,dest,0.005f,debug,RENDER_MIDDLE);
#if 0
                renderSegment(source,dest,0.005f,(Color){0.8f,0.6f,0.1f},RENDER_MIDDLE);
#endif
            }
        }

        Vector2 tile_pos = renderPositionTransform(cursor_position);
        Tile* point = tileGet(tile_pos.x,tile_pos.y);
        
        if(point->type != TILE_AIR && vector2DistanceSquare(g_player.position,tile_pos) < 8 && lineOfSight(tile_pos,g_player.position)){
            renderString((Vector2){0.15f,-0.15f},itemNameGet(point->type),0.05f,(Color){1,1,1},0.05f,RENDER_LEFT_UPPER);
        }
        
        renderValueBar((Vector2){0.33f,0.28f},(Vector2){0.2f,0.025f},(Color){0.3f,0.8f,0.3f},g_player.health,RENDER_LEFT_UNDER);
        renderValueBar((Vector2){0.33f,0.35f},(Vector2){0.2f,0.025f},(Color){0.3f,0.3f,0.8f},g_player.gas * 4,RENDER_LEFT_UNDER);
        renderValueBar((Vector2){0.33f,0.42f},(Vector2){0.2f,0.025f},(Color){0.8f,0.6f,0.1f},g_player.food,RENDER_LEFT_UNDER);

        renderFrame((Vector2){-0.25f,-0.85},(Vector2){0.68f,0.08f},(Color){0.2f,0.2f,0.2f},0.005f,RENDER_LEFT_UNDER);

        for(int i = countof(inventory);i--;){
            Item* slot = inventory + i;
            float offset = i * INVENTORY_OFFSET;
            renderInventorySlot(slot,(Vector2){INVENTORY_POSITION_X + offset,INVENTORY_POSITION_Y},true,RENDER_LEFT_UNDER);
        }

        renderInventorySlot(&item_hold,(Vector2)INVENTORY_HOLD_POS,true,RENDER_LEFT_UNDER);
        
        if(item_hold.count)
            renderString((Vector2){(Vector2)INVENTORY_HOLD_POS.x + 0.11f,(Vector2)INVENTORY_HOLD_POS.y},itemNameGet(item_hold.type),0.05f,(Color){1,1,1},0.05f,RENDER_LEFT_UNDER);
        
        if(tile_clicked){
            switch(tile_clicked->type){
                case TILE_CHEST:{
                    TileChest* chest = tile_clicked->data;
                    for(int i = 0x10;i--;){
                        int x = i / 4;
                        int y = i % 4;
                        renderInventorySlot(chest->item + i,(Vector2){x * 0.15f - 0.15f * 1.5f,y * 0.15f - 0.15f * 1.5f},true,RENDER_MIDDLE);
                    }
                } break;
            }
        }
        else{
            switch(menu_state){
                case MENU_CRAFT:{
                    renderFrame((Vector2){0},(Vector2){0.4,CRAFT_BOX_SIZE / 2 * N_PAGE_RECIPY + 0.05f},(Color){0.2f,0.2f,0.2f},0.005f,RENDER_MIDDLE);
                    renderRectangle((Vector2){0},(Vector2){0.4 - 0.01f,CRAFT_BOX_SIZE / 2 * N_PAGE_RECIPY  - 0.01f + 0.05f},(Color){0.1f,0.1f,0.1f},RENDER_MIDDLE);
                    for(int i = N_PAGE_RECIPY;i--;){
                        int index = i + crafting_menu_page * N_PAGE_RECIPY;
                        if(index >= countof(crafting_recipies))
                           continue;
                        CraftingRecipy* recipy = crafting_recipies + index;
                        float offset = i * CRAFT_BOX_SIZE - (N_PAGE_RECIPY - 1) * CRAFT_BOX_SIZE / 2;
                        offset = -offset;
                        Color b_color = craftingCraftable(*recipy) ? (Color){0.2f,0.6f,0.2f} : (Color){0.2f,0.2f,0.2f};
                        if(intersectRectanglePoint(renderAspectratioTransform((Vector2){0,offset}),renderAspectratioTransform((Vector2){0.32f,0.09f}),cursor_position)){
                            b_color.r += 0.2f;
                            b_color.g += 0.2f;
                            b_color.b += 0.2f;
                        }
                        renderFrame(renderAspectratioTransform((Vector2){0,offset}),(Vector2){0.32f,0.09f},b_color,0.005f,RENDER_MIDDLE);
                        renderInventorySlot(recipy->cost + 0,(Vector2){-0.2f,offset},false,RENDER_MIDDLE);
                        renderInventorySlot(recipy->cost + 1,(Vector2){-0.05f,offset},false,RENDER_MIDDLE);
                        renderChar((Vector2){0.1f,0.0f + offset},'=',0.1f,(Color){1.0f,1.0f,1.0f},0.05f,RENDER_MIDDLE);
                        renderInventorySlot(&recipy->result,(Vector2){0.2f,offset},false,RENDER_MIDDLE);
                        renderString((Vector2){-0.28f,offset + 0.11f},itemNameGet(recipy->result.type),0.03f,(Color){1.0f,1.0f,1.0f},0.05f,RENDER_MIDDLE);
                    }
                    renderString((Vector2){-0.355f,(N_PAGE_RECIPY - 1) * CRAFT_BOX_SIZE / 2 + 0.145f},(String)STRING_LITERAL("crafting"),0.05f,(Color){1.0f,1.0f,1.0f},0.05f,RENDER_MIDDLE);
                } break;
                case MENU_PAUSE:{
                    
                } break;
                case MENU_CONSOLE:{
                    renderRectangle((Vector2){0},(Vector2){0.5f,0.5f},(Color){0.2f,0.2f,0.2f},RENDER_MIDDLE);
                    String command = STRING_LITERAL(">");
                    String content = (String){
                        .data = console.buffer,
                        .size = console.index - console.buffer
                    };
                    command = stringConcat(&g_arena_frame,command,content);
                    float offset = -0.45f;
                    renderFrame((Vector2){0,offset},(Vector2){0.5f,0.05f},(Color){0.2f,0.8f,0.2f},0.003f,RENDER_MIDDLE);
                    if(!(g_time.time - console.timestamp_input >> 19 & 1))
                        command = stringConcatChar(&g_arena_frame,command,'_');
                    renderString((Vector2){-0.45f,offset},command,0.05f,(Color){1.0f,1.0f,1.0f},0.05f,RENDER_MIDDLE);
                    offset += 0.1f;
                    for(ConsoleContent* content = console.content;content;content = content->next){
                        renderString((Vector2){-0.45f,offset},content->content,0.05f,(Color){1.0f,1.0f,1.0f},0.05f,RENDER_MIDDLE);
                        offset += 0.07f;
                        if(offset > 0.9f)
                            break;
                    }
                    
                } break;
            }
        }
        if(item_held.exist){
            Vector2 gui_pos = {cursor_position.x * g_surface.aspect_ratio.x,cursor_position.y * g_surface.aspect_ratio.y};
            renderItem(&item_held.item,gui_pos,false,RENDER_MIDDLE);
        }
                
        //PRINT_VAR(g_time.frame_delta * 0x10000);
        //cleanup
        prev_time = g_time.time;
        g_time.tick += 1;
        lightingUpload();
        lightingListClear();
        if(g_settings.vulkan)
            vulkanSwapBuffers();
        else
            openglSwapBuffers();
        memoryArenaFree(&g_arena_frame);
    }
}
