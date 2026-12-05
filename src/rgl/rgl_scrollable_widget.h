// rglScrollable_widget, rglTable_widget, rglScrollbar_widget: scrollable UI widgets.

#ifndef WBRE_RGL_SCROLLABLE_WIDGET_H
#define WBRE_RGL_SCROLLABLE_WIDGET_H

#include <vector>

#include "rgl_container_widget.h"
#include "rgl_entity.h"
#include "rgl_widget.h"

#include "../../include/rgl_window_manager.h"

class rglScrollbar_widget;

class rglTable_row : public rglContainer_widget
{
  public:
    virtual ~rglTable_row() {}
    void set_selected(bool const &selected);
    void set_alternating_style(bool const &alternating);

    char pad_3cc[0x3d0 - 0x3cc];
    bool f_3d0; // 0x3d0
};

class rglScrollable_widget : public rglContainer_widget
{
  public:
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
            child->position.x -= f_838;
            child->position.y -= f_83c;
        }
        child->update_children();
    }

    void presentation_set_alpha(unsigned int alpha);
    void update_sliders() __attribute__((noinline));
    void do_updates_for_size_change();

  public:
    char pad_3cc[0x818 - 0x3cc];
    rglScrollbar_widget *f_818[2]; // 0x818
    int f_828[2];                  // 0x828
    rglContainer_widget *f_830;    // 0x830
    float f_838;                   // 0x838
    float f_83c;                   // 0x83c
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
            f_1770[i]->set_selected(i == v);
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

  private:
    char pad_3cc[0x3d0 - 0x3cc];
    rglScrollable_widget *f_3d0; // 0x3d0
    char pad_3d8[0x1770 - 0x3d8];
    std::vector<rglTable_row *> f_1770; // 0x1770
};

class rglScrollbar_widget : public rglWidget_base
{
  public:
    rglScrollbar_widget()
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

    // WBRE_EQUIV _ZN19rglScrollbar_widget21set_new_handle_lengthEf: instruction scheduling only; GCC cleans the two pushed call arguments before the shared f_6ac arithmetic in each branch instead of once at the start of the common tail (target 417B, ours 425B). Values and calls identical.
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

  private:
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

#endif
