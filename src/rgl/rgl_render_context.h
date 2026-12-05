// Reconstructed rglRender_context: the per-frame render context. The layout is
// pinned to the disassembly. The destructor owns four pointers (0x20, 0x228,
// 0x258, 0x278) freed with operator delete; cleanup() frees the render-target /
// depth-stencil textures (0x00..0x48), the nested context (0x68) and the
// callback (0x78), and drives the two pointer arrays (0x258/0x260, 0x278/0x280).
// The m_flag byte (0x61) makes cleanup() idempotent and is set by rglShadowmap's
// destructor so the inherited context skips its own cleanup. Members are laid
// out strictly in declaration order, so m_flag (public) sits between the 0x48
// texture and the 0x68 context.

#ifndef WBRE_RGL_RENDER_CONTEXT_H
#define WBRE_RGL_RENDER_CONTEXT_H

#include <cstddef>
#include <vector>

#include "../../include/rgl_math.h"
#include "rgl_camera.h"

class rglTexture;
class rglMesh;
struct rglMesh_render_slot;
class rglScene;
class rglLight;

// Interface whose second virtual (vtable offset 8) cleanup() invokes on each
// element of the 0x278/0x280 array and on the 0x78 member. No virtual
// destructor, so the called method sits at offset 8.
struct rglRender_item_72
{
    char data[72];
};

struct rglRender_item_20
{
    char data[20];
};

struct rglRender_item_24
{
    char data[24];
};

struct rglRender_item_6
{
    char data[6];
};

struct rglRender_batch
{
    char head[8];            // 0x00
    std::vector<char> items; // 0x08
};

class rglRender_callback
{
  public:
    virtual void on_frame_begin() = 0; // vtable[0] (offset 0)
    virtual void on_frame_end() = 0;   // vtable[1] (offset 8)

    // Drop the per-frame queues (inlined into the frame-reset paths).
    void clear_queues()
    {
        m_1d0.resize(0);
        m_1e8.resize(0);
        m_218.resize(0);
        m_1b8.resize(0);
        m_200.resize(0);
    }

    char pad_8[0x1b8 - 8];                // 0x08
    std::vector<rglRender_item_72> m_1b8; // 0x1b8
    std::vector<rglRender_item_20> m_1d0; // 0x1d0
    std::vector<rglRender_item_24> m_1e8; // 0x1e8
    std::vector<rglRender_batch> m_200;   // 0x200
    std::vector<rglRender_item_6> m_218;  // 0x218
};

class rglRenderer;
class rglScrollable_widget;

class rglRender_context
{
    friend class rglRenderer;
    friend class rglShadowmap;
    friend class rglScrollable_widget;
    friend class rglWindow_manager;

  public:
    __attribute__((noinline)) rglRender_context() noexcept;
    ~rglRender_context();
    void cleanup();
    void pre_process_for_textures(bool const &b);
    void update_sun_visibility();
    void set_as_active_render_context();

    rglTexture *m_rt_0x00; // 0x00
    rglTexture *m_rt_0x08; // 0x08
    rglTexture *m_rt_0x10; // 0x10
    rglTexture *m_rt_0x18; // 0x18

  private:
    void *m_at_0x20;       // 0x20
    void *m_at_0x28;       // 0x28
    void *m_at_0x30;       // 0x30
    rglTexture *m_rt_0x38; // 0x38
    rglTexture *m_rt_0x40; // 0x40
    rglTexture *m_rt_0x48; // 0x48
    int m_at_0x50;         // 0x50
    char pad2_[0x0c];      // 0x54

  public:
    unsigned char m_at_0x60; // 0x60
    unsigned char m_flag;    // 0x61

  private:
    char pad3_[0x06];             // 0x62
    rglRender_context *m_at_0x68; // 0x68
  public:
    char pad4_[0x00]; // 0x70
    float m_at_0x70;  // 0x70
    float m_at_0x74;  // 0x74

  private:
    rglRender_callback *m_at_0x78; // 0x78

  public:
    int m_viewport_x; // 0x80
    int m_viewport_y; // 0x84
    int m_viewport_w; // 0x88
    int m_viewport_h; // 0x8c
    float m_at_0x90;  // 0x90
    float m_at_0x94;  // 0x94
    int m_at_0x98;    // 0x98
    int m_at_0x9c;    // 0x9c
    int m_at_0xa0;    // 0xa0
    int m_at_0xa4;    // 0xa4
    int m_at_0xa8;    // 0xa8
    float m_at_0xac;  // 0xac
    float m_at_0xb0;  // 0xb0
    int m_at_0xb4;    // 0xb4

