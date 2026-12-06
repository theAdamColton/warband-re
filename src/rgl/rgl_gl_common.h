// Shared declarations for the reconstructed rgl OpenGL graphics classes:
// GLEW procedure pointers, OpenGL entry points, engine helper functions and the
// global objects those functions reference. Everything here is only declared;
// the definitions live in the target (GL via its PLT, the rest in other units).

#ifndef WBRE_RGL_GL_COMMON_H
#define WBRE_RGL_GL_COMMON_H

#include <cstdarg>
#include <pthread.h>
#include <vector>

#include "../../include/rgl_window_manager.h"
#include "rgl_string.h"

class rglGraphics_context;
class rglOpenGL_effect;

// GLEW installs the real GL entry points into these procedure pointers; the
// rgl code calls through them. Declared as function pointers so that a call
// lowers to the same indirect call the original emits.
extern void (*__glewGetShaderiv)(unsigned int, unsigned int, int *);
extern void (*__glewGetProgramiv)(unsigned int, unsigned int, int *);
extern void (*__glewGetShaderInfoLog)(unsigned int, int, int *, char *);
extern void (*__glewGetProgramInfoLog)(unsigned int, int, int *, char *);
extern int (*__glewGetAttribLocation)(unsigned int, const char *);
extern void (*__glewBindBuffer)(unsigned int, unsigned int);
extern void (*__glewBufferData)(unsigned int, int, const void *, unsigned int);
extern void (*__glewGenBuffers)(int, unsigned int *);
extern void (*__glewGenFramebuffers)(int, unsigned int *);
extern void (*__glewGenRenderbuffers)(int, unsigned int *);
extern void (*__glewBindRenderbuffer)(unsigned int, unsigned int);
extern void (*__glewRenderbufferStorage)(unsigned int, unsigned int, int, int);
extern void (*__glewBlendEquation)(unsigned int);
extern void (*__glewBlendFunc)(unsigned int, unsigned int);
extern void (*__glewBindFramebuffer)(unsigned int, unsigned int);
extern void (*__glewFramebufferTexture2D)(unsigned int, unsigned int, unsigned int, unsigned int, int);
extern void (*__glewFramebufferRenderbuffer)(unsigned int, unsigned int, unsigned int, unsigned int);

// Direct OpenGL entry points (linked from libGL through the target's PLT).
extern "C"
{
    void glScissor(unsigned int x, unsigned int y, unsigned int w, unsigned int h);
    void glEnable(unsigned int cap);
    void glDisable(unsigned int cap);
    void glDrawArrays(unsigned int mode, int first, int count);
    void glViewport(int x, int y, int w, int h);
    void glClearColor(float red, float green, float blue, float alpha);
    void glDepthMask(unsigned char flag);
    void glClear(unsigned int mask);
    void glGetIntegerv(unsigned int pname, int *params);
    void glGetFloatv(unsigned int pname, float *params);
    void glBlendFunc(unsigned int sfactor, unsigned int dfactor);
    void glTexEnvi(unsigned int target, unsigned int pname, int params);
    void glDeleteTextures(unsigned int n, const unsigned int *);
    void glDeleteBuffers(unsigned int n, const unsigned int *);
    void glDeleteRenderbuffers(unsigned int n, const unsigned int *);
    void glDeleteShader(unsigned int shader);
    void glDeleteProgram(unsigned int program);
}

// SDL types and entry points used by the GL context bring-up.
struct SDL_Window;
typedef void *SDL_GLContext;
struct SDL_Rect
{
    int x;
    int y;
    int w;
    int h;
};

// GLEW entry points used by the GL context bring-up.
extern int glewInit();
extern const char *glewGetErrorString(int);
extern "C" unsigned char glewExperimental;

extern SDL_Window *main_window;
extern SDL_GLContext main_context;

extern "C"
{
    int SDL_Init(unsigned int flags);
    const char *SDL_GetError();
    int SDL_GetDisplayBounds(int display_index, SDL_Rect *rect);
    SDL_Window *SDL_CreateWindow(const char *title, int x, int y, int w, int h, unsigned int flags);
    SDL_GLContext SDL_GL_CreateContext(SDL_Window *window);
    int SDL_GL_MakeCurrent(SDL_Window *window, SDL_GLContext context);
    int SDL_GL_SetAttribute(int attr, int value);
    int SDL_GL_SetSwapInterval(int interval);
    void SDL_GL_SwapWindow(SDL_Window *window);
}

// Case-insensitive fopen (engine wrapper).
_IO_FILE *fcaseopen(const char *name, const char *mode);

