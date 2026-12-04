// rglScrollable_widget, rglTable_widget, rglScrollbar_widget: scrollable UI widgets.

#ifndef WBRE_RGL_SCROLLABLE_WIDGET_H
#define WBRE_RGL_SCROLLABLE_WIDGET_H

#include <vector>

#include "rgl_container_widget.h"
#include "rgl_entity.h"
#include "rgl_widget.h"

#include "../../include/rgl_window_manager.h"

class rglTable_row : public rglContainer_widget
{
  public:
    virtual ~rglTable_row() {}
    void set_selected(bool const &selected);
};

class rglScrollable_widget : public rglWidget_base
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

    void presentation_set_alpha(unsigned int alpha)
    {
        unsigned int a = alpha << 24;
        rglWidget_base *child = f_830->m_children.front();
        child->set_text_color((child->color & 0xffffff) | a);
        f_830->m_children.front()->update_text();
        f_820->meshes[0]->color = (meshes[0]->color & 0xffffff) | a;
        f_820->meshes[4]->color = (meshes[4]->color & 0xffffff) | a;
    }

  public:
    char pad_314[0x820 - 0x314];
    rglWidget_base *f_820; // 0x820
    char pad_828[2];
    rglContainer_widget *f_830; // 0x830
    float f_838;                // 0x838
    float f_83c;                // 0x83c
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
        rglWidget_base *inner = sw->f_820;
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
    virtual int get_type()
    {
        return 0xf;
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

    void scroll_up_down(float param)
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

    // focus_obtained: not yet matching (register allocation differs)

  private:
    rglString f_318;
    rglString f_3b0;
    rglString f_448;
    rglString f_4e0;
    rglString f_578;
    rglString f_610;
    unsigned int f_6a8;
    float f_6ac;
    char pad_6b0[4];
    int f_6b4;
    float f_6b8;
};

#endif