  public:
    unsigned char m_perspective; // 0xb8
  private:
    char pad5a_[0xc7]; // 0xb9
  public:
    rglMat3 m_proj;       // 0x180
    rglVec3 m_camera_pos; // 0x1b0
    float m_viewport[4];  // 0x1c0
    float m_1d0;          // 0x1d0
    float m_1d4;          // 0x1d4
  private:
    char pad5b_[0x08];        // 0x1d8
    unsigned char m_at_0x1e0; // 0x1e0
  private:
    unsigned char m_at_0x1e1; // 0x1e1
    unsigned char m_at_0x1e2; // 0x1e2
    unsigned char m_at_0x1e3; // 0x1e3
    int m_at_0x1e4;           // 0x1e4
  public:
    unsigned char m_at_0x1e8; // 0x1e8
    unsigned char m_at_0x1e9; // 0x1e9
    unsigned char m_at_0x1ea; // 0x1ea
  private:
    char pad5c2_;     // 0x1eb
    rglVec3 m_v0x1ec; // 0x1ec
    rglVec3 m_v0x1fc; // 0x1fc
    rglVec3 m_v0x20c; // 0x20c
  public:
    union
    {
        int m_at_0x21c; // 0x21c
        struct
        {
            unsigned char pad_21c;
            unsigned char m_at_0x21d; // 0x21d
            char pad_21e[2];
        };
    };

  private:
    int m_at_0x220;           // 0x220
    char pad5d_[0x04];        // 0x224
    void **m_at_0x228;        // 0x228 (light array begin)
    void **m_at_0x230;        // 0x230 (light array end)
    void *m_at_0x238;         // 0x238
    unsigned char m_at_0x240; // 0x240
    unsigned char m_at_0x241; // 0x241
    char pad6c_[2];           // 0x242

  public:
    int m_at_0x244; // 0x244

  private:
    unsigned char m_at_0x248;        // 0x248
    unsigned char m_at_0x249;        // 0x249
    char pad6b_[0x06];               // 0x24a
    void *m_at_0x250;                // 0x250
    void **m_at_0x258;               // 0x258 (scene array begin)
    void **m_at_0x260;               // 0x260 (scene array end)
    void **m_at_0x268;               // 0x268 (scene array storage end)
    rglScene *m_at_0x270;            // 0x270
    rglRender_callback **m_at_0x278; // 0x278 (callback array begin)
    rglRender_callback **m_at_0x280; // 0x280 (callback array end)
    void **m_at_0x288;               // 0x288

  public:
    float m_sun_visibility; // 0x290

  private:
    long m_at_0x298; // 0x298 shadow render context (also mesh list owner)

  public:
    // The 0x278 array holds the meshes of a shadow context.
    rglMesh **mesh_begin() const
    {
        return reinterpret_cast<rglMesh **>(m_at_0x278);
    }
    rglMesh **mesh_end() const
    {
        return reinterpret_cast<rglMesh **>(m_at_0x280);
    }
    size_t num_lights() const
    {
        return (size_t)(((char *)m_at_0x230 - (char *)m_at_0x228) >> 3);
    }
    bool has_postfx() const
    {
        return m_at_0x60 != 0;
    }
    rglScene *scene() const
    {
        return m_at_0x270;
    }
    rglRender_context *shadow_context() const
    {
        return reinterpret_cast<rglRender_context *>(m_at_0x298);
    }
    char pad9_[0x80]; // 0x2a0 (0x2a0 to 0x320)

  public:
    // WBRE_EQUIV _ZN17rglRender_context8reset_rcEv: identical field clears and per-callback clear_queues loop; only register allocation (target keeps this in r13 and batch cursor in r14, ours swaps them and adds one mov rax,rsi before the count) and swapped cmp operands differ
    void reset_rc()
    {
        m_rt_0x38 = 0;
        m_rt_0x48 = 0;
        m_at_0x240 = 0;
        m_at_0x298 = 0;
        m_at_0x50 = -1;
        for (size_t i = 0; i < (size_t)(m_at_0x280 - m_at_0x278); i++)
            m_at_0x278[i]->clear_queues();
    }

