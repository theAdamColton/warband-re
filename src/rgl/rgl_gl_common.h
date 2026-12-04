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

// GLEW installs the real GL entry points into these procedure pointers; the
// rgl code calls through them. Declared as function pointers so that a call
// lowers to the same indirect call the original emits.
extern void (*__glewGetShaderiv)(unsigned int, unsigned int, int *);
extern void (*__glewGetProgramiv)(unsigned int, unsigned int, int *);
extern void (*__glewGetShaderInfoLog)(unsigned int, int, int *, char *);
extern void (*__glewGetProgramInfoLog)(unsigned int, int, int *, char *);
extern void (*__glewBindBuffer)(unsigned int, unsigned int);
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
    void glBlendFunc(unsigned int sfactor, unsigned int dfactor);
    void glTexEnvi(unsigned int target, unsigned int pname, int params);
    void glDeleteTextures(unsigned int n, const unsigned int *);
    void glDeleteBuffers(unsigned int n, const unsigned int *);
    void glDeleteRenderbuffers(unsigned int n, const unsigned int *);
    void glDeleteShader(unsigned int shader);
    void glDeleteProgram(unsigned int program);
}

// Case-insensitive fopen (engine wrapper).
extern "C" _IO_FILE *fcaseopen(const char *name, const char *mode);

// Engine diagnostics.
void rgl_warning(const char *fmt, ...);
void rgl_post_warning_line(const char *fmt, ...);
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
    void read(_IO_FILE *f);
    void write(_IO_FILE *f);

    char pad_0[0x14];
    float m_at_0x14; // 0x14
    char pad_18[0x1c - 0x18];
    int invert_mouse_y; // 0x1c
    char pad_20[0x78 - 0x20];
    int control_attack_direction; // 0x78 0 auto, 1 mouse, 2 mouse (reversed), 3 keys
    char pad_7c[0x80 - 0x7c];
    int lance_difficulty; // 0x80 options-window difficulty setting (0: easiest)
    float m_at_0x84;      // 0x84
    char pad_88[0x9c - 0x88];
    float mouse_sensitivity; // 0x9c
    char pad_a0[0xa8 - 0xa0];
    int m_at_0xa8; // 0xa8 texture detail level
    int m_0xac;    // 0xac on-demand textures override (non-zero forces true)
    int m_at_0xb0; // 0xb0 non-zero: guard resource loads with texture_load_critical_section
    char pad_b4[0xc4 - 0xb4];
    int edit_mode; // 0xc4
    char pad_c8[0x08];
    int m_0xd0; // 0xd0
    char pad_d4[0xe8 - 0xd4];
    int m_at_0xe8; // 0xe8
    char pad_ec[0xf4 - 0xec];
    int m_at_0xf4; // 0xf4
    int m_at_0xf8; // 0xf8
    char pad_fc[0x128 - 0xfc];
    int m_at_0x128; // 0x128
    char pad_12c[0x150 - 0x12c];
    int m_0x150; // 0x150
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
    char pad[0x28];
};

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
