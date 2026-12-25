#include "lighting.h"
#include "math.h"
#include "main.h"
#include "vulkan.h"

structure(Light){
    Light* next;
    Vector2 position;
    Color color;
};

static Light* light_list;

structure(LightHash){
    uint32 hash;
    uint32 update_tick;
    Color luminance;
};

#define LIGHTING_HASHTABLE_SIZE 0x40000

static LightHash lighting_hashtable[0x40000];

void lightingUpload(void){
    memoryCopy(g_lightmap_buffer.mapped,lighting_hashtable,sizeof lighting_hashtable);
}

static LightHash* lightingGet(uint32 light_hash){
    LightHash* lighting = lighting_hashtable + light_hash % LIGHTING_HASHTABLE_SIZE;
    uint32 update_tick = g_time.tick - lighting->update_tick;
    LightHash* update_dated = lighting;
    for(int i = light_hash % LIGHTING_HASHTABLE_SIZE + 1;i < light_hash % LIGHTING_HASHTABLE_SIZE + 0x20;i++){
        if(lighting->hash == light_hash)
            return lighting;
        if(lighting->hash){
            lighting = lighting_hashtable + i % LIGHTING_HASHTABLE_SIZE;
            if(g_time.tick - lighting->update_tick > update_tick){
                update_tick = g_time.tick - lighting->update_tick;
                update_dated = lighting;
            }
            continue;
        }
        return lighting;
    }
    return update_dated;
}

static LightHash* lightingGetRead(uint32 light_hash){
    LightHash* lighting = lighting_hashtable + light_hash % LIGHTING_HASHTABLE_SIZE;
    for(int i = light_hash % LIGHTING_HASHTABLE_SIZE + 1;i < light_hash % LIGHTING_HASHTABLE_SIZE + 0x20;i++){
        if(lighting->hash == light_hash)
            return lighting;
        if(lighting->hash){
            lighting = lighting_hashtable + i % LIGHTING_HASHTABLE_SIZE;
            continue;
        }
        return lighting;
    }
    return 0;
}

Color lightingApply(Vector2 position){
    if(!g_settings.lighting)
        return (Color){1,1,1};
    Color lighting = {0};
    for(Light* light = light_list;light;light = light->next){
        Tile* tile = tileGet(light->position.x,light->position.y);
        if(!tileLineOfSightCorner(position,light->position))
            continue;
        float strength = mathReciprocal((vector2DistanceSquare(position,light->position) + 1));

        lighting.r += light->color.r * strength;
        lighting.g += light->color.g * strength;
        lighting.b += light->color.b * strength;
    }
    return (Color){lighting.r,lighting.g,lighting.b};
}

static Color lightingApplyNormal(Vector2 position,Vector2 normal){
    if(!g_settings.lighting)
        return (Color){1,1,1};
    Color lighting = {0};
    for(Light* light = light_list;light;light = light->next){
        Tile* tile = tileGet(light->position.x,light->position.y);
        Vector2 direction = vector2Direction(position,light->position);
        float strength = vector2Dot(direction,normal);

        if(strength < 0 || !tileLineOfSightCorner(position,light->position))
            continue;

        strength *= mathReciprocal((vector2DistanceSquare(position,light->position) + 1));
        
        lighting.r += light->color.r * strength;
        lighting.g += light->color.g * strength;
        lighting.b += light->color.b * strength;
    }
    return (Color){lighting.r,lighting.g,lighting.b};
}

#define GLOBAL_ILLUMINATION_CUTOFF 20

