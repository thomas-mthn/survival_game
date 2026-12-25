#version 450 core

layout (location = 0) in vec2 position;
layout (location = 1) in vec2 uv;
layout (location = 2) in vec3 color;
layout (location = 3) in vec2 world_position;
layout (location = 4) in int orientation;

layout (location = 0) out vec2 uv_io;
layout (location = 1) flat out vec3 color_io;
layout (location = 2) out vec2 world_position_io;
layout (location = 3) flat out int orientation_io;

void main(){
    gl_Position = vec4(position.x,position.y,0.0,1.0);
    uv_io = uv;
    color_io = color;
    world_position_io = world_position;
    orientation_io = orientation;
}
