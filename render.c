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

Vector2 renderTransform(Vector2 v,RenderTransformation t){
    v = renderAspectratioTransform(v);
    switch(t){
        case RENDER_LEFT_UPPER:{
            v.x -= 1;
            v.y += 1;
        } break;
        case RENDER_LEFT_UNDER:{
            v.x -= 1;
            v.y -= 1;
        } break;
        case RENDER_RIGHT_UNDER:{
            v.x += 1;
            v.y -= 1;
        } break;
    }
    return v;
}

void renderRectangle(Vector2 position,Vector2 size,Color color,RenderTransformation transformation){
    if(size.x < 0.001f || size.y < 0.001f)
        return;
    size = renderAspectratioTransform(size);
    position = renderTransform(position,transformation);

    if(g_settings.vulkan)
        vulkanRectangle(position,size,(float*)&color);
    else
        openglRectangle(position,size,(float*)&color);
}

void renderSquare(Vector2 position,float size,Color color,RenderTransformation transformation){
    renderRectangle(position,(Vector2){size,size},color,transformation);
}

void renderFrame(Vector2 position,Vector2 size,Color color,float thickness,RenderTransformation transformation){
    Vector2 size_transform = size;
    Vector2 thickness_transform = (Vector2){thickness,thickness};

    renderRectangle((Vector2){position.x,position.y - size_transform.y + thickness_transform.y},(Vector2){size.x,thickness},color,transformation);
    renderRectangle((Vector2){position.x - size_transform.x + thickness_transform.x,position.y},(Vector2){thickness,size.y},color,transformation);
    renderRectangle((Vector2){position.x,position.y + size_transform.y - thickness_transform.y},(Vector2){size.x,thickness},color,transformation);
    renderRectangle((Vector2){position.x + size_transform.x - thickness_transform.x,position.y},(Vector2){thickness,size.y},color,transformation);
}

void renderWall(Vector2 position,Vector2 size,Vector2 world_position,Vector2 world_size,int orientation,Color color){
    position = renderAspectratioTransform(position);
    vulkanRenderWall(position,renderAspectratioTransform(size),world_position,world_size,orientation,(void*)&color);
}

void renderCorner(Vector2 position,Vector2 size,Vector2 world_position,int orientation,Color color){
    position = renderAspectratioTransform(position);
    vulkanRenderCorner(position,renderAspectratioTransform(size),world_position,orientation,(void*)&color);
}

void renderFloor(Vector2 position,float size,Color* lighting,Vector2 world_position){
    position = renderAspectratioTransform(position);
    vulkanRenderFloor(position,renderAspectratioTransform((Vector2){size,size}),(float*)lighting,world_position);
}

void renderTileLow(Vector2 position,float size,Color* lighting,Vector2 world_position){
    position = renderAspectratioTransform(position);
    vulkanRenderTileLow(position,renderAspectratioTransform((Vector2){size,size}),(float*)lighting,world_position);
}

void renderChar(Vector2 position,char c,float scale,Color color,float thickness,RenderTransformation transformation){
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

        coord_transform[0].x += position.x;
        coord_transform[0].y += position.y;
        coord_transform[1].x += position.x;
        coord_transform[1].y += position.y;
 
        //coord_transform[0] = renderTransform(coord_transform[0],transformation);
        //coord_transform[1] = renderTransform(coord_transform[1],transformation);

        renderSegment(coord_transform[0],coord_transform[1],thickness * scale,color,transformation);
    }
}

void renderString(Vector2 position,String string,float scale,Color color,float thickness,RenderTransformation transformation){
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
            renderChar(c_pos,string_char,scale,color,thickness,transformation);
        }
        offset += g_vector_font[string_char].width;
    }
}

void renderValueBar(Vector2 position,Vector2 size,Color color,float value,RenderTransformation transformation){
    Vector2 offset = size;
    float thickness = offset.y / 3;
    renderFrame(position,size,(Color){0.2f,0.2f,0.2f},thickness / 2,transformation);
    offset.x -= thickness;
    offset.y -= thickness;
    size.x -= thickness;
    size.y -= thickness;
#if 1
    renderRectangle(
        (Vector2){position.x - offset.x * (1 - value),position.y},
        (Vector2){size.x * value,size.y},
        color,transformation
    );
#endif
    color.r *= 0.5f;
    color.g *= 0.5f;
    color.b *= 0.5f;
    renderRectangle(
        (Vector2){position.x + offset.x * value,position.y},
        (Vector2){size.x * (1 - value),size.y},
        color,transformation
    );
}

void renderSegment(Vector2 p1,Vector2 p2,float thickness,Color color,RenderTransformation transformation){
    p1 = renderTransform(p1,transformation);
    p2 = renderTransform(p2,transformation);
    if(g_settings.vulkan)
        vulkanSegment(p1,p2,thickness,(float*)&color);
    else
        openglSegment(p1,p2,thickness,(float*)&color);
}

void renderViewportSet(void){
    if(g_settings.vulkan)
        vulkanViewportSet();
    else
        openglViewportSet(g_surface.pixel_size.x,g_surface.pixel_size.y);
}
