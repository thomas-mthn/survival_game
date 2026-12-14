#include <X11/Xlib.h>

#include "opengl.h"
#include "library.h"
#include "main.h"
#include "storage.h"
#include "vector2.h"
#include "print.h"

structure(XVisualInfo){
    Visual *visual;
    VisualID visualid;
    int screen;
    int depth;
    int class;
    unsigned long red_mask;
    unsigned long green_mask;
    unsigned long blue_mask;
    int colormap_size;
    int bits_per_rgb;
};

#define GLX_X_RENDERABLE		0x8012
#define GLX_DRAWABLE_TYPE		0x8010
#define GLX_WINDOW_BIT			0x00000001
#define GLX_RENDER_TYPE			0x8011
#define GLX_RGBA_BIT			0x00000001
#define GLX_X_VISUAL_TYPE		0x22
#define GLX_TRUE_COLOR			0x8002
#define GLX_RED_SIZE		8
#define GLX_GREEN_SIZE		9
#define GLX_BLUE_SIZE		10
#define GLX_ALPHA_SIZE		11
#define GLX_DEPTH_SIZE		12
#define GLX_SAMPLES_ARB                   100001
#define GLX_DOUBLEBUFFER	5
#define GLX_CONTEXT_MAJOR_VERSION_ARB     0x2091
#define GLX_CONTEXT_MINOR_VERSION_ARB     0x2092
#define GLX_CONTEXT_PROFILE_MASK_ARB      0x9126
#define GLX_CONTEXT_CORE_PROFILE_BIT_ARB  0x00000001

#define GL_COLOR_BUFFER_BIT 16384

static funcptr_t (stdcall *openglGetProcAddress)(char* function_name);
static XVisualInfo* (*glxGetVisualFromFBConfig)(void* display,void* config);
static void (*glxDestroyContext)(void* display,void* context);
static void (*glxSwapBuffers)(void* display,size_t window);
static void* (*glxChooseFBConfig)(void* display,int screen,int* attribute_list,int* elements);
static void* (*glxCreateContextAttribsARB)(
    void* display,
    void* config,
    void* share_context,
    int direct,
    int* attribute_list
);
static int (*glxMakeCurrent)(void* display,size_t drawable,void* ctx);
static void** (*glxGetFBConfigs)(void* display,int screen,int* n_elements);
static int (*glxGetFBConfigAttrib)(void* display,void* config,int attribute,int* value);
static void (stdcall *glxSwapIntervalEXT)(void* display,size_t drawable,int interval);

#define GL_DYNAMIC_DRAW 0x88E8
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_VERTEX_SHADER 0x8B31

#define GL_ARRAY_BUFFER 0x8892

typedef enum{
	GL_POINTS,        
	GL_LINES,      
	GL_LINE_LOOP,     
	GL_LINE_STRIP,    
	GL_TRIANGLES,     
	GL_TRIANGLE_STRIP,
	GL_TRIANGLE_FAN,  
	GL_QUADS,         
	GL_QUAD_STRIP,
	GL_POLYGON,    
} DrawType;

typedef enum{
	GL_BYTE = 0x1400,
	GL_UNSIGNED_BYTE,
	GL_SHORT,
	GL_UNSIGNED_SHORT,
	GL_INT,
	GL_UNSIGNED_INT,
	GL_FLOAT,
	GL_2_BYTES,
	GL_3_BYTES,
	GL_4_BYTES,
	GL_DOUBLE,
	GL_HALF_FLOAT,
} DataType;

typedef enum{
    GL_SHADER_TYPE           = 0x8B4F,
    GL_DELETE_STATUS         = 0x8B80,
    GL_COMPILE_STATUS        = 0x8B81,
    GL_INFO_LOG_LENGTH       = 0x8B84,
    GL_SHADER_SOURCE_LENGTH  = 0x8B88,
} ShaderInfoType;

static void (stdcall *glViewport)(int x,int y,int width,int height);

static void (stdcall *glClear)(unsigned mask);
static void (stdcall *glClearColor)(float red,float green,float blue,float alpha);

static unsigned (stdcall *glCreateProgram)(void);
static unsigned (stdcall *glCreateShader)(unsigned shader);

