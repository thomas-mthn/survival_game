#version 450 core
#extension GL_EXT_buffer_reference : require

layout (location = 0) out vec4 FragColor;

layout (location = 0) in vec2 uv_io;
layout (location = 1) flat in vec3 color_io;
layout (location = 2) in vec2 world_position_io;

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
    int x = int(floor(world_position_io.x * 2.0));
    int y = int(floor(world_position_io.y * 2.0));

    float fx = fract(world_position_io.x * 2.0);
    float fy = fract(world_position_io.y * 2.0);

    vec3 lum[4];

    for(int i = 0;i < 4;i++){
        uint hash = mathHash((x + i / 2 & 0xFFFFu) << 16 | (y + i % 2 & 0xFFFFu) | 0x80000000);
        uint index = lightingGetRead(hash);
        if(index == ~0u){
            lum[i] = vec3(1,0,1);
            continue;
        }
        lum[i] = vec3(pc.lightmap.data[index].luminance[0],pc.lightmap.data[index].luminance[1],pc.lightmap.data[index].luminance[2]);
    }
    
    FragColor = vec4(0,0,0,1);

    vec3 m1 = mix(lum[0],lum[1],fy);
    vec3 m2 = mix(lum[2],lum[3],fy);

    FragColor.rgb = mix(m1,m2,fx) * color_io;

    if(uv_io.x < 0.05 || uv_io.x > 0.95 || uv_io.y < 0.05 || uv_io.y > 0.95)
        FragColor.rgb *= 0.5;
}