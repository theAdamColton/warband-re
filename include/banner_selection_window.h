// Banner_selection_window: the banner selection dialog. Inherits Game_window.

#ifndef WBRE_BANNER_SELECTION_WINDOW_H
#define WBRE_BANNER_SELECTION_WINDOW_H

#include "game.h"
#include "game_screen.h"
#include "game_window.h"
#include "mob_kind.h"
#include "multiplayer_data.h"
#include "presentation_container.h"
#include "presentation_manager.h"
#include "../src/rgl/rgl_container_widget.h"
#include "../src/rgl/rgl_popup.h"
#include "rgl_window_manager.h"

rglPopup *widget_create_root_window(rglString const &name, bool with_mesh);

extern void *cur_presentation_container;
extern unsigned long rgl_cur_msec[];

class Banner_selection_window : public Game_window
{
  public:
    ~Banner_selection_window()
    {
        void *old = m_presentation.m_0;
        cur_presentation_container = 0;
        m_presentation.m_8 = old;
        if (old != 0)
            delete old;
    }

    void deactivate()
    {
        rgl_window_manager.clear_all();
    }

    void activate()
    {
        create_window();
    }

    // WBRE_EQUIV _ZN23Banner_selection_window5checkEf: identical calls, field stores, branches and
    // values (elapsed guard, presentation reset, container clear_all, conv dispatch);
    // GCC inverts the elapsed-guard polarity, tail-merges the three epilogues into one and
    // fully devirtualises clear_all, so only block layout differs.
    void check(float dt)
    {
        m_presentation.tick(dt);
        float elapsed = (float)((long)rgl_cur_msec[m_presentation.m_20] - m_presentation.m_28) / 100000.0f;
        if (elapsed > m_presentation.m_30)
        {
            cur_presentation_container = 0;
            m_presentation.m_8 = m_presentation.m_0;
            if (m_presentation.m_38 != 0)
                m_presentation.m_38->clear_all();
            long long pending = cur_game->conv_end - cur_game->conv_begin;
            if ((pending >> 3) != 0 && *(int *)(cur_game->conv_end - 8) == 0xf)
            {
                int window_id = *(int *)(cur_game->conv_end - 4);
                cur_game->conv_end -= 8;
                m_8 = window_id;
                m_presentation.init(m_150, window_id, 0);
            }
            else
                game_screen.set_active_window(0x19);
        }
    }

    bool full_screen()
    {
        return true;
    }

  private:
    // WBRE_EQUIV _ZN23Banner_selection_window13create_windowEv: identical calls, field stores, branches
    // and values; GCC schedules the rglString temporaries into swapped stack slots, reorders the m_1c /
    // f_3c8 stores and the container update_children loop (different iterator register), and lays the
    // cold block out at a different offset (register allocation / basic-block scheduling only).
    void create_window()
    {
        rgl_window_manager.clear_all();
        m_150 = widget_create_root_window(rglString("banner_selection"), false);
        rglPopup *root = m_150;

        *(int *)((char *)multiplayer_data.m_8 + (long)multiplayer_data.m_0 * 0x118 + 0x9c) = -1;

        if (presentation_manager.field_20 >= 0)
        {
            m_presentation.m_40 = -1;
            m_presentation.m_18 = presentation_manager.field_20;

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

        if (m_presentation.m_18 < 0 || m_150->meshes[0] == 0)
        {
            typedef void (*set_mesh_fn)(rglWidget_base *, rglWidget_mesh_kind, rglMesh *);
            set_mesh_fn set_mesh = ((set_mesh_fn *)(*(void ***)m_150))[0x120 / sizeof(void *)];
            rglString mesh_name("load_window");
            set_mesh(m_150, RGL_WIDGET_MESH_0, rgl_rm.get_mesh(mesh_name)->create_copy());
        }
    }

    rglPopup *m_150;                       // 0x150
    Presentation_container m_presentation; // 0x158
    rglContainer_widget *m_190;            // 0x190
};

#endif
