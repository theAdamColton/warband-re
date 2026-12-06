// Quit_ads_window: the quit ads window. Inherits Game_window.

#ifndef WBRE_QUIT_ADS_WINDOW_H
#define WBRE_QUIT_ADS_WINDOW_H

#include "game_window.h"
#include "presentation_container.h"
#include "presentation_manager.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_container_widget.h"
#include "../src/rgl/rgl_popup.h"

extern void *cur_presentation_container;
extern unsigned char quit_application;
extern unsigned long rgl_cur_msec[];

class Quit_ads_window : public Game_window
{
  public:
    ~Quit_ads_window()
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
            quit_application = 1;
    }

    void deactivate()
    {
        rgl_window_manager.clear_all();
    }

    void activate()
    {
        create_window();
    }

    bool full_screen()
    {
        return true;
    }

  private:
    // WBRE_EQUIV _ZN15Quit_ads_window13create_windowEv: identical calls, field offsets, values, branch
    // structure and side effects (clear_all, new rglPopup, root nudged/update_children/set_size, the
    // presentation container block, the "load_window" fallback mesh, the three window-manager flags and
    // the popup emplace_back); our GCC spills the root pointer to a stack slot instead of keeping it in
    // rbp, picks different registers for the two child loops, swaps the two rglString temporaries and
    // lays the cold blocks out at different offsets (register allocation / block layout only).
    void create_window()
    {
        rgl_window_manager.clear_all();
        m_root = new rglPopup(rglString("quit_ads"));
        rglPopup *root = m_root;
        {
            rglWidget_base *parent = root->parent;
            root->local_position.x = -0.001f;
            root->local_position.y = -0.001f;
            if (parent != 0)
                parent->update_child(root);
            else
                root->position = root->local_position;
            root->update_children();
        }
        rglVec2 window_size{1.002f, 0.752f};
        root->set_size(window_size);

        if (presentation_manager.field_14 >= 0)
        {
            m_presentation.m_40 = -1;
            m_presentation.m_18 = presentation_manager.field_14;

            rglString container_name = root->m_318 + rglString("_presentation");
            rglContainer_widget *container = new rglContainer_widget(container_name);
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

        if (m_presentation.m_18 < 0)
        {
            typedef void (*set_mesh_fn)(rglWidget_base *, rglWidget_mesh_kind, rglMesh *);
            set_mesh_fn set_mesh = ((set_mesh_fn *)(*(void ***)root))[0x120 / sizeof(void *)];
            rglString mesh_name("load_window");
            set_mesh(root, RGL_WIDGET_MESH_0, rgl_rm.get_mesh(mesh_name)->create_copy());
        }

        rgl_window_manager.m_4ea1 = true;
        rgl_window_manager.m_4ea2 = true;
        rgl_window_manager.m_4e98 = true;
        rgl_window_manager.m_popups.emplace_back(root);
    }

    rglPopup *m_root;                      // 0x150
    Presentation_container m_presentation; // 0x158
};

#endif