    void end_frame()
    {
        m_at_0x240 = 0;
        m_at_0x260 = m_at_0x258;
        if (!m_at_0x298)
            for (size_t i = 0; i < (size_t)(m_at_0x280 - m_at_0x278); i++)
                m_at_0x278[i]->clear_queues();
    }

    void assign_lights(const std::vector<rglLight *> &lights)
    {
        *reinterpret_cast<std::vector<rglLight *> *>(&m_at_0x228) = lights;
    }

    void set_mesh_list(void *p)
    {
        m_at_0x250 = p;
    }

    // The 0x258/0x260/0x268 triple is a std::vector of queued mesh slots.
    std::vector<void *> *mesh_slot_list()
    {
        return reinterpret_cast<std::vector<void *> *>(&m_at_0x258);
    }

    void mark_scene_render()
    {
        m_at_0x1e0 = 1;
    }
};

// The target keeps the constructor out of line at call sites (rglScene_widget
// calls it instead of inlining), so noinline keeps the weak body standalone.
__attribute__((noinline)) inline rglRender_context::rglRender_context() noexcept
{
    m_at_0x20 = 0;
    m_at_0x28 = 0;
    m_at_0x30 = 0;
    m_viewport_x = 0;
    m_viewport_y = 0;
    m_at_0x90 = 0.0f;
    m_at_0x94 = 1.0f;
    m_viewport_w = 0;
    m_viewport_h = 0;
    m_at_0xac = 0.0f;
    m_at_0x98 = -1;
    m_at_0xb0 = 1.0f;
    m_at_0x9c = 0;
    m_at_0xa0 = 0;
    m_at_0xa4 = 0;
    m_at_0xa8 = 0;
    m_at_0xb4 = -1;
    rglCamera &camera = *reinterpret_cast<rglCamera *>(reinterpret_cast<char *>(this) + 0xb8);
    camera.frame.identity();
    camera.perspective = 1;
    camera.right = 1.0f;
    camera.left_handed = 0;
    camera.top = 1.0f;
    camera.farz = 1000.0f;
    camera.nearz = 1.0f;
    camera.left = -1.0f;
    camera.bottom = -1.0f;
    camera.compute_clip_planes();
    m_v0x1fc.x = 1.0f;
    m_at_0x228 = 0;
    m_at_0x230 = 0;
    m_v0x1fc.y = 1.0f;
    m_at_0x238 = 0;
    m_v0x1fc.z = 1.0f;
    m_at_0x258 = 0;
    m_v0x1fc.w = 1.0f;
    m_at_0x260 = 0;
    m_v0x1ec.x = 0.0f;
    m_at_0x268 = 0;
    m_at_0x278 = 0;
    m_v0x1ec.y = 0.0f;
    m_at_0x280 = 0;
    m_v0x1ec.z = 0.0f;
    m_at_0x288 = 0;
    m_v0x1ec.w = 0.0f;
    m_at_0x244 = 1;
    m_rt_0x40 = 0;
    m_at_0x68 = 0;
    m_at_0x1e1 = 0;
    m_at_0x1e0 = 0;
    m_at_0x1e2 = 0;
    m_at_0x1e3 = 0;
    m_at_0x1e4 = 0;
    m_at_0x220 = 0;
    m_v0x20c = m_v0x1fc;
    m_rt_0x48 = 0;
    m_at_0x70 = 0.0f;
    m_at_0x270 = 0;
    m_at_0x21c = 0;
    m_at_0x74 = 0.0f;
    m_at_0x1e8 = 0;
    m_sun_visibility = 0.0f;
    m_at_0x250 = 0;
    m_at_0x241 = 0;
    m_at_0x1e9 = 0;
    m_at_0x1ea = 0;
    m_at_0x248 = 1;
    m_at_0x249 = 1;
    m_rt_0x38 = 0;
    m_at_0x240 = 0;
    m_at_0x298 = 0;
    m_at_0x50 = -1;
    m_at_0x60 = 0;
    m_flag = 0;
    m_rt_0x00 = 0;
    m_rt_0x08 = 0;
    m_rt_0x10 = 0;
    m_rt_0x18 = 0;
    m_at_0x78 = 0;
}

#endif // WBRE_RGL_RENDER_CONTEXT_H