// Engine diagnostics.
void rgl_warning(const char *fmt, ...);
void rgl_post_warning_line(const char *fmt, ...);
void rgl_wait_for_all_textures(int max_waits);
void rgl_error(const char *fmt, ...);
void failedAssert(const char *file, unsigned int line, const char *msg);

// Threading: rgl_get_thread_id is defined in rgl_thread.cpp; main_thread_id is
// the id captured at startup and wait_directx_operations drains the queued
// directx_calls on the main thread. cleanup() compares the current id to the
// main one before proceeding.
unsigned int rgl_get_thread_id();
extern unsigned int main_thread_id;
void wait_directx_operations();

// The engine's own config singleton (use_ondemand_textures and friends).
class rglConfig
{
  public:
    bool use_ondemand_textures() const;
    bool get_use_vertex_shaders();
    void read(_IO_FILE *f);
    void write(_IO_FILE *f);
    void process_item(rglString &key, rglString &value);

    void set_default_variables()
    {
        m_at_0xa4 = 1;
        m_at_0xb4 = 0;
        m_0xac = 1;
        m_at_0xb0 = 1;
        m_at_0xb8 = 0x3c;
        m_at_0xa8 = 0x32;
        m_at_0xe0 = 1;
        m_at_0x08 = 1;
        m_at_0xe8 = 0;
        m_at_0xe4 = 0;
        edit_mode = 0;
        m_at_0xc8 = 0;
        m_at_0xcc = 0;
        m_0xd0 = 0;
        m_at_0xd4 = 1;
        m_at_0xec = 0;
        m_at_0xdc = 0;
        m_at_0xf0 = 0xf;
        m_at_0xd8 = 1;
        m_at_0xbc = 0;
        m_at_0xf4 = 0x500;
        m_at_0xf8 = 0x2d0;
        m_at_0xfc = 0x20;
        m_at_0x100 = 1;
        m_at_0x104 = 0;
        m_at_0x108 = 0;
        m_at_0x10c = 1;
        m_at_0x11c = 0;
        m_at_0x110 = 1;
        m_at_0x114 = 1;
        m_at_0x118 = 1;
        m_at_0x120 = 2;
        m_at_0x124 = 0;
        m_at_0x128 = 0;
        m_at_0x12c = 0;
        m_at_0x18 = 0.5f;
        m_at_0x130 = 100.0f;
        m_at_0x134 = 0;
        m_at_0x138 = 0;
        m_at_0x13c = 0;
        m_at_0x140 = 0x10;
        m_at_0x144 = 0;
        invert_mouse_y = 0;
        m_at_0x10 = 0.4f;
        m_at_0x14 = 1.0f;
        m_at_0x48 = 2;
        m_at_0x4c = 2;
        m_at_0x50 = 2;
        m_at_0x54 = 0;
        m_at_0x58 = 0;
        m_at_0x5c = 1;
        m_at_0x6c = 1;
        m_at_0x70 = 0;
        m_at_0x74 = 2;
        m_at_0x84 = 0.3422f;
        m_at_0x60 = 1;
        m_at_0x64 = 1;
        m_at_0x68 = 1;
        m_at_0x0c = 0;
        m_at_0x20 = 1;
        m_at_0x24 = 1;
        m_at_0x28 = 1;
        m_at_0x2c = 1;
        m_at_0x30 = 1;
        m_at_0x34 = 1;
        m_at_0x94 = 0.5f;
        m_at_0x00 = 3;
        m_at_0x40 = 0x14;
        m_at_0x98 = 0.5f;
        m_at_0x04 = 3;
        m_at_0x44 = 5;
        m_at_0x38 = 0x32;
        m_at_0xa0 = 0;
        control_attack_direction = 2;
        m_at_0x7c = 0;
        lance_difficulty = 0;
        mouse_sensitivity = 1.5f;
        m_at_0x3c = 1;
        m_at_0x88 = 1;
        m_at_0x8c = 2;
        m_at_0x90 = 2.2f;
        m_at_0x14c = 1;
        m_0x150 = 1;
        m_at_0x154 = 0;
        m_at_0x148 = 0;
        m_at_0x158 = 1;
    }

