// Reconstructed Presentation_window: a full-screen presentation window that
// clears all windows on deactivate and runs a presentation script container.

#ifndef WBRE_PRESENTATION_WINDOW_H
#define WBRE_PRESENTATION_WINDOW_H

#include "game.h"
#include "game_screen.h"
#include "game_window.h"
#include "mob_kind.h"
#include "presentation_container.h"
#include "presentation_manager.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_container_widget.h"
#include "../src/rgl/rgl_popup.h"

// Out-of-line in the original TU (widget_create.cpp); declared here so this
// header does not pull in widget_create.h's inline definition and inline it.
rglPopup *widget_create_root_window(rglString const &name, bool with_mesh);

extern void *cur_presentation_container;
extern unsigned long rgl_cur_msec[];
extern char cur_meta_mission[];

class Meeting_redirector
{
  public:
    void redirect(bool &result);
};

extern Meeting_redirector meeting_redirector;

class Presentation_window : public Game_window
{
  public:
    ~Presentation_window()
    {
        void *old = m_presentation.m_0;
        cur_presentation_container = 0;
        m_presentation.m_8 = old;
        if (old != 0)
            delete old;
    }

    // WBRE_EQUIV _ZN19Presentation_window8activateEv: same clear_all/root-window calls, container construction, field stores, virtual dispatch (set_size / update_child / add_child / set_mesh) and trigger tick; our GCC inlines the rglContainer_widget and rglString temporaries and reorders/schedules the blocks (only codegen differs)
    void activate()
    {
        rgl_window_manager.clear_all();
        m_150 = widget_create_root_window(rglString("presentation"), false);
        rglPopup *root = m_150;
        int window_id = m_8;

        if (window_id < 0)
            return;

        m_presentation.m_40 = -1;
        m_presentation.m_18 = window_id;

        rglContainer_widget *container = new rglContainer_widget(root->m_318 + rglString("_presentation"));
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

    bool full_screen()
    {
        return true;
    }

    void deactivate()
    {
        rgl_window_manager.clear_all();
    }

    // WBRE_WIP _ZN19Presentation_window5checkEf: identical calls, field stores, branches, comparison chain and virtual reset dispatch; only basic-block order/scheduling and the hoisted conv_end-8 pointer differ (our GCC tail-merges the epilogues and reorders the type-comparison bodies) [demoted seed=0x9825d0e625b7e851: run #49 (m8:0x40f3fd8=ptr): memory write differs at 0x4801c008: target=0200000001000000 vs ours=0100000001000000]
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
        else
        {
            if (((cur_game->conv_end - cur_game->conv_begin) >> 3) == 0)
                return;

            int type = *(int *)(cur_game->conv_end - 8);
            if (type == 0xf)
            {
                ((Presentation_window *)game_screen.window(0x16))->m_8 = *(int *)(cur_game->conv_end - 4);
                cur_game->conv_end -= 8;
                game_screen.set_active_window(0x16);
            }
            else if (type == 0x12)
            {
                cur_game->conv_end -= 8;
                ((Presentation_window *)game_screen.window(0x12))->m_1c =
                    ((Presentation_window *)game_screen.window(0x16))->m_1c;
                game_screen.set_active_window(0x12);
            }
            else if (type == 0x10)
            {
                cur_game->conv_end -= 8;
                ((Presentation_window *)game_screen.window(0x15))->m_1c =
                    ((Presentation_window *)game_screen.window(0x16))->m_1c;
                game_screen.set_active_window(0x15);
            }
            else if (type == 3)
            {
                ((Presentation_window *)game_screen.window(7))->m_1c =
                    ((Presentation_window *)game_screen.window(0x16))->m_1c;
                ((Presentation_window *)game_screen.window(7))->m_18 = *(int *)((char *)cur_game + 0x14468);
                ((Presentation_window *)game_screen.window(7))->m_8 = 4;
                cur_game->conv_end -= 8;
                game_screen.set_active_window(7);
            }
            else if (type == 4)
            {
                ((Presentation_window *)game_screen.window(7))->m_1c =
                    ((Presentation_window *)game_screen.window(0x16))->m_1c;
                ((Presentation_window *)game_screen.window(7))->m_18 = *(int *)((char *)cur_game + 0x14468);
                ((Presentation_window *)game_screen.window(7))->m_8 = 2;
                cur_game->conv_end -= 8;
                game_screen.set_active_window(7);
            }
            else if (type == 0xb || type == 0xc)
            {
                Presentation_window *window = (Presentation_window *)game_screen.window(0xb);
                window->m_18 = *(int *)((char *)cur_game + 0x14468);
                window->m_1c = ((Presentation_window *)game_screen.window(0x16))->m_1c;
                cur_game->conv_end -= 8;
                // An emptied queue leaves the default 2; otherwise 2 only when the next entry is
                // another 0xb (a chain), 1 when it is a different kind.
                if (((cur_game->conv_end - cur_game->conv_begin) >> 3) == 0 ||
                    *(int *)(cur_game->conv_end - 8) == 0xb)
                    window->m_8 = 2;
                else
                    window->m_8 = 1;
                window->reset();
                game_screen.set_active_window(0xb);
            }
            else if (type == 0xd)
            {
                *(int *)(cur_meta_mission + 0x3c) |= 8;
                cur_game->conv_end = cur_game->conv_begin;
                bool b;
                meeting_redirector.redirect(b);
            }
            else if (type == 0xe)
            {
                cur_game->conv_end = cur_game->conv_begin;
                *(int *)(cur_meta_mission + 0x3c) |= 0x800;
                bool b;
                meeting_redirector.redirect(b);
            }
            else if (type == 0x13)
            {
                cur_game->conv_end -= 8;
                ((Presentation_window *)game_screen.window(0xf))->m_1c =
                    ((Presentation_window *)game_screen.window(0x16))->m_1c;
                game_screen.set_active_window(0xf);
            }
            else if (type == 0x14)
            {
                cur_game->conv_end -= 8;
                ((Presentation_window *)game_screen.window(0xd))->m_1c =
                    ((Presentation_window *)game_screen.window(0x16))->m_1c;
                game_screen.set_active_window(0xd);
            }
        }
    }

  private:
    rglPopup *m_150;                       // 0x150
    Presentation_container m_presentation; // 0x158
};

#endif
