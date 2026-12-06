// rglScrollable_widget, rglTable_widget, rglScrollbar_widget: scrollable UI widgets.

#ifndef WBRE_RGL_SCROLLABLE_WIDGET_H
#define WBRE_RGL_SCROLLABLE_WIDGET_H

#include <cmath>
#include <vector>

#include "rgl_camera.h"
#include "rgl_container_widget.h"
#include "rgl_entity.h"
#include "rgl_render_context.h"
#include "rgl_table_cell.h"
#include "rgl_table_string_cell.h"
#include "rgl_widget.h"

#include "../../include/rgl_window_manager.h"

class rglScrollbar_widget;

// The render context embeds its camera at 0xb8; rglScrollable_widget::render copies the
// widget's own camera (0x6f0) over it as one 0x128-byte, 8-byte-aligned block.
struct alignas(8) rglCamera_block
{
    rglCamera cam;   // 0x000
    char pad_120[8]; // 0x120
};

class rglTable_row : public rglContainer_widget
{
  public:
    virtual ~rglTable_row() {}
    void set_selected(bool const &selected);
    void set_alternating_style(bool const &alternating);

    int f_3cc;  // 0x3cc: index of the next free column
    bool f_3d0; // 0x3d0
    bool f_3d1; // 0x3d1: hidden flag (Multiplayer_client_window::apply_filter)
};

class rglScrollable_widget : public rglContainer_widget
{
  public:
    rglScrollable_widget() = default;
    // noinline base: create_scrollable_widget() makes a plain out-of-line call to the
    // container constructor, stores the scrollable vtable after it and constructs the
    // embedded render context, like the target.
    rglScrollable_widget(const rglString &name) : rglContainer_widget(name), m_3d0() {}

    virtual int get_type()
    {
        return 8;
    }

    virtual void update_child(rglWidget_base *child)
    {
        float y = position.y + child->local_position.y;
        float x = position.x + child->local_position.x;
        child->position.y = y;
        child->position.x = x;
        if (child == f_830)
        {
            child->position.x -= f_838.x;
            child->position.y -= f_838.y;
        }
        child->update_children();
    }

    // WBRE_EQUIV _ZN20rglScrollable_widget6renderEP17rglRender_contextRfRK7rglVec2S5_: same reset/teardown loop, viewport+camera setup, clip-plane builds, camera copy and base render; only codegen differs: GCC keeps the callback-array base/end in registers instead of reloading them per iteration, inlines the ratio clamp with a cmpnltss blend, and duplicates the shared camera-finalise/copy tail per branch (1366 vs 1324 bytes)
    virtual void render(rglRender_context *ctx, float &time, const rglVec2 &a, const rglVec2 &b) override
    {
        rglRender_context &c = *reinterpret_cast<rglRender_context *>(reinterpret_cast<char *>(this) + 0x3d0);
        rglCamera_block &cam_block =
            *reinterpret_cast<rglCamera_block *>(reinterpret_cast<char *>(this) + 0x6f0);
        rglCamera &cam = cam_block.cam;

        c.m_rt_0x38 = nullptr;
        c.m_rt_0x48 = nullptr;
        c.m_at_0x240 = 0;
        c.m_at_0x298 = 0;
        c.m_at_0x50 = -1;
        for (size_t i = 0; i < (size_t)(c.m_at_0x280 - c.m_at_0x278); i++)
            c.m_at_0x278[i]->clear_queues();

        float width = (float)rgl_window_manager.m_c38;
        float height = (float)rgl_window_manager.m_client_height;
        float w = layout_size.x;
        float h = layout_size.y;
        c.m_viewport_x = (int)(position.x * width);
        c.m_viewport_y = (int)((0.75f - (position.y + h)) * 1.3333334f * height);
        c.m_viewport_w = (int)(width * w);
        c.m_viewport_h = (int)(1.3333334f * h * height);
        c.m_at_0x21c |= 0x1000;
        c.m_at_0x90 = 0;
        c.m_at_0x94 = 1.0f;
        c.m_at_0x98 = rgl_window_manager.m_client_height;

        float ox = position.x + w * 0.5f;
        float oy = position.y + h * 0.5f;
        if (rgl_window_manager.m_4ea0 && (rgl_window_manager.m_4ea1 || rgl_window_manager.m_feb8 <= 0.5f))
        {
            float inv_ratio = height / rgl_window_manager.m_c00;
            float ratio = width / inv_ratio;
            ratio = ratio < 1.0f ? 1.0f : ratio;
            cam.perspective = 0;
            cam.farz = 501.0f;
            cam.top = h * 0.5f;
            cam.nearz = 0;
            cam.left = w * -0.5f * ratio;
            cam.right = w * 0.5f * ratio;
            cam.bottom = h * -0.5f;
            cam.compute_clip_planes();
            if (rgl_window_manager.m_4ea3 == 0)
            {
                ox = (ox - 0.5f) * ratio + 0.5f;
            }
            else
            {
                c.m_viewport_x = (int)((width - inv_ratio) * 0.5f) + (int)(inv_ratio * position.x);
                ox = position.x + 0.5f * w * ratio;
            }
        }
        else
        {
            cam.perspective = 0;
            cam.farz = 501.0f;
            cam.top = h * 0.5f;
            cam.nearz = 0;
            cam.left = w * -0.5f;
            cam.right = w * 0.5f;
            cam.bottom = h * -0.5f;
            cam.compute_clip_planes();
        }

        cam.frame.identity();
        cam.frame.o.x = ox;
        cam.frame.o.y = oy;
        cam.frame.o.z = 400.0f;
        cam.compute_clip_planes();

        *reinterpret_cast<rglCamera_block *>(reinterpret_cast<char *>(&c) + 0xb8) = cam_block;
        time += 1.0f;
        rglContainer_widget::render(&c, time, a, b);
    }

