#version 450 core
#extension GL_EXT_buffer_reference : require

layout (location = 0) out vec4 FragColor;

layout (location = 0) in vec2 uv_io;
layout (location = 1) flat in vec3 color1_io;
layout (location = 2) flat in vec3 color2_io;
layout (location = 3) flat in vec3 color3_io;
layout (location = 4) flat in vec3 color4_io;
layout (location = 5) flat in vec3 color5_io;
layout (location = 6) flat in vec3 color6_io;
layout (location = 7) flat in vec3 color7_io;
layout (location = 8) flat in vec3 color8_io;
layout (location = 9) flat in int border_io;
layout (location = 10) in vec2 world_position_io;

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
    vec3 color = vec3(0.0);
    vec2 center = uv_io;

    float influence_1 = sqrt(max(0.5 - uv_io.x,0) * 2);
    float influence_2 = sqrt(max(uv_io.x - 0.5,0) * 2);
    float influence_3 = sqrt(max(0.5 - uv_io.y,0) * 2);
    float influence_4 = sqrt(max(uv_io.y - 0.5,0) * 2);
    
    vec3 color_x1 = mix(color1_io,color3_io,uv_io.y) * influence_1;
    vec3 color_x2 = mix(color5_io,color7_io,uv_io.y) * influence_2;
    vec3 color_y1 = mix(color2_io,color6_io,uv_io.x) * influence_3;
    vec3 color_y2 = mix(color4_io,color8_io,uv_io.x) * influence_4;

    int x = int(floor(world_position_io.x * 2.0));
    int y = int(floor(world_position_io.y * 2.0));

    float fx = fract(world_position_io.x * 2.0);
    float fy = fract(world_position_io.y * 2.0);
    
    vec3 lumf[4];

    for(int j = 0;j < 4;j++){
        vec3 lum[4];
        for(int i = 0;i < 4;i++){
            uint hash = mathHash(((x + i / 2) & 0x3FFFu) << 17 | ((y + i % 2) & 0x3FFFu) << 3 | j);
            uint index = lightingGetRead(hash);
            if(index == ~0u){
                lum[i] = vec3(1,0,1);
            
                continue;
            }
            lum[i] = vec3(pc.lightmap.data[index].luminance[0],pc.lightmap.data[index].luminance[1],pc.lightmap.data[index].luminance[2]);
        }
        vec3 m1 = mix(lum[0],lum[1],fy);
        vec3 m2 = mix(lum[2],lum[3],fy);

        lumf[j] = mix(m1,m2,fx);
    }

    color_x1 = lumf[0] * influence_1;
    color_x2 = lumf[1] * influence_2;
    color_y1 = lumf[2] * influence_3;
    color_y2 = lumf[3] * influence_4;
    
    if(bool(border_io & 0x02)){
        if(bool(border_io & 0x08)){
            float str = ((1 - uv_io.x) + (1 - uv_io.y)) * 2;
            float m = (uv_io.x - uv_io.y) / str + 0.5;
            color = mix(color_x1,color_y1,m);
        }

        else if(bool(border_io & 0x04)){
            float str = ((1 - uv_io.x) + (uv_io.y)) * 2;
            float m = (uv_io.y - (1 - uv_io.x)) / str + 0.5;
            color = mix(color_x1,color_y2,m);
        }
        else{
            color = color_x1;
        }

    }
    else if(bool(border_io & 0x01)){
        if(bool(border_io & 0x08)){
            float str = (uv_io.x + (1 - uv_io.y)) * 2;
            float m = ((1 - uv_io.y) - uv_io.x) / str + 0.5;
            color = mix(color_x2,color_y1,m);
        }
        else if(bool(border_io & 0x04)){
            float str = ((uv_io.x) + (uv_io.y)) * 2;
            float m = ((1 - uv_io.x) - (1 - uv_io.y)) / str + 0.5;
            color = mix(color_x2,color_y2,m);
        }
        else{
            color = color_x2;
        }
    }
    else if(bool(border_io & 0x08)){
        color = color_y1;
    }
    else if(bool(border_io & 0x04)){
        color = color_y2;
    }
    else if(bool(border_io & 0x10)){
        if(uv_io.x > uv_io.y)
            color = color_y2;
        else
            color = color_x2;
    }
    else if(bool(border_io & 0x20)){
        if(uv_io.x > uv_io.y)
            color = color_x1;
        else
            color = color_y1;
    }
    else if(bool(border_io & 0x40)){
        if(1 - uv_io.x < uv_io.y)
            color = color_x1;
        else
            color = color_y2;
    }
    else if(bool(border_io & 0x80)){
        if(1 - uv_io.x < uv_io.y)
            color = color_y1;
        else
            color = color_x2;
    }
    
    FragColor = vec4(color.r,color.g,color.b,1.0f);
} 
