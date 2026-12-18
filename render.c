#include "render.h"
#include "opengl.h"
#include "vulkan.h"
#include "font.h"
#include "main.h"

Vector2 renderAspectratioTransform(Vector2 v){
    float w = g_surface.pixel_size.x;
    float h = g_surface.pixel_size.y;
    if(w > h)
        v.x *= h / w;
    else
        v.y *= w / h;
    return v;
}

Vector2 renderAspectratioReTransform(Vector2 v){
    float w = g_surface.pixel_size.x;
    float h = g_surface.pixel_size.y;
    if(w > h)
        v.x *= w / h;
    else
        v.y *= h / w;
    return v;
}

Vector2 guiTransform(Vector2 v){
    v = renderAspectratioTransform(v);

    v.x -= 1;
    v.y -= 1;
    return v;
}

void renderFrame(Vector2 position,Vector2 size,Color color,float thickness){
    Vector2 size_transform = renderAspectratioTransform(size);
    Vector2 thickness_transform = renderAspectratioTransform((Vector2){thickness,thickness});
    renderRectangle((Vector2){position.x,position.y - size_transform.y + thickness_transform.y},(Vector2){size.x,thickness},color);
    renderRectangle((Vector2){position.x - size_transform.x + thickness_transform.x,position.y},(Vector2){thickness,size.y},color);
    renderRectangle((Vector2){position.x,position.y + size_transform.y - thickness_transform.y},(Vector2){size.x,thickness},color);
    renderRectangle((Vector2){position.x + size_transform.x - thickness_transform.x,position.y},(Vector2){thickness,size.y},color);
}

void renderSquare(Vector2 position,float size,Color color){
    renderRectangle(position,(Vector2){size,size},color);
}

void renderRectangle(Vector2 position,Vector2 size,Color color){
    if(size.x < 0.001f || size.y < 0.001f)
        return;
    if(g_settings.vulkan)
        vulkanRectangleDraw(position,renderAspectratioTransform(size),(float*)&color);
    else
        openglRectangleDraw(position,renderAspectratioTransform(size),(float*)&color);
}

void renderTile(Vector2 position,float size,Color* lighting,BorderFlags border){
    if(g_settings.vulkan)
        vulkanRectangleLightingDraw(position,renderAspectratioTransform((Vector2){size,size}),(float*)lighting,border);
    else
        openglRectangleLightingDraw(position,renderAspectratioTransform((Vector2){size,size}),(float*)lighting,border);
}

void renderChar(Vector2 position,char c,float scale,Color color,float thickness){
    FontChar* font_char = g_vector_font + c;
    
    for(int i = 0;font_char->position[i][0];i++){
        uint8* coords = font_char->position[i];
        Vector2 coord_transform[] = {
            {
                ((float)coords[1] / 0x100 - 0.5f) * scale,
                -((float)coords[0] / 0x100 - 0.5f) * scale,
            },
            {
                ((float)coords[3] / 0x100 - 0.5f) * scale,
                -((float)coords[2] / 0x100 - 0.5f) * scale
            }
        };
        coord_transform[0] = renderAspectratioTransform(coord_transform[0]);
        coord_transform[1] = renderAspectratioTransform(coord_transform[1]);
        coord_transform[0].x += position.x;
        coord_transform[0].y += position.y;
        coord_transform[1].x += position.x;
        coord_transform[1].y += position.y;
        renderSegment(coord_transform[0],coord_transform[1],thickness * scale,color);
    }
}

void renderString(Vector2 position,String string,float scale,Color color,float thickness){
    float down_offset = 0;
    float offset = 0;
    Vector2 f_scale = {scale,scale};
    for(int j = 0;j < string.size;j++){
        char string_char = string.data[j];
        if(string_char == '\n'){
            down_offset += 1;
            offset = 0;
        }
        else{
            Vector2 c_pos = {position.x + offset * f_scale.x,position.y + down_offset * f_scale.y};
            renderChar(c_pos,string_char,scale,color,thickness);
        }
        offset += g_vector_font[string_char].width / g_surface.aspect_ratio.x;
    }
}