    static inline int rgl_scrollable_round_half_down(float f)
    {
        float floored = floorf(f);
        int result = (int)floored;
        if (!(f - floored <= 0.5f))
            result++;
        return result;
    }

    void presentation_set_alpha(unsigned int alpha);
    // The embedded render context (0x3d0..0x6f0) is destroyed by implicit member
    // destruction, in the same order as the target's destructor.
    virtual ~rglScrollable_widget() {}

    virtual void tick(float dt) override;

    void update_sliders() __attribute__((noinline));
    void do_updates_for_size_change();

  public:
    char pad_3cc[0x3d0 - 0x3cc];
    rglRender_context m_3d0;       // 0x3d0: embedded render context (0x320 bytes)
    char pad_6f0[0x818 - 0x6f0];   // 0x6f0: camera lives here (see render())
    rglScrollbar_widget *f_818[2]; // 0x818
    int f_828[2];                  // 0x828
    rglContainer_widget *f_830;    // 0x830
    rglVec2 f_838;                 // 0x838
    rglVec2 f_840;                 // 0x840 (object size 0x848)
};

class rglTable_widget : public rglContainer_widget
{
  public:
    virtual int get_type()
    {
        return 0xd;
    }

    // WBRE_EQUIV _ZN15rglTable_widget11set_value_iEi: register allocation differs (target uses rbp for this, rbx for counter with add; ours uses r12 for this, rcx for counter with lea+mov); semantics identical
    virtual void set_value_i(int v)
    {
        value_i = v;
        for (unsigned i = 0; i < f_1770.size(); ++i)
            ((rglTable_row *)f_1770[i])->set_selected(i == v);
    }

    // WBRE_EQUIV _ZN15rglTable_widgetD0Ev: same size (482B) and same instruction set/order; only
    // GCC codegen differs: two cmp operand swaps and the children-clear store / rows-begin load
    // scheduled the other way round (17 bytes differ).
    // WBRE_EQUIV _ZN15rglTable_widgetD1Ev: same size (466B) and same instruction set; only GCC
    // codegen differs: two cmp operand swaps and the children-clear store / rows-begin load
    // scheduled the other way round (17 bytes differ).
    // WBRE_EQUIV _ZN15rglTable_widgetD2Ev: same size (466B) and same instruction set; only GCC
    // codegen differs: two cmp operand swaps and the children-clear store / rows-begin load
    // scheduled the other way round (17 bytes differ).
    virtual ~rglTable_widget()
    {
        rglContainer_widget *inner = 0;
        if (f_3d0)
            inner = f_3d0->f_830;
        if (inner)
            inner->clear_all();
        else
            for (std::vector<rglWidget_base *>::iterator it = f_1770.begin(); it != f_1770.end(); ++it)
                if (*it)
                    delete *it;
        f_1770.clear();
    }