static void (stdcall *glShaderSource)(unsigned shader,int count,char** string,int* length);
static void (stdcall *glCompileShader)(unsigned shader);
static void (stdcall *glAttachShader)(unsigned program,unsigned shader);
static void (stdcall *glDeleteShader)(unsigned shader); 
static void (stdcall *glLinkProgram)(unsigned program);
static void (stdcall *glUseProgram)(unsigned program);

static void (stdcall *glGetShaderiv)(unsigned shader,ShaderInfoType name,int* params);
static void (stdcall *glGetShaderInfoLog)(unsigned shader,int max_length,int* length,char* info_log);

static void (stdcall *glEnableVertexAttribArray)(unsigned index);
static void (stdcall *glVertexAttribPointer)(unsigned index,int size,unsigned type,unsigned char normalized,unsigned stride,void *pointer);
static void (stdcall *glVertexAttribIPointer)(unsigned index,int size,int type,int stride,void* pointer);

static void (stdcall *glBufferData)(unsigned target,unsigned size,void* data,unsigned usage);

static void (stdcall *glDrawArrays)(DrawType type,int first,int count);
static void (stdcall *glGenBuffers)(unsigned n,unsigned* buffers);
static void (stdcall *glBindBuffer)(unsigned target,unsigned buffer);

static void (stdcall *glGenVertexArrays)(int n,unsigned* arrays);

static void (stdcall *glBindVertexArray)(unsigned array);

structure(Vertex){
    Vector2 position;
    float color[3];
};

structure(VertexTile){
    Vector2 position;
    Vector2 uv;
    float color_1[3];
    float color_2[3];
    float color_3[3];
    float color_4[3];
    int border;
};

structure(ShaderProgram){
    unsigned id;
    unsigned vertex;
    unsigned fragment;
    unsigned vao;
};

static ShaderProgram program_quad;
static ShaderProgram program_tile;

static ShaderProgram shaderProgramCreate(String vertex_path,String fragment_path){
    unsigned program = glCreateProgram();
    unsigned vertex_shader = glCreateShader(GL_VERTEX_SHADER);
    unsigned fragment_shader = glCreateShader(GL_FRAGMENT_SHADER);

    vertex_path = stringConcat(&g_arena_frame,stringConcat(&g_arena_frame,(String)STRING_LITERAL("shader/"),vertex_path),(String)STRING_LITERAL(".vert\0"));
    fragment_path = stringConcat(&g_arena_frame,stringConcat(&g_arena_frame,(String)STRING_LITERAL("shader/"),fragment_path),(String)STRING_LITERAL(".frag\0"));
    
    FileContent vertex   = storageFileRead(&g_arena_frame,vertex_path.data);
    FileContent fragment = storageFileRead(&g_arena_frame,fragment_path.data);
    
    glShaderSource(vertex_shader,1,(void*)&vertex.content,(int*)&vertex.size);
    glShaderSource(fragment_shader,1,(void*)&fragment.content,(int*)&fragment.size);
    
    glCompileShader(vertex_shader);
	glCompileShader(fragment_shader);

    int status;
    
    glGetShaderiv(vertex_shader,GL_COMPILE_STATUS,&status);
    if(!status){
        String log = {.size = 512,.data = memoryArenaAllocate(&g_arena_frame,512)}; 
        glGetShaderInfoLog(vertex_shader,512,0,log.data);
        print((String)STRING_LITERAL("shader compilation failed:\n\n"));
        printNL(vertex_path);
        print(log);
    }

    glGetShaderiv(fragment_shader,GL_COMPILE_STATUS,&status);
    if(!status){
        String log = {.size = 512,.data = memoryArenaAllocate(&g_arena_frame,512)}; 
        glGetShaderInfoLog(fragment_shader,512,0,log.data);
        print((String)STRING_LITERAL("shader compilation failed:\n\n"));
        printNL(fragment_path);
        print(log);
    }
    
    glAttachShader(program,vertex_shader);
	glAttachShader(program,fragment_shader);
	glLinkProgram(program);
	glUseProgram(program);

    return (ShaderProgram){.fragment = fragment_shader,.vertex = vertex_shader,.id = program};
}

