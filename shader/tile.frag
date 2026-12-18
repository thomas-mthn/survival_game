#version 450 core

layout (location = 0) out vec4 FragColor;

layout (location = 0) in vec2 uv_io;
layout (location = 1) flat in vec3 color1_io;
layout (location = 2) flat in vec3 color2_io;
layout (location = 3) flat in vec3 color3_io;
layout (location = 4) flat in vec3 color4_io;
layout (location = 5) flat in int border_io;

void main(){
    vec3 m1 = mix(color1_io,color2_io,uv_io.y);
    vec3 m2 = mix(color3_io,color4_io,uv_io.y);
    vec3 color = mix(m1,m2,uv_io.x);
    if((border_io & 0x0B) == 1 && uv_io.x < 0.5f && uv_io.y < 0.5f){
        float v = max(uv_io.x * 2,uv_io.y * 2);
        color *= 2 - sqrt(v);
    }
    if(bool(border_io & 0x02) && uv_io.x < 0.5f){
        float v = uv_io.x * 2;
        color *= 2 - sqrt(v);
    }
    if((border_io & 0x16) == 4 && uv_io.x < 0.5f && uv_io.y > 0.5f){
        float v = max(uv_io.x * 2,(1 - uv_io.y) * 2);
        color *= 2 - sqrt(v);
    }
    if(bool(border_io & 0x08) && uv_io.y < 0.5f){
        float v = uv_io.y * 2;
        color *= 2 - sqrt(v);
    }
    if(bool(border_io & 0x10) && uv_io.y > 0.5f){
        float v = (1 - uv_io.y) * 2;
        color *= 2 - sqrt(v);
    }
    if((border_io & 0x68) == 0x20 && uv_io.x > 0.5f && uv_io.y < 0.5f){
        float v = max(uv_io.y * 2,(1 - uv_io.x) * 2);
        color *= 2 - sqrt(v);
    }
    if(bool(border_io & 0x40) && uv_io.x > 0.5f){
        float v = (1 - uv_io.x) * 2;
        color *= 2 - sqrt(v);
    }
    if((border_io & 0xD0) == 0x80 && uv_io.x > 0.5f && uv_io.y > 0.5f){
        float v = max((1 - uv_io.x) * 2,(1 - uv_io.y) * 2);
        color *= 2 - sqrt(v);
    }
    FragColor = vec4(color.r,color.g,color.b,1.0f);
} 