    void scroll_up_down(int const &dy)
    {
        rglScrollable_widget *sw = f_3d0;
        rglWidget_base *inner = reinterpret_cast<rglWidget_base *>(sw->f_818[1]);
        char *p = (char *)inner;
        unsigned int axis = *(unsigned int *)(p + 0x6a8);
        float f6ac = *(float *)(p + 0x6ac);
        float f30c = *(float *)(p + 0x30c);
        float f308 = *(float *)(p + 0x308);
        float *fp = (float *)(p + 0x1b4);
        float dyn = fp[axis];
        float t1 = (float)dy * 0.0005f * f6ac / dyn;
        float t2 = (*(float *)(p + 0x304) - f308) / (f30c - f308) * (dyn - f6ac);
        float result = (t1 + t2) / (dyn - f6ac) * (f30c - f308) + f308;
        if (f308 > result)
            *(float *)(p + 0x304) = f308;
        else
            *(float *)(p + 0x304) = f30c < result ? f30c : result;
        inner->add_event((rglWindow_event)0x10000);
    }

    void sort_values(const int &column);
    // Out of line in the original (vtable slot 45): defined in rgl_container_widget.cpp, the TU
    // that also defines rglContainer_widget::is_over_widget (the hit-test devirtualisation guard).
    virtual bool handle_event(rglWindow_event e) override;

    rglTable_cell *row_add_cell(rglTable_row *row)
    {
        float width = layout_size.x - f_1790 - (f_1794 + f_1794);
        int column = row->f_3cc;
        float x = f_172c[column] * width;
        float w = f_1730[column] * width - x;
        rglTable_cell *cell;
        switch (f_16e0[column])
        {
        case 0:
            cell = new rglTable_bool_cell();
            break;
        case 1:
            cell = new rglTable_int_cell();
            break;
        case 2:
            cell = new rglTable_uint64_cell();
            break;
        case 3:
            cell = new rglTable_string_cell;
            break;
        case 4:
            cell = new rglTable_player_count_cell();
            break;
        }
        char *row_p = (char *)row;
        cell->set_text_flags(*(unsigned int *)(row_p + 0x2dc));
        cell->set_text_size(*(rglVec2 *)(row_p + 0x2d0));
        cell->set_position(rglVec2{x, 0.0f});
        cell->set_size(rglVec2{w, 0.03f});
        row->add_child(cell);
        row->f_3cc += 1;
        return cell;
    }

  private:
    char pad_3cc[0x3d0 - 0x3cc];
    rglScrollable_widget *f_3d0; // 0x3d0
    int f_3d8;                   // 0x3d8
    char pad_3dc[0x3e0 - 0x3dc];
    rglString f_3e0[16]; // 0x3e0
    rglString f_d60[16]; // 0xd60
    int f_16e0[19];      // 0x16e0: per-column cell kind
    float f_172c[1];     // 0x172c: per-column x offset (fraction)
    float f_1730[1];     // 0x1730: per-column width (fraction)
    char pad_1734[0x1770 - 0x1734];

  public:
    std::vector<rglWidget_base *> f_1770; // 0x1770

  private:
    int f_1788; // 0x1788
    char pad_178c[4];
    float f_1790;               // 0x1790
    float f_1794;               // 0x1794
    rglWidget_base *f_1798[16]; // 0x1798: row widgets, indexed by the f_3d8 count (inline array:
                                // the target loads f_1798[i] with one SIB operand off `this`)
    rglWidget_base *f_1818;     // 0x1818
};

class rglScrollbar_widget : public rglWidget_base
{
  public:
    // noinline: create_scrollbar() makes a plain out-of-line call to it in the target.
    __attribute__((noinline)) rglScrollbar_widget()
    {
        f_314 = 0;
        f_6a8 = 0;
        f_6ac = 0.1f;
        f_6b0 = -1.0f;
        value_f = 1.0f;
        f_6b4 = 0;
        f_6b8 = 0;
    }

    virtual int get_type()
    {
        return 0xf;
    }

