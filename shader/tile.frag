#version 450 core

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

void main(){
    vec3 color = vec3(0.0);
    vec2 center = uv_io;
#if 1
    vec3 color_x1 = mix(color1_io,color3_io,uv_io.y) * sqrt(max(0.5 - uv_io.x,0));
    vec3 color_x2 = mix(color5_io,color7_io,uv_io.y) * sqrt(max(uv_io.x - 0.5,0));
    vec3 color_y1 = mix(color2_io,color6_io,uv_io.x) * sqrt(max(0.5 - uv_io.y,0));
    vec3 color_y2 = mix(color4_io,color8_io,uv_io.x) * sqrt(max(uv_io.y - 0.5,0));
#endif
    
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
            //color = vec3(m);
        }
#if 1
        else{
            color = color_x1;
        }
#endif
    }
#if 1
#if 1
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
#endif
    else if(bool(border_io & 0x08)){
        color = color_y1;
    }
    else if(bool(border_io & 0x04)){
        color = color_y2;
    }
    else if(bool(border_io & 0x10)){
#if 0
        float str = ((uv_io.x) + (uv_io.y)) * 2;
        float m = ((1 - uv_io.x) - (1 - uv_io.y)) / str + 0.5;
        color = mix(color4_io,color5_io,0.5);
        color = color1_io;
        //color = vec3(m);
#endif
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
#endif
    FragColor = vec4(color.r,color.g,color.b,1.0f);
} 