void openglInit(void){
    void* gl_lib = libraryLoad("libGL.so.1");
    struct{
        char* name;
        funcptr_t* fn_ptr;
    } functions[] = {
        {.name = "glXGetProcAddress",.fn_ptr = (funcptr_t*)&openglGetProcAddress},
        {.name = "glXMakeCurrent",.fn_ptr = (funcptr_t*)&glxMakeCurrent},
        {.name = "glXChooseFBConfig",.fn_ptr = (funcptr_t*)&glxChooseFBConfig},
        {.name = "glXSwapBuffers",.fn_ptr = (funcptr_t*)&glxSwapBuffers},
        {.name = "glXDestroyContext",.fn_ptr = (funcptr_t*)&glxDestroyContext},
        {.name = "glXGetVisualFromFBConfig",.fn_ptr = (funcptr_t*)&glxGetVisualFromFBConfig},
        {.name = "glXGetFBConfigs",.fn_ptr = (funcptr_t*)&glxGetFBConfigs},
        {.name = "glXGetFBConfigAttrib",.fn_ptr = (funcptr_t*)&glxGetFBConfigAttrib},
        {.name = "glXCreateContextAttribsARB",.fn_ptr = (funcptr_t*)&glxCreateContextAttribsARB},
        {.name = "glXSwapIntervalEXT",.fn_ptr = (funcptr_t*)&glxSwapIntervalEXT},

        {.name = "glViewport",.fn_ptr = (funcptr_t*)&glViewport},

        {.name = "glClear",.fn_ptr = (funcptr_t*)&glClear},
        {.name = "glClearColor",.fn_ptr = (funcptr_t*)&glClearColor},
        {.name = "glDrawArrays",.fn_ptr = (funcptr_t*)&glDrawArrays},

        {.name = "glCreateProgram",.fn_ptr = (funcptr_t*)&glCreateProgram},
        {.name = "glCreateShader",.fn_ptr = (funcptr_t*)&glCreateShader},
        {.name = "glBufferData",.fn_ptr = (funcptr_t*)&glBufferData},

        {.name = "glShaderSource",.fn_ptr = (funcptr_t*)&glShaderSource},
        {.name = "glCompileShader",.fn_ptr = (funcptr_t*)&glCompileShader},
        {.name = "glAttachShader",.fn_ptr = (funcptr_t*)&glAttachShader},
        {.name = "glDeleteShader",.fn_ptr = (funcptr_t*)&glDeleteShader},
        {.name = "glLinkProgram",.fn_ptr = (funcptr_t*)&glLinkProgram},
        {.name = "glUseProgram",.fn_ptr = (funcptr_t*)&glUseProgram},

        {.name = "glGetShaderiv",.fn_ptr = (funcptr_t*)&glGetShaderiv},
        {.name = "glGetShaderInfoLog",.fn_ptr = (funcptr_t*)&glGetShaderInfoLog},
        
        {.name = "glEnableVertexAttribArray",.fn_ptr = (funcptr_t*)&glEnableVertexAttribArray},
        {.name = "glVertexAttribPointer",.fn_ptr = (funcptr_t*)&glVertexAttribPointer},
        {.name = "glVertexAttribIPointer",.fn_ptr = (funcptr_t*)&glVertexAttribIPointer},

        {.name = "glGenBuffers",.fn_ptr = (funcptr_t*)&glGenBuffers},
        {.name = "glBindBuffer",.fn_ptr = (funcptr_t*)&glBindBuffer},

        {.name = "glGenVertexArrays",.fn_ptr = (funcptr_t*)&glGenVertexArrays},
        {.name = "glBindVertexArray",.fn_ptr = (funcptr_t*)&glBindVertexArray},
    };
    for(int i = countof(functions);i--;){
        *functions[i].fn_ptr = libraryFunctionLoad(gl_lib,functions[i].name);
        if(!*functions[i].fn_ptr){
            PRINT_LITERAL("opengl failed to load");
            libraryUnload(gl_lib);
            gl_lib = 0;
            return;
        }
    }
    
    int context_attributes[] = {
        GLX_SAMPLES_ARB,1,
        GLX_X_RENDERABLE,true,
        GLX_DRAWABLE_TYPE,GLX_WINDOW_BIT,
        GLX_DOUBLEBUFFER,true,
        0
    };
    int gl_context_attribute[] = {
        GLX_CONTEXT_MAJOR_VERSION_ARB,3,
        GLX_CONTEXT_MINOR_VERSION_ARB,3,
        0
    };
    int fbcount;
    void** fb_configs = glxChooseFBConfig(g_surface.display,g_surface.screen,context_attributes,&fbcount);
    void* fb_config = fb_configs[0];
    
    XVisualInfo* vi = glxGetVisualFromFBConfig(g_surface.display,fb_config);
    XSetWindowAttributes swa = {0};

    swa.colormap = XCreateColormap(
        g_surface.display,
        RootWindow(g_surface.display,g_surface.screen),
        vi->visual,
        AllocNone
    );
    swa.event_mask = ExposureMask | KeyPressMask | StructureNotifyMask | ButtonPressMask;
#define WINDOW_SIZE 1024
    g_surface.window = XCreateWindow(
        g_surface.display,
        RootWindow(g_surface.display,g_surface.screen),
        10,10,           
        WINDOW_SIZE,WINDOW_SIZE,
        0,
        vi->depth,
        InputOutput,
        vi->visual,
        CWColormap | CWEventMask,
        &swa
    );
    g_surface.pixel_size = (Vector2i){WINDOW_SIZE,WINDOW_SIZE};
    XStoreName(g_surface.display,g_surface.window,"survival game");
    XSelectInput(g_surface.display,g_surface.window,ExposureMask | KeyPressMask | PointerMotionMask | ButtonPressMask | ButtonReleaseMask | StructureNotifyMask);
    XMapWindow(g_surface.display,g_surface.window);
    XFlush(g_surface.display);
    void* gl_context = glxCreateContextAttribsARB(g_surface.display,fb_config,0,true,gl_context_attribute);
    glxMakeCurrent(g_surface.display,g_surface.window,gl_context);
    openglVerticalSync();
    
    unsigned VBO;
    glGenBuffers(1,&VBO);
    glBindBuffer(GL_ARRAY_BUFFER,VBO);

    unsigned vao;
    glGenVertexArrays(1,&vao);
    glBindVertexArray(vao);

    program_quad = shaderProgramCreate((String)STRING_LITERAL("quad"),(String)STRING_LITERAL("quad"));
    program_quad.vao = vao;
    
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);

    glVertexAttribPointer(0,2,GL_FLOAT,0,sizeof(Vertex),(void*)offsetof(Vertex,position));
	glVertexAttribPointer(1,3,GL_FLOAT,0,sizeof(Vertex),(void*)offsetof(Vertex,color));

    glGenVertexArrays(1,&vao);
    glBindVertexArray(vao);
    
    program_tile = shaderProgramCreate((String)STRING_LITERAL("tile"),(String)STRING_LITERAL("tile"));
    program_tile.vao = vao;
    
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(2);
    glEnableVertexAttribArray(3);
    glEnableVertexAttribArray(4);
    glEnableVertexAttribArray(5);
    glEnableVertexAttribArray(6);

    glVertexAttribPointer(0,2,GL_FLOAT,0,sizeof(VertexTile),(void*)offsetof(VertexTile,position));
    glVertexAttribPointer(1,2,GL_FLOAT,0,sizeof(VertexTile),(void*)offsetof(VertexTile,uv));
	glVertexAttribPointer(2,3,GL_FLOAT,0,sizeof(VertexTile),(void*)offsetof(VertexTile,color_1));
    glVertexAttribPointer(3,3,GL_FLOAT,0,sizeof(VertexTile),(void*)offsetof(VertexTile,color_2));
    glVertexAttribPointer(4,3,GL_FLOAT,0,sizeof(VertexTile),(void*)offsetof(VertexTile,color_3));
    glVertexAttribPointer(5,3,GL_FLOAT,0,sizeof(VertexTile),(void*)offsetof(VertexTile,color_4));
    glVertexAttribIPointer(6,1,GL_INT,sizeof(VertexTile),(void*)offsetof(VertexTile,border));

    glBindVertexArray(program_quad.vao);
    glUseProgram(program_quad.id);
}

