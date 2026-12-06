#ifndef WBRE_SELECTION_WINDOW_H
#define WBRE_SELECTION_WINDOW_H

#include "../src/rgl/rgl_container_widget.h"
#include "../src/rgl/rgl_popup.h"
#include "../src/rgl/rgl_resource_manager.h"
#include "../src/rgl/rgl_widget.h"
#include "game_screen.h"
#include "game_window.h"
#include "rgl_window_manager.h"
#include "widget_create.h"

class Selection_window : public Game_window
{
  public:
    ~Selection_window() {}

    virtual bool full_screen()
    {
        return false;
    }

    virtual void deactivate()
    {
        rgl_window_manager.m_4e99 = true;
    }

    // Slot casts keep the virtual calls plain indirect calls (the original did not
    // see the derived overrides from this TU).
    typedef void (*void_fn)(rglWidget_base *);
    typedef void (*vec_fn)(rglWidget_base *, const rglVec2 &);
    typedef void (*set_mesh_fn)(rglWidget_base *, rglWidget_mesh_kind, rglMesh *);
    typedef void (*set_text_fn)(rglWidget_base *, const rglString &);
    typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);

    // WBRE_EQUIV _ZN16Selection_window8activateEv: same statements, calls, order and constants as the
    // target; GCC 5.4 keeps the popup pointer reloaded from m_150 instead of cached in rbp, lays the
    // frame 0x10 bytes smaller (0x168 vs 0x178) so every rglString/rglVec2 temp shifts by 0x10, and
    // rotates the button loop's (6 - n + i) computation. Not equivalence-checkable: the runner only
    // executes 1/25 target blocks here (the mocked window-manager/rgl_rm environment faults right
    // after rglContainer_widget's constructor), as with Group_window::activate.
    virtual void activate()
    {
        m_150 = new rglPopup(rglString("selection"));
        rglVec2 pos{0.25f, 0.2f};
        rglVec2 size{0.5f, 0.44f};
        m_150->local_position = pos;
        if (m_150->parent)
            m_150->parent->update_child(m_150);
        else
            m_150->position = m_150->local_position;
        void **v150 = *(void ***)m_150;
        ((void_fn)v150[0xe8 / sizeof(void *)])(m_150);
        ((vec_fn)v150[0xf0 / sizeof(void *)])(m_150, size);
        rglMesh *mesh = rgl_rm.get_mesh(rglString("message_window"))->create_copy();
        ((set_mesh_fn)v150[0x120 / sizeof(void *)])(m_150, RGL_WIDGET_MESH_0, mesh);

        m_160 = new rglWidget_base();
        m_160->set_position(rglVec2{0.05f, 0.29f});
        void **v160 = *(void ***)m_160;
        ((vec_fn)v160[0xf0 / sizeof(void *)])(m_160, rglVec2{0.1f, 0.1f});
        ((set_text_fn)v160[0x198 / sizeof(void *)])(m_160, m_20);
        ((add_child_fn)v150[0x1e8 / sizeof(void *)])(m_150, m_160);

        int n = m_19c;
        for (int i = 0; i < 6; i++)
            m_168[i] = 0;
        for (int i = 0; i < n; i++)
            m_168[i] = create_longer_button(m_150, m_240[i], 0.05f, 0.3f - (6 - n + i) * 0.05f, 0.04f);

        rgl_window_manager.m_4e98 = true;
        rgl_window_manager.m_popups.push_back(m_150);
        m_1a0 = rgl_window_manager.m_mouse_visible;
    }

    // WBRE_EQUIV _ZN16Selection_window5checkEf: target speculatively devirtualizes
    // w->get_event() (vtable[0xb8] guard + inlined base body) and schedules the store of
    // the masked events word before the shift; ours shifts first. Identical logic.
    virtual void check(float dt)
    {
        int n = m_19c;
        if (n > 0)
        {
            int sel = -1;
            for (int i = 0; i < m_19c; i++)
            {
                rglWidget_base *w = m_168[i];
                if (w != 0)
                {
                    if (w->get_event((rglWindow_event)0x10000))
                        sel = i;
                }
            }
            if (sel != -1)
            {
                m_198 = sel;
                game_screen.pop_active_window();
            }
        }
    }

  protected:
    rglPopup *m_150; // 0x150
    char pad_158[0x160 - 0x158];
    rglWidget_base *m_160;    // 0x160
    rglWidget_base *m_168[6]; // 0x168 selection buttons
    int m_198;                // 0x198
    int m_19c;                // 0x19c number of buttons
    bool m_1a0;               // 0x1a0
    char pad_1a1[0x1a8 - 0x1a1];
    rglString m_1a8;
    rglString m_240[6];
};

#endif