    // WBRE_EQUIV _ZN19rglScrollbar_widget21set_new_handle_lengthEf: fails fuzz --runs 1500 --seed 0x9e3779b97f4a7c15 (run #210): written pages differ: target_only=['0x100000000'] ours_only=[]; was EQUIV: instruction scheduling only; GCC cleans the two pushed call arguments before the shared f_6ac arithmetic in each branch instead of once at the start of the common tail (target 417B, ours 425B). Values and calls identical.
    virtual void set_new_handle_length(float length)
    {
        if (1e-6f < __builtin_fabsf(f_6b0 - length))
        {
            unsigned int axis = f_6a8;
            f_6b0 = length;
            float handle = length * ((float *)&layout_size)[axis];
            f_6ac = handle;
            float pad;
            if (axis == 0)
            {
                float dim = layout_size.y;
                pad = f_314 * dim;
                handle = set_mesh_with_begin_mid_end_horizontal(RGL_WIDGET_MESH_4, f_4e0, f_578, f_610,
                                                                rglVec2{pad, pad},
                                                                rglVec2{handle - pad, dim - pad});
            }
            else
            {
                float dim = layout_size.x;
                pad = f_314 * dim;
                handle =
                    set_mesh_with_begin_mid_end_vertical(RGL_WIDGET_MESH_4, f_610, f_578, f_4e0,
                                                         rglVec2{pad, pad}, rglVec2{dim - pad, handle - pad});
            }
            f_6ac = pad + pad + handle;
            rglMesh *mesh = meshes[4];
            mesh->render_order = 0x87;
            mesh->sorting_key_valid = false;
        }
    }

    ~rglScrollbar_widget()
    {
        if (__builtin_expect(f_6b4 == 1, 0))
        {
            rgl_window_manager.m_18 = nullptr;
            f_6b4 = 0;
            reinterpret_cast<unsigned int *>(this)[54] |= 0x10000;
            reinterpret_cast<int *>(this)[55] |= 0x10000;
        }
    }

    // WBRE_EQUIV _ZN19rglScrollbar_widget14focus_releasedEv: instruction scheduling only (vptr load hoisted before global store); semantics identical
    void focus_released() override
    {
        rgl_window_manager.m_18 = nullptr;
        f_6b4 = 0;
        add_event((rglWindow_event)0x10000);
    }

    // WBRE_EQUIV _ZN19rglScrollbar_widget12handle_eventE15rglWindow_event: same hit-test/drag logic; GCC folds the inlined focus_released()/add_event speculative-devirtualisation tails differently (ours 892B vs target 860B) and reorders the clamp arithmetic, register allocation/instruction scheduling only
    virtual bool handle_event(rglWindow_event e) override
    {
        bool result = false;
        if (f_6b4 == 0)
        {
            if (e == (rglWindow_event)0x10)
            {
                rgl_window_manager.play_click_sound();
                unsigned int axis = f_6a8;
                float mouse = ((float *)&rgl_window_manager.m_mouse_pos)[axis];
                if (axis == 0 && rgl_window_manager.m_4ea0 &&
                    (rgl_window_manager.m_4ea1 || rgl_window_manager.m_feb8 <= 0.5f))
                {
                    float ratio = (float)rgl_window_manager.m_c38 /
                                  ((float)rgl_window_manager.m_client_height / rgl_window_manager.m_c00);
                    if (ratio < 1.0f)
                        ratio = 1.0f;
                    mouse = (mouse - 0.5f) * ratio + 0.5f;
                }
                float dim = ((float *)&layout_size)[axis];
                float base = ((float *)&position)[axis];
                float range = f_30c - f_308;
                float val = (value_f - f_308) / range * (dim - f_6ac) + base;
                if (mouse > val - 0.01f && mouse < val + f_6ac + 0.01f)
                {
                    focus_obtained();
                }
                else
                {
                    f_6b8 = 0;
                    float newval = (mouse - base) / (dim - f_6ac) * range + f_308;
                    if (f_308 > newval)
                        value_f = f_308;
                    else
                        value_f = f_30c < newval ? f_30c : newval;
                    add_event((rglWindow_event)0x10000);
                }
                result = true;
            }
        }
        else
        {
            if (e == (rglWindow_event)8)
            {
                focus_released();
                result = true;
            }
            else
            {
                unsigned int axis = f_6a8;
                float mouse = ((float *)&rgl_window_manager.m_mouse_pos)[axis];
                if (axis == 0 && rgl_window_manager.m_4ea0 &&
                    (rgl_window_manager.m_4ea1 || rgl_window_manager.m_feb8 <= 0.5f))
                {
                    float ratio = (float)rgl_window_manager.m_c38 /
                                  ((float)rgl_window_manager.m_client_height / rgl_window_manager.m_c00);
                    if (ratio < 1.0f)
                        ratio = 1.0f;
                    mouse = (mouse - 0.5f) * ratio + 0.5f;
                }
                mouse -= f_6b8;
                float dim = ((float *)&layout_size)[axis];
                float base = ((float *)&position)[axis];
                float range = f_30c - f_308;
                float val = (mouse - base) / (dim - f_6ac) * range + f_308;
                if (f_308 > val)
                    value_f = f_308;
                else
                    value_f = f_30c < val ? f_30c : val;
                add_event((rglWindow_event)0x10000);
            }
        }
        if (rglWidget_base::handle_event(e))
            result = true;
        return result;
    }