void openglViewportSet(int width,int height){
    if(g_settings.vulkan)
        return;
    glViewport(0,0,width,height);
}

static char vertex_buffer[0x1000];
static char* vertex_pointer = vertex_buffer;
static int vertex_counter;

static bool v_is_tile;

static void drawCall(void){
    glBufferData(GL_ARRAY_BUFFER,(int)(vertex_pointer - vertex_buffer),vertex_buffer,GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES,0,vertex_counter);
    vertex_pointer = vertex_buffer;
    vertex_counter = 0;
}

static void tileDraw(VertexTile* vertices){
    if(!v_is_tile){
        drawCall();
        v_is_tile = true;
        glUseProgram(program_tile.id);
        glBindVertexArray(program_tile.vao);
    }
    memoryCopy(vertex_pointer,vertices,sizeof(*vertices) * 6);
    vertex_pointer += sizeof(*vertices) * 6;
    vertex_counter += 6;
    if(vertex_pointer > vertex_buffer + countof(vertex_buffer) - sizeof(*vertices) * 6)
        drawCall();
}

static void quadDraw(Vertex* vertices){
    if(v_is_tile){
        drawCall();
        v_is_tile = false;
        glUseProgram(program_quad.id);
        glBindVertexArray(program_quad.vao);
    }
    memoryCopy(vertex_pointer,vertices,sizeof(*vertices) * 6);
    vertex_pointer += sizeof(*vertices) * 6;
    vertex_counter += 6;
    if(vertex_pointer > vertex_buffer + countof(vertex_buffer) - sizeof(*vertices) * 6)
        drawCall();
}