    int m_at_0x00;                // 0x00
    int m_at_0x04;                // 0x04
    int m_at_0x08;                // 0x08
    int m_at_0x0c;                // 0x0c
    float m_at_0x10;              // 0x10
    float m_at_0x14;              // 0x14
    float m_at_0x18;              // 0x18
    int invert_mouse_y;           // 0x1c
    int m_at_0x20;                // 0x20
    int m_at_0x24;                // 0x24
    int m_at_0x28;                // 0x28
    int m_at_0x2c;                // 0x2c
    int m_at_0x30;                // 0x30
    int m_at_0x34;                // 0x34
    int m_at_0x38;                // 0x38
    int m_at_0x3c;                // 0x3c
    int m_at_0x40;                // 0x40
    int m_at_0x44;                // 0x44
    int m_at_0x48;                // 0x48
    int m_at_0x4c;                // 0x4c
    int m_at_0x50;                // 0x50
    int m_at_0x54;                // 0x54
    int m_at_0x58;                // 0x58
    int m_at_0x5c;                // 0x5c
    int m_at_0x60;                // 0x60
    int m_at_0x64;                // 0x64
    int m_at_0x68;                // 0x68
    int m_at_0x6c;                // 0x6c
    int m_at_0x70;                // 0x70
    int m_at_0x74;                // 0x74
    int control_attack_direction; // 0x78 0 auto, 1 mouse, 2 mouse (reversed), 3 keys
    int m_at_0x7c;                // 0x7c
    int lance_difficulty;         // 0x80 options-window difficulty setting (0: easiest)
    float m_at_0x84;              // 0x84
    int m_at_0x88;                // 0x88
    int m_at_0x8c;                // 0x8c
    float m_at_0x90;              // 0x90
    float m_at_0x94;              // 0x94
    float m_at_0x98;              // 0x98
    float mouse_sensitivity;      // 0x9c
    int m_at_0xa0;                // 0xa0
    int m_at_0xa4;                // 0xa4
    int m_at_0xa8;                // 0xa8 texture detail level
    int m_0xac;                   // 0xac on-demand textures override (non-zero forces true)
    int m_at_0xb0;                // 0xb0 non-zero: guard resource loads with texture_load_critical_section
    int m_at_0xb4;                // 0xb4
    int m_at_0xb8;                // 0xb8
    int m_at_0xbc;                // 0xbc
    int m_at_0xc0;                // 0xc0
    int edit_mode;                // 0xc4
    int m_at_0xc8;                // 0xc8
    int m_at_0xcc;                // 0xcc
    int m_0xd0;                   // 0xd0
    int m_at_0xd4;                // 0xd4
    int m_at_0xd8;                // 0xd8
    int m_at_0xdc;                // 0xdc
    int m_at_0xe0;                // 0xe0
    int m_at_0xe4;                // 0xe4
    int m_at_0xe8;                // 0xe8
    int m_at_0xec;                // 0xec
    int m_at_0xf0;                // 0xf0
    int m_at_0xf4;                // 0xf4
    int m_at_0xf8;                // 0xf8
    int m_at_0xfc;                // 0xfc
    int m_at_0x100;               // 0x100
    int m_at_0x104;               // 0x104
    int m_at_0x108;               // 0x108
    int m_at_0x10c;               // 0x10c
    int m_at_0x110;               // 0x110
    int m_at_0x114;               // 0x114
    int m_at_0x118;               // 0x118
    int m_at_0x11c;               // 0x11c
    int m_at_0x120;               // 0x120
    int m_at_0x124;               // 0x124
    int m_at_0x128;               // 0x128
    int m_at_0x12c;               // 0x12c
    float m_at_0x130;             // 0x130
    int m_at_0x134;               // 0x134
    int m_at_0x138;               // 0x138
    int m_at_0x13c;               // 0x13c
    int m_at_0x140;               // 0x140
    int m_at_0x144;               // 0x144
    int m_at_0x148;               // 0x148
    int m_at_0x14c;               // 0x14c
    int m_0x150;                  // 0x150
    int m_at_0x154;               // 0x154
    int m_at_0x158;               // 0x158
};

extern "C"
{
    int SDL_AtomicGet(int *a);
    int SDL_AtomicAdd(int *a, int v);
    int SDL_AtomicSet(int *a, int v);
}

// Critical section: an atomic counter (offset 0) and a pthread mutex (offset 8).
class rglCritical_section
{
  public:
    inline ~rglCritical_section()
    {
        pthread_mutex_destroy(&m_mutex);
    }
    inline void initialize()
    {
        SDL_AtomicSet(&m_atomic, -1);
        pthread_mutexattr_init(&m_mutexattr);
        pthread_mutexattr_settype(&m_mutexattr, 1);
        pthread_mutex_init(&m_mutex, &m_mutexattr);
    }
    bool is_hold();
    void enter(bool nested);
    void leave(bool nested);

  private:
    int m_atomic;                    // 0x00
    char pad_[4];                    // 0x04
    pthread_mutex_t m_mutex;         // 0x08
    pthread_mutexattr_t m_mutexattr; // 0x30
};

