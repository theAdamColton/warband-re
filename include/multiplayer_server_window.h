// Multiplayer_server_window: the multiplayer server window. Inherits Game_window.

#ifndef WBRE_MULTIPLAYER_SERVER_WINDOW_H
#define WBRE_MULTIPLAYER_SERVER_WINDOW_H

#include <ctime>

#include "game.h"
#include "game_screen.h"
#include "game_window.h"
#include "mission.h"
#include "mob_kind.h"
#include "multiplayer_data.h"
#include "presentation_container.h"
#include "presentation_manager.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_popup.h"
#include "../src/rgl/rgl_resource_manager.h"

// Out-of-line in the original TU (widget_create.cpp); declared here so this
// header does not pull in widget_create.h's inline definition and inline it.
rglPopup *widget_create_root_window(rglString const &name, bool with_mesh);

extern void *cur_presentation_container;
extern unsigned long rgl_cur_msec[];
extern char cur_meta_mission[];

extern "C" int mbnet_initialize();

class Meeting_redirector
{
  public:
    void redirect(bool &result);
};

extern Meeting_redirector meeting_redirector;

class Multiplayer_server_window : public Game_window
{
  public:
    ~Multiplayer_server_window()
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

    bool full_screen()
    {
        return true;
    }

    // WBRE_EQUIV _ZN25Multiplayer_server_window5checkEf: fails fuzz --runs 1500 --seed 0x3c6ef372fe94f82a (run #306): written pages differ: target_only=['0x10000a000', '0x10000c000']; was EQUIV: same tick/elapsed guard, container clear,
    // conv-queue 0xf presentation init or redirect/active-window choice, host-start network path,
    // encounter setup, battle-scene/window-reset globals and start_server error; GCC places the
    // network arm as the out-of-line block (target keeps it fallthrough) and assigns registers
    // differently, so only branch layout and codegen differ.
    void check(float dt)
    {
        m_presentation.tick(dt);
        float elapsed = (float)((long)rgl_cur_msec[m_presentation.m_20] - m_presentation.m_28) / 100000.0f;
        if (elapsed > m_presentation.m_30)
        {
            cur_presentation_container = 0;
            m_presentation.m_8 = m_presentation.m_0;
            if (m_presentation.m_38)
                m_presentation.m_38->clear_all();

            if (cur_game->conv_end == cur_game->conv_begin || *(int *)(cur_game->conv_end - 8) != 0xf)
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
                int window_id = *(int *)(cur_game->conv_end - 4);
                m_8 = window_id;
                cur_game->conv_end -= 8;
                m_presentation.init(m_root, window_id, 0);
            }
        }
        else if (*(char *)((char *)&multiplayer_data + 0xfdb2d0))
        {
            if (!*(bool *)((char *)&network_manager + 0x58))
            {
                mbnet_initialize();
                *(bool *)((char *)&network_manager + 0x58) = true;
            }

            while (network_manager.network_thread_active())
            {
                struct timespec delay;
                delay.tv_sec = 0;
                delay.tv_nsec = 10000000;
                nanosleep(&delay, 0);
            }

            ((Server_network *)((char *)&network_manager + 0xf0))->reset();

            if ((unsigned)(basic_game.mode - 2) <= 1)
            {
                vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
                *(int *)((char *)&multiplayer_data + 0xfdb2c0) = (vc_rand_seed >> 0x10) & 0x7fff;
            }

            multiplayer_data.init_for_new_map();

            *(int *)(cur_meta_mission + 0x15c) = 0;
            *(int *)(cur_meta_mission + 0x154) = *(int *)((char *)&multiplayer_data + 0xfdb2b8);
            *(int *)(cur_meta_mission + 0x158) = *(int *)((char *)&multiplayer_data + 0xfdb2a8);

            cur_mission->start_new_party_encounter_mission(
                *(int *)((char *)&multiplayer_data + 0xfdb2b8),
                *(int *)((char *)&multiplayer_data + 0xfdb2a8), 0, *(int *)(cur_meta_mission + 0x1c),
                (int *)cur_meta_mission, *(int *)(cur_meta_mission + 0x24),
                *(int *)(cur_meta_mission + 0x138));

            int encounter_no = *(int *)(cur_meta_mission + 0x2c0);
            *(int *)((char *)cur_mission + 0xa6d0) = encounter_no;
            *(int *)(cur_meta_mission + 0x2c0) = encounter_no + 1;

            cur_mission->setup_battle_scene();

            *(char *)((char *)&basic_game + 0x78c1) = 0;
            *(float *)((char *)&rgl_window_manager + 0x4e40) = 0.5f;
            *(float *)((char *)&rgl_window_manager + 0x4e44) = 0.65f;
            *(float *)((char *)&rgl_window_manager + 0x4e48) = 0.017f;
            *(float *)((char *)&rgl_window_manager + 0x4e4c) = 0.017f;
            *(char *)((char *)&rgl_window_manager + 0x4e50) = 0;
            rgl_window_manager.m_tutorial_message_bg.clear();

            *(char *)((char *)cur_mission + 0xcd91) = 1;
            Game_window *window = game_screen.window(10);
            window->reset();
            *(int *)((char *)window + 0x1c) = 100;
            game_screen.set_active_window(10);

            if (!network_manager.start_server())
                rgl_error("Server could not be started due to a network error. Quitting...");
        }
    }

  private:
    // WBRE_EQUIV _ZN25Multiplayer_server_window13create_windowEv: identical calls, field stores,
    // branches and values; our GCC assigns the two rglString temporaries to swapped stack slots and
    // picks a different register allocation around the presentation re-indexing (temp slot / register
    // scheduling only).
    void create_window()
    {
        rgl_window_manager.clear_all();
        m_root = widget_create_root_window(rglString("multiplayer_server"), false);

        multiplayer_data.init_server_name();

        rglPopup *root = m_root;
        if (presentation_manager.field_1c >= 0)
        {
            m_presentation.m_40 = -1;
            m_presentation.m_18 = presentation_manager.field_1c;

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
