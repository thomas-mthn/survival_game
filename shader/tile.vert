#version 450 core

layout (location = 0) in vec2 position;
layout (location = 1) in vec2 uv;
layout (location = 2) in vec3 color1;
layout (location = 3) in vec3 color2;
layout (location = 4) in vec3 color3;
layout (location = 5) in vec3 color4;
layout (location = 6) in int border;

layout (location = 0) out vec2 uv_io;
layout (location = 1) flat out vec3 color1_io;
layout (location = 2) flat out vec3 color2_io;
layout (location = 3) flat out vec3 color3_io;
layout (location = 4) flat out vec3 color4_io;
layout (location = 5) flat out int border_io;

void main(){
    gl_Position = vec4(position.x,position.y,0.0,1.0);
    uv_io = uv;
    border_io = border;
    color1_io = color1;
    color2_io = color2;
    color3_io = color3;
    color4_io = color4;
}