void openglVerticalSync(void){
    glxSwapIntervalEXT(g_surface.display,g_surface.window,g_settings.vsync);
}

void openglSwapBuffers(void){
    drawCall();
    glxSwapBuffers(g_surface.display,g_surface.window);
    glClear(GL_COLOR_BUFFER_BIT);
}

void openglRectangleDraw(Vector2 position,Vector2 size,float* color){
    if(g_settings.vulkan)
        return;
    Vertex vertices[] = {
        {position.x - size.x,position.y - size.y,color[0],color[1],color[2]},
        {position.x - size.x,position.y + size.y,color[0],color[1],color[2]},
        {position.x + size.x,position.y - size.y,color[0],color[1],color[2]},
        {position.x + size.x,position.y + size.y,color[0],color[1],color[2]},
        {position.x - size.x,position.y + size.y,color[0],color[1],color[2]},
        {position.x + size.x,position.y - size.y,color[0],color[1],color[2]},
    };
    quadDraw(vertices);
}

void openglRectangleLightingDraw(Vector2 position,Vector2 size,float* color,int border){
    if(g_settings.vulkan)
        return;
    int indices[] = {0,1,2,3,1,2};
    VertexTile vertices[countof(indices)];
    float positions[][2] = {
        {position.x - size.x,position.y - size.y},
        {position.x - size.x,position.y + size.y},
        {position.x + size.x,position.y - size.y},
        {position.x + size.x,position.y + size.y},
    };
    float uv[][2] = {
        {0,0},
        {0,1},
        {1,0},
        {1,1},
    };
    for(int i = countof(indices);i--;){
        vertices[i] = (VertexTile){
            .border = border,
            .position = {positions[indices[i]][0],positions[indices[i]][1]},
            .uv = {uv[indices[i]][0],uv[indices[i]][1]},
            .color_1 = {color[0],color[1],color[2]},
            .color_2 = {color[3],color[4],color[5]},
            .color_3 = {color[6],color[7],color[8]},
            .color_4 = {color[9],color[10],color[11]},
        };
    }
    tileDraw(vertices);
}

void openglSegmentDraw(Vector2 p1,Vector2 p2,float thickness,float* color){
    if(g_settings.vulkan)
        return;
    Vector2 direction = vector2Direction(p1,p2);
        
    Vector2 quad[] = {
        vector2Add(p1,vector2MulS(vector2Rotate(direction,1.0f / 8 * 3),thickness)),
        vector2Add(p1,vector2MulS(vector2Rotate(direction,1.0f / 8 * 5),thickness)),
        vector2Add(p2,vector2MulS(vector2Rotate(direction,1.0f / 8 * 7),thickness)),
        vector2Add(p2,vector2MulS(vector2Rotate(direction,1.0f / 8 * 1),thickness)),
    };
    Vertex vertices[6];
    int indices[] = {0,1,2,2,3,0};
    for(int i = countof(vertices);i--;){
        vertices[i] = (Vertex){
            .position = {quad[indices[i]].x,quad[indices[i]].y},
            .color = {color[0],color[1],color[2]},
        };
    }
    quadDraw(vertices);
}
