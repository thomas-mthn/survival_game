#version 450 core

layout (location = 0) in vec2 position;
layout (location = 1) in vec3 color;

layout (location = 0) out vec3 color_io;

void main(){
    gl_Position = vec4(position.x,position.y,0.0,1.0);
    color_io = color;
}