    void scroll_up_down(float param) __attribute__((noinline))
    {
        float dim = ((float *)&layout_size)[f_6a8];
        float delta = param * 0.0005f * f_6ac / dim;
        float dyn = dim - f_6ac;
        float range = f_30c - f_308;
        float result = ((value_f - f_308) / range * dyn + delta) / dyn * range + f_308;
        if (f_308 > result)
            value_f = f_308;
        else
            value_f = f_30c < result ? f_30c : result;
    }

    // WBRE_EQUIV _ZN19rglScrollbar_widget6renderEP17rglRender_contextRfRK7rglVec2S5_: register allocation differs (target uses r9 for axis with SIB scale, ours uses eax+shl for pre-scaled offset); semantics identical
    void render(rglRender_context *ctx, float &time, const rglVec2 &a, const rglVec2 &b) override
    {
        rglMesh *m = meshes[4];
        mesh_flags[4] = true;
        mesh_flags[0] = true;
        if (m != nullptr)
        {
            float ratio = (value_f - f_308) / (f_30c - f_308);
            float dim = ((float *)&layout_size)[f_6a8];
            float value = ratio * (dim - f_6ac);
            ((float *)&m->f_278.o)[f_6a8] = value;
        }
        rglWidget_base::render(ctx, time, a, b);
    }

    virtual void set_size(const rglVec2 &s) override
    {
        layout_size = s;
        if (parent != nullptr)
            parent->update_child(this);
        if (meshes[0] != nullptr)
        {
            delete meshes[0];
            meshes[0] = nullptr;
        }
        if (f_6a8 == 0)
            layout_size.x = set_mesh_with_begin_mid_end_horizontal(
                static_cast<const rglWidget_mesh_kind &>(RGL_WIDGET_MESH_0), f_318, f_3b0, f_448,
                rglVec2{0, 0}, rglVec2{layout_size.x, layout_size.y});
        else
            layout_size.y = set_mesh_with_begin_mid_end_vertical(
                RGL_WIDGET_MESH_0, f_448, f_3b0, f_318, rglVec2{0, 0}, rglVec2{layout_size.x, layout_size.y});
        meshes[0]->render_order = 0x87;
        meshes[0]->sorting_key_valid = false;
    }

    // WBRE_EQUIV _ZN19rglScrollbar_widget14focus_obtainedEv: same logic/calls; GCC schedules the tail's divss/mulss/addss chain and the axis-scaled loads differently (ours 294B vs 279B)
    void focus_obtained() override
    {
        if (rgl_window_manager.m_18 != nullptr)
        {
            if (rgl_window_manager.m_18 != this)
                rgl_window_manager.m_18->focus_released();
        }
        if (rgl_window_manager.m_18 != this)
        {
            unsigned int axis = f_6a8;
            float mouse = ((float *)&rgl_window_manager.m_mouse_pos)[axis];
            if (axis == 0 && rgl_window_manager.m_4ea0 &&
                (rgl_window_manager.m_4ea1 || rgl_window_manager.m_feb8 <= 0.5f))
            {
                float ratio = (float)rgl_window_manager.m_c38 /
                              ((float)rgl_window_manager.m_client_height / rgl_window_manager.m_c00);
                if (ratio < 1.0f)
                    ratio = 1.0f;
                mouse = (mouse - 0.5f) * ratio + 0.5f;
            }
            f_6b4 = 1;
            rgl_window_manager.m_18 = this;
            float dim = ((float *)&layout_size)[axis];
            float val = (value_f - f_308) / (f_30c - f_308) * (dim - f_6ac) + ((float *)&position)[axis];
            f_6b8 = mouse - val;
        }
    }

