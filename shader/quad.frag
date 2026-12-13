#version 450 core

layout (location = 0) out vec4 FragColor;

layout (location = 0) in vec3 color_io;

void main(){
    FragColor = vec4(color_io.r,color_io.g,color_io.b,1.0f);
}