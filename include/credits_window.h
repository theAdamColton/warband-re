#ifndef WBRE_CREDITS_WINDOW_H
#define WBRE_CREDITS_WINDOW_H

#include "game_window.h"
#include "game_screen.h"
#include "mob_kind.h"
#include "presentation_container.h"
#include "presentation_manager.h"
#include "rgl_sound_manager.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_popup.h"

// Out-of-line in the original TU (widget_create.cpp); declared here so this header
// does not pull in widget_create.h's inline definition and inline it.
rglPopup *widget_create_root_window(rglString const &name, bool with_mesh);

extern void *cur_presentation_container;
extern unsigned long rgl_cur_msec[];

class Meeting_redirector
{
  public:
    void redirect(bool &result);
};

extern Meeting_redirector meeting_redirector;

class Credits_window : public Game_window
{
  public:
    ~Credits_window()
    {
        void *old = m_presentation.m_0;
        cur_presentation_container = 0;
        m_presentation.m_8 = old;
        if (old != 0)
            delete old;
    }

    void check(float dt)
    {
        m_presentation.tick(dt);
        float elapsed = (float)((long)rgl_cur_msec[m_presentation.m_20] - m_presentation.m_28) / 100000.0f;
        if (elapsed > m_presentation.m_30)
        {
            if (m_1c == 100)
            {
                bool b;
                meeting_redirector.redirect(b);
            }
            else
                game_screen.set_active_window(m_1c);
        }
    }

    bool full_screen()
    {
        return true;
    }

    void deactivate()
    {
        rgl_window_manager.clear_all();
    }

    void activate()
    {
        rgl_sound_manager.set_mood(0x400000);
        create_window();
    }

  private:
    // WBRE_EQUIV _ZN14Credits_window13create_windowEv: identical calls, field stores, branches and
    // values; our GCC assigns the two rglString temporaries to swapped stack slots (constructs
    // _presentation at rsp and the operator+ result at rsp+0xa0, target the other way round), picks a
    // different register allocation around the presentation item re-indexing and lays the cold block out
    // at a different offset (temp slot / register scheduling only).
    void create_window()
    {
        rgl_window_manager.clear_all();
        m_root = widget_create_root_window(rglString("credits"), false);
        rglPopup *root = m_root;

        if (presentation_manager.field_14 >= 0)
        {
            m_presentation.m_40 = -1;
            m_presentation.m_18 = presentation_manager.field_14;

            rglContainer_widget *container =
                new rglContainer_widget(root->m_318 + rglString("_presentation"));
            m_presentation.m_38 = container;

            container->set_size(root->layout_size);
            container->local_position = root->position;
            if (container->parent)
                container->parent->update_child(container);
            else
                container->position = container->local_position;
            container->update_children();

            m_presentation.m_1c = *(int *)((char *)&presentation_manager.items[m_presentation.m_18] + 0x98);
            container->f_3c8 = 100.0f;
            {
                typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
                add_child_fn add_child = ((add_child_fn *)(*(void ***)root))[0x1e8 / sizeof(void *)];
                add_child(root, container);
            }

            int mesh_id = *(int *)((char *)&presentation_manager.items[m_presentation.m_18] + 0xb8);
            if (mesh_id > 0)
            {
                typedef void (*set_mesh_fn)(rglWidget_base *, rglWidget_mesh_kind, rglMesh *);
                set_mesh_fn set_mesh = ((set_mesh_fn *)(*(void ***)container))[0x120 / sizeof(void *)];
                set_mesh(container, RGL_WIDGET_MESH_0, game_mesh_manager.get_mesh_via_copy(mesh_id));
            }

            cur_presentation_container = &m_presentation;
            m_presentation.m_28 = rgl_cur_msec[m_presentation.m_20];
            ((Simple_trigger_list *)((char *)&presentation_manager.items[m_presentation.m_18] + 0xa0))
                ->tick(-0x3c);
        }

        if (m_presentation.m_18 < 0 || m_root->meshes[0] == 0)
        {
            typedef void (*set_mesh_fn)(rglWidget_base *, rglWidget_mesh_kind, rglMesh *);
            set_mesh_fn set_mesh = ((set_mesh_fn *)(*(void ***)m_root))[0x120 / sizeof(void *)];
            rglString mesh_name("load_window");
            set_mesh(m_root, RGL_WIDGET_MESH_0, rgl_rm.get_mesh(mesh_name)->create_copy());
        }
    }

    rglPopup *m_root;                      // 0x150
    Presentation_container m_presentation; // 0x158
};

#endif