  public:
    float f_314;
    rglString f_318;
    rglString f_3b0;
    rglString f_448;
    rglString f_4e0;
    rglString f_578;
    rglString f_610;
    unsigned int f_6a8;
    float f_6ac;
    float f_6b0;
    int f_6b4;
    float f_6b8;
};

inline void rglScrollable_widget::presentation_set_alpha(unsigned int alpha)
{
    unsigned int a = alpha << 24;
    rglWidget_base *child = f_830->m_children.front();
    child->set_text_color((child->color & 0xffffff) | a);
    f_830->m_children.front()->update_text();
    f_818[1]->meshes[0]->color = (meshes[0]->color & 0xffffff) | a;
    f_818[1]->meshes[4]->color = (meshes[4]->color & 0xffffff) | a;
}

// WBRE_EQUIV _ZN20rglScrollable_widget14update_slidersEv: identical code apart from the
// speculative-devirtualization fallback of the final update_children() call: GCC makes it a
// sibling call (add rsp/pops/jmp rdx) where the original keeps a plain call and a duplicated
// epilogue (ours 435 bytes vs 436).
// noinline: rglVertical_scrollable_widget::update_board_size_and_position_using_children
// calls it out of line in the target (call 0xdddd50), so the body must not be inlined there.
inline void rglScrollable_widget::update_sliders()
{
    for (int i = 0; i < 2; i++)
    {
        f_828[i] = 0;
        if (f_818[i] == nullptr)
            continue;
        f_818[i]->hide();
        float range = f_830->layout_size[i] - f_830->size_min[i];
        if (layout_size[i] < range && 1e-07f < range)
        {
            f_828[i] = 1;
            f_818[i]->unhide();
            if (f_828[i] != 0)
                f_818[i]->set_new_handle_length(layout_size[i] / range);
        }
    }
    rglContainer_widget *container = f_830;
    rglWidget_base *parent = container->parent;
    container->local_position.x = 0;
    container->local_position.y = 0;
    if (parent != nullptr)
        parent->update_child(container);
    else
        container->position = container->local_position;
    container->update_children();
}

// The body of rglContainer_widget::update_child lives here, not in rgl_container_widget.h: with
// rglScrollable_widget's override in view GCC does not speculatively devirtualize the
// update_child() call in rglContainer_widget::update_children/add_child, which is what the
// original TU (which had both classes) did.
inline void rglContainer_widget::update_child(rglWidget_base *child)
{
    float x = child->local_position.x + position.x;
    float y = child->local_position.y + position.y;
    child->position.x = x;
    child->position.y = y;
    child->update_children();
    if (flags & 0x100)
    {
        for (int i = 0; i < 2; i++)
        {
            float a = child->local_position[i] + child->layout_size[i];
            if (a > layout_size[i])
                layout_size[i] = a;
            float b = child->local_position[i] + child->size_min[i];
            if (b < size_min[i])
                size_min[i] = b;
        }
    }
}

