#version 450 core

layout (location = 0) out vec4 FragColor;

layout (location = 0) in vec2 uv_io;
layout (location = 1) flat in vec3 color1_io;
layout (location = 2) flat in vec3 color2_io;
layout (location = 3) flat in vec3 color3_io;
layout (location = 4) flat in vec3 color4_io;

void main(){
    vec3 m1 = mix(color1_io,color2_io,uv_io.y);
    vec3 m2 = mix(color3_io,color4_io,uv_io.y);
    vec3 color = mix(m1,m2,uv_io.x);
    if(uv_io.x < 0.05 || uv_io.x > 0.95 || uv_io.y < 0.05 || uv_io.y > 0.95)
        color *= 0.5;
    FragColor = vec4(color.r,color.g,color.b,1.0f);
} 