void renderValueBar(Vector2 position,Vector2 size,Color color,float value){
    Vector2 offset = renderAspectratioTransform(size);
    float thickness = offset.y / 3;
    renderFrame(position,size,(Color){0.2f,0.2f,0.2f},thickness / 2);
    offset.x -= thickness;
    offset.y -= thickness;
    size.x -= thickness;
    size.y -= thickness;
    renderRectangle(
        (Vector2){position.x - offset.x * (1 - value),position.y},
        (Vector2){size.x * value,size.y},
        color
    );
    color.r *= 0.5f;
    color.g *= 0.5f;
    color.b *= 0.5f;
    renderRectangle(
        (Vector2){position.x + offset.x * value,position.y},
        (Vector2){size.x * (1 - value),size.y},
        color
    );
}

void renderSegment(Vector2 p1,Vector2 p2,float thickness,Color color){
    if(g_settings.vulkan)
        vulkanSegmentDraw(p1,p2,thickness,(float*)&color);
    else
        openglSegmentDraw(p1,p2,thickness,(float*)&color);
}

void guiRectangle(Vector2 position,Vector2 size,Color color){
    position = renderAspectratioTransform(position);
    size = renderAspectratioTransform(size);

    position.x -= 1;
    position.y -= 1;

    if(g_settings.vulkan)
        vulkanRectangleDraw(position,size,(float*)&color);
    else
        openglRectangleDraw(position,size,(float*)&color);
        
    renderRectangle(position,size,color);
}

void guiSquare(Vector2 position,float size,Color color){
    guiRectangle(position,(Vector2){size,size},color);
}

void guiFrame(Vector2 position,Vector2 size,Color color,float thickness){
    guiRectangle((Vector2){position.x,position.y - size.y + thickness},(Vector2){size.x,thickness},color);
    guiRectangle((Vector2){position.x - size.x + thickness,position.y},(Vector2){thickness,size.y},color);
    guiRectangle((Vector2){position.x,position.y + size.y - thickness},(Vector2){size.x,thickness},color);
    guiRectangle((Vector2){position.x + size.x - thickness,position.y},(Vector2){thickness,size.y},color);
}

void guiValueBar(Vector2 position,Vector2 size,Color color,float value){
    Vector2 offset = renderAspectratioTransform(size);
    float thickness = offset.y / 3;
    guiFrame(position,size,(Color){0.2f,0.2f,0.2f},thickness / 2);
    offset.x -= thickness;
    offset.y -= thickness;
    size.x -= thickness;
    size.y -= thickness;
    guiRectangle(
        (Vector2){position.x - offset.x * (1 - value),position.y},
        (Vector2){size.x * value,size.y},
        color
    );
    color.r *= 0.5f;
    color.g *= 0.5f;
    color.b *= 0.5f;
    guiRectangle(
        (Vector2){position.x + offset.x * value,position.y},
        (Vector2){size.x * (1 - value),size.y},
        color
    );
}

void guiChar(Vector2 position,char c,float scale,Color color,float thickness){
    FontChar* font_char = g_vector_font + c;
    
    for(int i = 0;font_char->position[i][0];i++){
        uint8* coords = font_char->position[i];
        Vector2 coord_transform[] = {
            {
                ((float)coords[1] / 0x100 - 0.5f) * scale + position.x,
                -((float)coords[0] / 0x100 - 0.5f) * scale + position.y,
            },
            {
                ((float)coords[3] / 0x100 - 0.5f) * scale + position.x,
                -((float)coords[2] / 0x100 - 0.5f) * scale + position.y
            }
        };
        coord_transform[0] = renderAspectratioTransform(coord_transform[0]);
        coord_transform[1] = renderAspectratioTransform(coord_transform[1]);

        coord_transform[0].x -= 1;
        coord_transform[0].y -= 1;
        coord_transform[1].x -= 1;
        coord_transform[1].y -= 1;
        
        renderSegment(coord_transform[0],coord_transform[1],thickness * scale,color);
    }
}

void guiString(Vector2 position,String string,float scale,Color color,float thickness){
    float down_offset = 0;
    float offset = 0;
    Vector2 f_scale = {scale,scale};
    for(int j = 0;j < string.size;j++){
        char string_char = string.data[j];
        if(string_char == '\n'){
            down_offset += 1;
            offset = 0;
        }
        else{
            Vector2 c_pos = {position.x + offset * f_scale.x,position.y + down_offset * f_scale.y};
            guiChar(c_pos,string_char,scale,color,thickness);
        }
        offset += g_vector_font[string_char].width;
    }
}

void renderViewportSet(void){
    if(g_settings.vulkan)
        vulkanViewportSet();
    else
        openglViewportSet(g_surface.pixel_size.x,g_surface.pixel_size.y);
}
