#version 450 core
#extension GL_EXT_buffer_reference : require

layout (location = 0) out vec4 FragColor;

layout (location = 0) in vec2 uv_io;
layout (location = 1) flat in vec3 color_io;
layout (location = 2) in vec2 world_position_io;
layout (location = 3) flat in int orientation_io;

struct LightHash {
    uint hash;
    uint update_tick;
    float luminance[3];
};

layout(buffer_reference,std430,buffer_reference_align = 4) readonly buffer Lightmap {
    LightHash data[];
};

layout(push_constant) uniform Push {
    Lightmap lightmap;
} pc;

uint mathHash(uint x){
    x ^= x << 13u;
    x ^= x >> 17u;
    x ^= x << 5u;
	return x;
}

#define LIGHTING_HASHTABLE_SIZE 0x40000

uint lightingGetRead(uint light_hash){
    for(uint i = 0u;i < 32u;i++){
        uint index = (light_hash + i) % LIGHTING_HASHTABLE_SIZE;
        uint hash = pc.lightmap.data[index].hash;
        if(hash == light_hash)
            return index;
    }
    return ~0u;
}

void main(){
    FragColor.a = 1;
    
    int x = int(floor(world_position_io.x * 2.0));
    int y = int(floor(world_position_io.y * 2.0));
    
    uint hash = mathHash(((x) & 0x3FFFu) << 17 | ((y) & 0x3FFFu) << 3 | (orientation_io & 3));
    uint index = lightingGetRead(hash);
    if(index == ~0u){
        FragColor.rgb = vec3(0,0,0);       
        return;
    }
    vec3 color_1 = vec3(pc.lightmap.data[index].luminance[0],pc.lightmap.data[index].luminance[1],pc.lightmap.data[index].luminance[2]);
    color_1 *= uv_io.y * uv_io.y;

    hash = mathHash(((x) & 0x3FFFu) << 17 | ((y) & 0x3FFFu) << 3 | (orientation_io >> 2 & 3));
    index = lightingGetRead(hash);
    if(index == ~0u){
        FragColor.rgb = vec3(0,0,0);       
        return;
    }
    vec3 color_2 = vec3(pc.lightmap.data[index].luminance[0],pc.lightmap.data[index].luminance[1],pc.lightmap.data[index].luminance[2]);
    color_2 *= uv_io.x * uv_io.x;

    if(uv_io.x < uv_io.y)
        FragColor.rgb = color_1 * color_io * 2.0;
    else
        FragColor.rgb = color_2 * color_io * 2.0;
} 
