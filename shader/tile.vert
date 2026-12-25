#version 450 core

layout (location = 0) in vec2 position;
layout (location = 1) in vec2 uv;

layout (location = 2) in vec3 color1;
layout (location = 3) in vec3 color2;
layout (location = 4) in vec3 color3;
layout (location = 5) in vec3 color4;
layout (location = 6) in vec3 color5;
layout (location = 7) in vec3 color6;
layout (location = 8) in vec3 color7;
layout (location = 9) in vec3 color8;

layout (location = 10) in int border;
layout (location = 11) in vec2 world_position;

layout (location = 0) out vec2 uv_io;

layout (location = 1) flat out vec3 color1_io;
layout (location = 2) flat out vec3 color2_io;
layout (location = 3) flat out vec3 color3_io;
layout (location = 4) flat out vec3 color4_io;
layout (location = 5) flat out vec3 color5_io;
layout (location = 6) flat out vec3 color6_io;
layout (location = 7) flat out vec3 color7_io;
layout (location = 8) flat out vec3 color8_io;

layout (location = 9) flat out int border_io;
layout (location = 10) out vec2 world_position_io;

void main(){
    gl_Position = vec4(position.x,position.y,0.0,1.0);
    uv_io = uv;
    border_io = border;
    color1_io = color1;
    color2_io = color2;
    color3_io = color3;
    color4_io = color4;
    color5_io = color5;
    color6_io = color6;
    color7_io = color7;
    color8_io = color8;
    world_position_io = world_position;
}