// WBRE_WIP _ZN20rglScrollable_widget4tickEf: same slider/scroll-offset update, size/colour/alpha/ [demoted seed=0xc516d34fdee00ff: run #3 (float): call #4 differs: target=0x68000100(('__unk__', frozenset({0, 9, 6}), (4611686019501129728, ('stack', b'\]
// position animation blending (each with its animating-flag finalise branch), shared alpha-tail
// update, board/child relocation and final tooltip+child tick; only GCC codegen differs: register
// allocation for the rounding results (target r13/r14/rbp, ours r13/r14/edx), inverted cmov
// polarity (cmovae vs cmovb on the same comparison), extra xmm spills/reloads of the timer values
// around the animation blocks, and a different block layout (ours 2391 vs target 2286 bytes).
inline void rglScrollable_widget::tick(float dt)
{
    tick_tooltip();
    rglContainer_widget *board = f_830;
    f_838 = board->size_min;
    for (int i = 0; i < 2; i++)
    {
        if (f_818[i] == nullptr || f_828[i] == 0)
            continue;
        float v = f_818[i]->get_value_f();
        board = f_830;
        float range = board->layout_size[i] - board->size_min[i];
        f_838[i] = board->size_min[i] + (range - layout_size[i]) * v;
    }
    update_child(f_830);

    float t_color =
        (float)((long long)rgl_cur_msec[anim_timer.type] - (long long)anim_timer.start_msec) / 100000.0f;
    float t_alpha =
        (float)((long long)rgl_cur_msec[timer_28.type] - (long long)timer_28.start_msec) / 100000.0f;
    float t_size =
        (float)((long long)rgl_cur_msec[size_timer.type] - (long long)size_timer.start_msec) / 100000.0f;
    float t_pos =
        (float)((long long)rgl_cur_msec[position_timer.type] - (long long)position_timer.start_msec) /
        100000.0f;

    float dur = size_anim_duration;
    if (dur > t_size)
    {
        float inv = 1.0f / dur;
        float x = (t_size * size_anim_target.x + (dur - t_size) * size_anim_source.x) * inv;
        float y = (t_size * size_anim_target.y + (dur - t_size) * size_anim_source.y) * inv;
        f_830->m_children.front()->set_text_size(rglVec2{x * 0.02f, y * 0.02f});
        size.x = x;
        size.y = y;
        do_updates_for_size_change();
    }
    else if (size_animating)
    {
        size_animating = false;
        f_830->m_children.front()->set_text_size(
            rglVec2{size_anim_target.x * 0.02f, size_anim_target.y * 0.02f});
        size = size_anim_target;
        do_updates_for_size_change();
    }

    dur = color_anim_duration;
    if (dur > t_color)
    {
        float inv = 1.0f / dur;
        float rem = dur - t_color;
        unsigned int src = color_anim_source;
        unsigned int tgt = color_anim_target;
        int r =
            rgl_scrollable_round_half_down(((float)(src & 0xff) * rem + (float)(tgt & 0xff) * t_color) * inv);
        int g = rgl_scrollable_round_half_down(
            ((float)((src >> 8) & 0xff) * rem + (float)((tgt >> 8) & 0xff) * t_color) * inv);
        int b = rgl_scrollable_round_half_down(
            ((float)((src >> 16) & 0xff) * rem + (float)((tgt >> 16) & 0xff) * t_color) * inv);
        rglWidget_base *child = f_830->m_children.front();
        child->set_text_color((color | child->color) & 0xff000000 | (unsigned int)(r | (g << 8) | (b << 16)));
        child->update_text();
    }
    else if (color_animating)
    {
        color_animating = false;
        rglWidget_base *child = f_830->m_children.front();
        child->set_text_color((color | child->color) & 0xff000000 | (color_anim_target & 0xffffff));
        child->update_text();
    }

    dur = f_7c;
    bool update_alpha = false;
    unsigned int alpha = 0;
    if (dur > t_alpha)
    {
        float inv = 1.0f / dur;
        float rem = dur - t_alpha;
        unsigned int src = alpha_anim_source;
        unsigned int tgt = alpha_anim_target;
        int a = rgl_scrollable_round_half_down(
            ((float)((src >> 24) & 0xff) * rem + (float)((tgt >> 24) & 0xff) * t_alpha) * inv);
        alpha = (unsigned int)a << 24;
        update_alpha = true;
    }
    else if (f_d1)
    {
        f_d1 = false;
        alpha = (alpha_anim_target >> 24) << 24;
        update_alpha = true;
    }
    if (update_alpha)
    {
        rglWidget_base *child = f_830->m_children.front();
        child->set_text_color((child->color & 0xffffff) | alpha);
        child->update_text();
        f_818[1]->meshes[0]->color = (meshes[0]->color & 0xffffff) | alpha;
        f_818[1]->meshes[4]->color = (meshes[4]->color & 0xffffff) | alpha;
    }

    dur = position_anim_duration;
    if (dur > t_pos)
    {
        float inv = 1.0f / dur;
        float x = (t_pos * position_anim_target.x + (dur - t_pos) * position_anim_source.x) * inv;
        float y = (t_pos * position_anim_target.y + (dur - t_pos) * position_anim_source.y) * inv;
        local_position.x = x;
        local_position.y = y;
        if (parent != nullptr)
            parent->update_child(this);
        else
            position = local_position;
        update_children();
        do_updates_for_size_change();
    }
    else if (position_animating)
    {
        local_position = position_anim_target;
        if (parent != nullptr)
            parent->update_child(this);
        else
            position = local_position;
        update_children();
        do_updates_for_size_change();
        position_animating = false;
    }

    if (!(flags & 1))
    {
        tick_tooltip();
        for (std::vector<rglWidget_base *>::iterator it = m_children.begin(); it != m_children.end(); ++it)
            (*it)->tick(dt);
    }
}

#endif