Color lightingFloorGet(Vector2 position,int x,int y,int tile_x,int tile_y){
    unsigned hash = mathHash((x & 0xFFFFu) << 16 | (y & 0xFFFFu) | 0x80000000);
    //  PRINT_VAR(hash);
    LightHash* floor_hash = lightingGet(hash);

    if(g_camera_zoom > GLOBAL_ILLUMINATION_CUTOFF)
        return lightingApply(position);
    
    if(g_time.time - floor_hash->update_tick < 0x8000){
        Color lighting = floor_hash->luminance;
        return lighting;
    }
    Color lighting = lightingApply(position);
    int area = 11;
    for(int k = area * area;k--;){
        int tx2 = tile_x + k / area - area / 2;
        int ty2 = tile_y + k % area - area / 2;
        Tile* neighbour = tileGet(tx2,ty2);
        
        if(g_tile_static[neighbour->type].floor || g_tile_static[neighbour->type].low)
            continue;

        for(int m = 4;m--;){
            Vector2 cell_position = {tx2 + 0.25f + (m / 2) * 0.5f,ty2 + 0.25f + (m % 2) * 0.5f};
            Vector2 direction = vector2Direction(cell_position,position);
#if 1
            if(!lineOfSight(cell_position,position))
                continue;
#endif
            Vector2 normals[] = {
                {-1,0},
                {0,-1},
                {0,1},
                {1,0},
            };

            Vector2i offsets[] = {
                {0,1},
                {1,0},
                {1,0},
                {0,1},
            };
                                            
            for(int l = countof(normals);l--;){
                float strength = vector2Dot(normals[l],direction) * 0.25f;
                if(strength < 0)
                    continue;
                strength *= mathReciprocal((vector2DistanceSquare(position,cell_position) + 0.1f));
                unsigned hash = mathHash(((tx2 * 2 + m / 2) & 0x3FFFu) << 17 | ((ty2 * 2 + m % 2) & 0x3FFFu) << 3 | l);
                LightHash* lighting_hash = lightingGetRead(hash);

                unsigned hash2 = mathHash(((tx2 * 2 + m / 2 + offsets[l].x) & 0x3FFFu) << 17 | ((ty2 * 2 + m % 2 + offsets[l].y) & 0x3FFFu) << 3 | l);
                LightHash* lighting_hash2 = lightingGetRead(hash2);
                                                
                if(!lighting_hash || !lighting_hash2)
                    continue;
               
                lighting.r += (lighting_hash->luminance.r + lighting_hash2->luminance.r) * g_tile_static[neighbour->type].color.r * strength;
                lighting.g += (lighting_hash->luminance.g + lighting_hash2->luminance.g) * g_tile_static[neighbour->type].color.g * strength;
                lighting.b += (lighting_hash->luminance.b + lighting_hash2->luminance.b) * g_tile_static[neighbour->type].color.b * strength;
            }
        }
    }
    floor_hash->hash = hash;
    floor_hash->luminance = lighting;
    floor_hash->update_tick = g_time.time;

    return lighting;
}

Color lightingTileGet(Vector2 position,int x,int y,int index){
    int c_indices[] = {0,2,1,5,3,7,4,6};
    Vector2 normals[] = {
        {-1,0},{0,-1},
        {-1,0},{0,1},
        {1,0},{0,-1},
        {1,0},{0,1},
    };

    if(g_camera_zoom > GLOBAL_ILLUMINATION_CUTOFF)
        lightingApplyNormal(position,normals[c_indices[index]]);
    
    unsigned hash = mathHash(((x) & 0x3FFFu) << 17 | ((y) & 0x3FFFu) << 3 | index / 2);
                                
    LightHash* lighting_hash = lightingGet(hash);

    if(g_time.time - lighting_hash->update_tick < 0x8000)
        return lighting_hash->luminance;

    Color lighting = lightingApplyNormal(position,normals[c_indices[index]]);
    
    lighting_hash->luminance = lighting;
    lighting_hash->hash = hash;
    lighting_hash->update_tick = g_time.time;

    return lighting;
}

void lightingListAdd(Vector2 position,Color luminance){
    Light* light = memoryArenaAllocate(&g_arena_frame,sizeof *light);
    light->color = luminance;
    light->position = position;
    light->next = light_list;
    light_list = light;
}

void lightingListClear(void){
    light_list = 0;
}