// A unit of deferred DirectX-thread work queued through directx_calls: an opcode
// in code, a source name (the caller default-constructs it), and up to a target
// pointer / integer payload. The layout is pinned by the out-of-line
// std::vector<directx_thread_call>::emplace_back in the target.
struct directx_thread_call
{
    int code;       // 0x00
    rglString name; // 0x08
    int a;          // 0xa0
    void *target;   // 0xa8
    int param;      // 0xb0
};

// Window-manager RECT and the D3D bridge types the graphics context still
// carries in its D3D->GL translation helpers.
struct tagRECT
{
    int left;
    int top;
    int right;
    int bottom;
};

struct SamplerState
{
    int min_filter; // 0x00
    int mag_filter; // 0x04
    int mip_filter; // 0x08
    int address_u;  // 0x0c
    int anisotropy; // 0x10
    int lod_bias;   // 0x14
    bool srgb;      // 0x18
    char pad_[3];   // 0x19
};

extern int rgl_HLSL_mode;

enum rglAlpha_blend_mode
{
    rglAlpha_blend_opaque = 0,
    rglAlpha_blend_normal,
    rglAlpha_blend_additive,
};

// D3D types whose Itanium mangling must match: single-member structs so
// the source-name encoding produces the target symbol names.
struct _D3DBLEND
{
    int value;
};
struct _D3DBLENDOP
{
    int value;
};
struct _D3DCMPFUNC
{
    int value;
};
struct _D3DTEXTUREADDRESS
{
    int value;
};

// The D3D blend-state table entry the blend-mode setter walks.
struct rglBlendState
{
    bool enabled;             // 0x00
    char pad_[3];             // 0x01
    _D3DBLEND d3d_blend;      // 0x04
    _D3DBLEND d3d_blend_sep;  // 0x08
    _D3DBLENDOP d3d_blend_op; // 0x0c
};

// Direct3D enums the D3D->GL translation layer still spells out by name (kept
// as enums so their Itanium mangling matches the target symbols).
enum _D3DFORMAT
{
    _D3DFMT_none = 0
};
// Opaque D3DX header struct; only its pointer type is needed (kept named so
// the Itanium mangling of the D3DX entry points matches the target symbols).
struct _D3DXIMAGE_INFO;
enum _D3DPOOL
{
    _D3DPOOL_default = 0,
    _D3DPOOL_managed = 1,
    _D3DPOOL_systemmem = 2,
    _D3DPOOL_scratch = 3,
    _D3DPOOL_force_dword = 0x7fffffff
};
enum _D3DMULTISAMPLE_TYPE
{
    D3DMULTISAMPLE_NONE = 0,
    D3DMULTISAMPLE_NONMASKABLE = 1,
    D3DMULTISAMPLE_2_SAMPLES = 2,
    D3DMULTISAMPLE_3_SAMPLES = 3,
    D3DMULTISAMPLE_4_SAMPLES = 4,
    D3DMULTISAMPLE_5_SAMPLES = 5,
    D3DMULTISAMPLE_6_SAMPLES = 6,
    D3DMULTISAMPLE_7_SAMPLES = 7,
    D3DMULTISAMPLE_8_SAMPLES = 8,
    D3DMULTISAMPLE_9_SAMPLES = 9,
    D3DMULTISAMPLE_10_SAMPLES = 10,
    D3DMULTISAMPLE_11_SAMPLES = 11,
    D3DMULTISAMPLE_12_SAMPLES = 12,
    D3DMULTISAMPLE_13_SAMPLES = 13,
    D3DMULTISAMPLE_14_SAMPLES = 14,
    D3DMULTISAMPLE_15_SAMPLES = 15,
    D3DMULTISAMPLE_16_SAMPLES = 16,
    D3DMULTISAMPLE_FORCE_DWORD = 0x7fffffff
};

// D3D enum -> GL enum bridges (defined by the D3D translation unit).
unsigned int d3d_blend_to_gl_blend(_D3DBLEND);
unsigned int d3d_blend_op_to_gl_blend_op(_D3DBLENDOP);
unsigned int d3d_comp_func_to_gl_comp_func(_D3DCMPFUNC);
unsigned int d3d_texture_address_mode_to_gl_texture_address_mode(_D3DTEXTUREADDRESS);

// Reads the windowed/fullscreen and backbuffer-format application settings.
void application_get_settings(bool *, _D3DFORMAT *);

// Global objects referenced by the graphics/texture code.
extern rglConfig rgl_config;
extern rglGraphics_context rgl_gc;
extern rglCritical_section using_call_vectors_cs;
extern rglCritical_section directx_cs;
extern rglCritical_section directx_buffer_cs;
extern std::vector<directx_thread_call> directx_calls;

#endif
