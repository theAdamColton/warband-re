// Presentation_container: embedded container for presentation widgets.

#ifndef WBRE_PRESENTATION_CONTAINER_H
#define WBRE_PRESENTATION_CONTAINER_H

#include <cmath>
#include <cstddef>
#include <new>
#include <utility>
#include <vector>

#include "basic_game.h"
#include "mob_kind.h"
#include "presentation_manager.h"
#include "../src/rgl/rgl_image_button_widget.h"
#include "../src/rgl/rgl_image_widget.h"
#include "../src/rgl/rgl_ini_file.h"
#include "../src/rgl/rgl_listbox.h"
#include "../src/rgl/rgl_popup.h"
#include "../src/rgl/rgl_resource_manager.h"
#include "../src/rgl/rgl_scrollable_widget.h"
#include "../src/rgl/rgl_combo_button.h"
#include "../src/rgl/rgl_simple_button.h"
#include "../src/rgl/rgl_slider_widget.h"
#include "../src/rgl/rgl_string.h"
#include "../src/rgl/rgl_text_box.h"
#include "../src/rgl/rgl_widget.h"

extern template void std::vector<rglWidget_base *>::emplace_back<rglWidget_base *>(rglWidget_base *&&);

// One meshes.txt record (0x168 bytes): the mesh name, its cached mesh, a flags
// int, a highlight name and the translate/rotate/scale transforms.
struct Game_mesh_entry
{
    rglString name;      // 0x00
    rglMesh *mesh;       // 0x98 cached rglResource_manager::get_mesh result
    int flags;           // 0xa0
    rglString highlight; // 0xa8
    float translate_x;   // 0x140
    float translate_y;   // 0x144
    float translate_z;   // 0x148
    float rotate_x;      // 0x14c
    float rotate_y;      // 0x150
    float rotate_z;      // 0x154
    float scale_x;       // 0x158
    float scale_y;       // 0x15c
    float scale_z;       // 0x160
    char pad_164[4];     // 0x164
};

class Game_mesh_manager
{
  public:
    rglMesh *get_mesh_via_copy(int mesh_id);

    // WBRE_EQUIV _ZN17Game_mesh_managerD2Ev: same body as the D1 alias; identical codegen difference.
    // WBRE_EQUIV _ZN17Game_mesh_managerD1Ev: identical null check, count cookie read, reverse
    // rglString destruction (highlight then name per entry) and delete of the block; only codegen
    // differs: the target keeps this in r12 and compares the reloaded member against the saved
    // current element with three pushes, while our GCC keeps this in rbp, pre-decrements the
    // iterator and aligns the frame with sub rsp, 8 (register allocation / loop rotation only).
    ~Game_mesh_manager()
    {
        if (mesh_entries == 0)
            return;
        Game_mesh_entry *entries = mesh_entries;
        // The array was allocated with a leading count cookie (new[]-style block).
        long count = ((long *)entries)[-1];
        Game_mesh_entry *e = entries + count;
        if (e != entries)
        {
            do
            {
                e -= 1;
                e->highlight.~rglString();
                e->name.~rglString();
            } while (e != mesh_entries);
        }
        operator delete[]((char *)e - 8);
    }

    Game_mesh_entry *mesh_entries; // 0x00
    int mesh_count;                // 0x08
};

extern Game_mesh_manager game_mesh_manager;

class rglMaterial;
class Tableau_manager
{
  public:
    rglMesh *create_tableau_mesh(int const &, int const &);
    rglMaterial *get_tableau_material(int const &, int const &);
};
extern Tableau_manager tableau_manager;

extern void *cur_presentation_container;
extern unsigned long rgl_cur_msec[];
extern rglIni_file game_variables_ini;

class Presentation_container
{
  public:
    // WBRE_EQUIV _ZN22Presentation_container4tickERKf: identical control flow, field offsets, values and
    // call sequence (trigger list tick, fmodf clamp, the wheel-nearest-scrollable search with its
    // scroll_up_down/add_event tail, the f_198 deform-time clamp walk and the six get_event dispatches
    // with their type sub-dispatch); only codegen differs -- our GCC loads the get_event vtable slot
    // once per child into r14 and reuses it across the six calls (the target reloads [rdi]/[rax+0xb8]
    // per call), keeps the vector end in r12/rbx instead of reloading [r12]/[r12+8] each iteration,
    // uses five callee-saved pushes plus r14/r15 where the target uses four, and lays the cold
    // event/trigger blocks out in a different order (register allocation / block layout only).
    void tick(float const &dt) __attribute__((noinline))
    {
        if (m_18 < 0)
            return;

        Simple_trigger_list *triggers =
            (Simple_trigger_list *)((char *)&presentation_manager.items[m_18] + 0xa0);
        long long elapsed = (long long)rgl_cur_msec[m_20] - m_28;
        basic_game.trigger_params[0] = (long long)(int)((float)elapsed / 100000.0f * 1000.0f);
        triggers->tick(-0x3d);

        float clamp = fmodf((float)(long long)rgl_cur_msec[0] / 100000.0f, 1.0f) * 40.0f + 100.0f;

        std::vector<rglWidget_base *> &objects = *reinterpret_cast<std::vector<rglWidget_base *> *>(this);

        int wheel = rgl_window_manager.m_mouse_wheel;
        if (wheel != 0)
        {
            if (objects.empty())
                return;
            float best = 10000000000.0f;
            int best_index = -1;
            for (size_t i = 0; i < objects.size(); i++)
            {
                rglWidget_base *w = objects[i];
                if (w->get_type() != 8)
                    continue;
                rglScrollable_widget *sw = (rglScrollable_widget *)w;
                float mx = rgl_window_manager.m_mouse_pos.x;
                float ax = sw->position.x + sw->size_min.x;
                float bx = sw->position.x + sw->layout_size.x;
                float dx = 0.0f;
                if (mx < ax || bx <= mx)
                {
                    float da = __builtin_fabsf(mx - ax);
                    float db = __builtin_fabsf(mx - bx);
                    dx = (db > da) ? da * da : db * db;
                }
                float my = rgl_window_manager.m_mouse_pos.y;
                float ay = sw->position.y + sw->size_min.y;
                float by = sw->position.y + sw->layout_size.y;
                float dy = 0.0f;
                if (my < ay || by <= my)
                {
                    float da = __builtin_fabsf(my - ay);
                    float db = __builtin_fabsf(my - by);
                    dy = (db > da) ? da * da : db * db;
                }
                float sum = dy + dx;
                if (sum < best)
                {
                    best = sum;
                    best_index = (int)i;
                }
            }
            if (best_index >= 0)
            {
                rglScrollbar_widget *sb = ((rglScrollable_widget *)objects[best_index])->f_818[1];
                sb->scroll_up_down((float)wheel);
                sb->add_event((rglWindow_event)0x10000);
            }
        }

        for (size_t i = 0; i < objects.size(); i++)
        {
            rglWidget_base *w = objects[i];
            char *p = (char *)w;

            if (*(bool *)(p + 0x198))
            {
                for (int j = 0; j < 10; j++)
                {
                    rglMesh *mesh = w->meshes[j];
                    if (!mesh)
                        continue;
                    rglMesh *owner = mesh;
                    while (!owner->has_own_faces)
                        owner = owner->base_mesh;
                    if (owner->deform.count > 0)
                    {
                        float d = (float)owner->deform.data[owner->deform.count - 1];
                        mesh->deform_time_b = d < clamp ? d : clamp;
                    }
                }
            }

            typedef bool (*get_event_fn)(rglWidget_base *, rglWindow_event);
            get_event_fn get_event = (get_event_fn)((*(void ***)p)[0xb8 / sizeof(void *)]);
            unsigned int index = (unsigned int)i;

            if (get_event(w, (rglWindow_event)2))
            {
                basic_game.trigger_params[1] = 0;
                basic_game.trigger_params[0] = index;
                triggers->tick(-0x3f);
            }
            if (get_event(w, (rglWindow_event)4))
            {
                basic_game.trigger_params[1] = 1;
                basic_game.trigger_params[0] = index;
                triggers->tick(-0x3f);
            }
            if (get_event(w, (rglWindow_event)0x10000))
            {
                basic_game.trigger_params[0] = index;
                if (w->get_type() == 2 || w->get_type() == 3)
                {
                    basic_game.trigger_params[1] = (long long)(int)w->get_value_f();
                }
                else if (w->get_type() == 5 || w->get_type() == 0xb || w->get_type() == 0xe)
                {
                    basic_game.trigger_params[1] = (long long)w->get_value_i();
                }
                else if (w->get_type() == 6 || w->get_type() == 7)
                {
                    basic_game.m_2cc0[0] = *(rglString *)(p + 0x230);
                }
                else if (w->get_type() == 9 && *(int *)(p + 0x31c) == 1)
                {
                    basic_game.trigger_params[1] = (long long)(unsigned char)*(unsigned char *)(p + 0x318);
                }
                else if (w->get_type() == 0xc)
                {
                    basic_game.trigger_params[1] = (long long)(int)*(int *)(p + 0x2f8);
                }
                triggers->tick(-0x3e);
            }
            if (get_event(w, (rglWindow_event)0x10))
            {
                basic_game.trigger_params[1] = 0;
                basic_game.trigger_params[0] = index;
                triggers->tick(-0x40);
            }
            if (get_event(w, (rglWindow_event)0x40))
            {
                basic_game.trigger_params[1] = 1;
                basic_game.trigger_params[0] = index;
                triggers->tick(-0x40);
            }
            if (get_event(w, (rglWindow_event)0x100))
            {
                basic_game.trigger_params[1] = 2;
                basic_game.trigger_params[0] = index;
                triggers->tick(-0x40);
            }
        }
    }
    // WBRE_EQUIV _ZN22Presentation_container4initEP8rglPopupiPSt6vectorIPS_SaIS3_EE: identical calls, field
    // stores, branches and values; our GCC inlines the container update_children loop (calling the
    // update_child vtable slot per child) instead of one virtual call, restructures the child-position
    // scan loop through different registers, and keeps the add_child/insert_child calls as guarded
    // virtual dispatch (register allocation / inlining / basic-block layout only).
    void init(rglPopup *popup, int window_id, std::vector<Presentation_container *> *vec)
    {
        if (window_id < 0)
            return;
        m_18 = window_id;
        m_40 = -1;
        m_38 = new rglContainer_widget(popup->m_318 + rglString("_presentation"));
        rglContainer_widget *container = m_38;

        container->set_size(popup->layout_size);
        container->local_position = popup->position;
        if (container->parent)
            container->parent->update_child(container);
        else
            container->position = popup->position;
        container->update_children();

        m_1c = *(int *)((char *)&presentation_manager.items[m_18] + 0x98);

        if (vec != 0 && (m_1c & 1))
        {
            container->f_3c8 = 10.0f;
            std::vector<rglWidget_base *> &children = popup->m_children;
            int popup_count = (int)(children.end() - children.begin());
            int position = 1000000;
            int position_last = 1000000;
            bool found = false;
            for (size_t i = 0; i < vec->size(); i++)
            {
                Presentation_container *child = vec->at(i);
                if (child->m_1c & 1)
                    continue;
                rglWidget_base *target = child->m_38;
                int result = position;
                for (int j = 1; j < popup_count; j++)
                {
                    if (children[j] == target)
                    {
                        result = j;
                        if (j + 1 >= popup_count)
                            break;
                    }
                }
                if (result < position)
                {
                    position_last = result;
                    found = true;
                    position = result;
                }
            }
            int pos = found ? position_last : 1000000;
            if (popup_count - 1 > pos)
                popup->insert_child(container, pos);
            else
                popup->add_child(container);
        }
        else
        {
            container->f_3c8 = 100.0f;
            popup->add_child(container);
        }

        int mesh_id = *(int *)((char *)&presentation_manager.items[m_18] + 0xb8);
        if (mesh_id > 0)
        {
            typedef void (*set_mesh_fn)(rglWidget_base *, rglWidget_mesh_kind, rglMesh *);
            set_mesh_fn set_mesh = ((set_mesh_fn *)(*(void ***)container))[0x120 / sizeof(void *)];
            set_mesh(container, RGL_WIDGET_MESH_0, game_mesh_manager.get_mesh_via_copy(mesh_id));
        }

        cur_presentation_container = this;
        m_28 = rgl_cur_msec[m_20];
        ((Simple_trigger_list *)((char *)&presentation_manager.items[m_18] + 0xa0))->tick(-0x3c);
    }

    void object_obtain_focus(int const &index)
    {
        if (m_0[index]->get_type() != 6 && m_0[index]->get_type() != 7)
            return;
        rglWidget_base *widget = m_0[index];
        typedef void (*fn_t)(rglWidget_base *);
        fn_t fn = ((fn_t *)(*(void ***)widget))[0x170 / sizeof(void *)];
        fn(widget);
    }
    int add_number_box_object(int a, int b);
    int add_combo_label_object();
    int add_text_box_simple_object();
    int add_mesh_object(int mesh_id);
    int add_mesh_object_with_item_id(int item_id);
    int add_image_button_object(int mesh_id, int highlight_mesh_id);
    int add_in_game_button_object(rglString const &text);

    // WBRE_EQUIV _ZN22Presentation_container18add_listbox_objectEv: identical construction and side effects (new
    // 0x468 + rglString("aa") temp, listbox field init, the three get_mesh stores, the ini float reads in the
    // same order, set_text_size/set_text_position/set_text("") virtual-slot calls, add_child, emplace_back and
    // the size()-1 return); only codegen differs: our rglContainer_widget ctor is noinline so the target's
    // inlined container body (vtable + m_318/f_3c8 init) is one out-of-line call here, our rglListbox vtable
    // store goes through a GOT relocation where the target uses a direct mov, and the temp-string slots,
    // register allocation and frame layout differ.
    int add_listbox_object()
    {
        // Split allocation from construction to keep the original's evaluation order
        // (operator new first, then the rglString("aa") argument temp); a single new-expression
        // lets GCC 5.4 hoist the temp above operator new.
        void *raw = ::operator new(sizeof(rglListbox));
        rglListbox *widget = new (raw) rglListbox("aa");
        char *w = (char *)widget;
        *(rglMesh **)(w + 0x410) = rgl_rm.get_mesh(rglString("button_drop_child"));
        *(rglMesh **)(w + 0x408) = rgl_rm.get_mesh(rglString("button_drop_child_clicked"));
        *(rglMesh **)(w + 0x418) = rgl_rm.get_mesh(rglString("button_drop_child_hl"));

        *(float *)(w + 0x440) = game_variables_ini.get_float_value_with_key("combobox_child_button_size_x");
        *(float *)(w + 0x444) = game_variables_ini.get_float_value_with_key("combobox_child_button_size_y");
        *(float *)(w + 0x448) =
            game_variables_ini.get_float_value_with_key("combobox_child_button_position_x");
        {
            rglString ky("combobox_child_button_text_size_y");
            float text_size_y = game_variables_ini.get_float_value_with_key(ky);
            rglString kx("combobox_child_button_text_size_x");
            *(float *)(w + 0x44c) = game_variables_ini.get_float_value_with_key(kx);
            *(float *)(w + 0x450) = text_size_y;
        }
        {
            rglString ky("combobox_child_button_text_position_y");
            float text_pos_y = game_variables_ini.get_float_value_with_key(ky);
            rglString kx("combobox_child_button_text_position_x");
            *(float *)(w + 0x454) = game_variables_ini.get_float_value_with_key(kx);
            *(float *)(w + 0x458) = text_pos_y;
        }

        float text_size = game_variables_ini.get_float_value_with_key("combobox_text_size");
        widget->set_text_size(rglVec2{text_size, text_size});
        {
            rglString ky("combobox_text_position_y");
            float pos_y = game_variables_ini.get_float_value_with_key(ky);
            rglString kx("combobox_text_position_x");
            float pos_x = game_variables_ini.get_float_value_with_key(kx);
            widget->set_text_position(rglVec2{pos_x, pos_y});
        }

        widget->set_text(rglString(""));

        rglContainer_widget *container = m_40 < 0 ? m_38 : ((rglScrollable_widget *)m_0[m_40])->f_830;
        typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
        add_child_fn add_child = ((add_child_fn *)(*(void ***)container))[0x1e8 / sizeof(void *)];
        add_child(container, widget);

        std::vector<rglWidget_base *> &objects = *reinterpret_cast<std::vector<rglWidget_base *> *>(this);
        rglWidget_base *object = widget;
        objects.emplace_back(std::move(object));
        return (int)objects.size() - 1;
    }

    // WBRE_EQUIV _ZN22Presentation_container17add_slider_objectEii: identical calls, values and side
    // effects; the target calls the virtual set_value_f slot through the usual devirtualisation guard
    // (compare vtable[0x98] to rglWidget_base::set_value_f, then inline store or indirect call), while our
    // header declares set_value_f non-virtual and GCC inlines the store directly, so only that guard and
    // the resulting register/block layout differ.
    int add_slider_object(int a, int b)
    {
        rglSlider_widget *widget = new rglSlider_widget();
        widget->set_position(rglVec2{0.0f, 0.0f});
        widget->set_raw_mesh(RGL_WIDGET_MESH_0, rgl_rm.get_mesh(rglString("slider_hor"))->create_copy());
        widget->set_raw_mesh(RGL_WIDGET_MESH_4, rgl_rm.get_mesh(rglString("handle_hor"))->create_copy());
        widget->calculate_size_from_meshes();
        widget->set_size(rglVec2{0.25f, widget->layout_size.y});

        float value = (float)a;
        *(float *)((char *)widget + 0x308) = value;
        *(float *)((char *)widget + 0x30c) = (float)b;
        widget->set_value_f(value);

        rglContainer_widget *container = m_40 < 0 ? m_38 : ((rglScrollable_widget *)m_0[m_40])->f_830;
        typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
        add_child_fn add_child = ((add_child_fn *)(*(void ***)container))[0x1e8 / sizeof(void *)];
        add_child(container, widget);

        std::vector<rglWidget_base *> &objects = *reinterpret_cast<std::vector<rglWidget_base *> *>(this);
        rglWidget_base *object = widget;
        objects.emplace_back(std::move(object));
        return (int)objects.size() - 1;
    }

    // WBRE_EQUIV _ZN22Presentation_container22add_fill_slider_objectEii: identical widget construction,
    // mesh loads/copies, scale_vertices call and values; as with add_slider_object the target reaches the
    // virtual set_value_f slot through a devirtualisation guard while our non-virtual header setter is
    // inlined directly, so only that guard/register/block layout differs.
    int add_fill_slider_object(int a, int b)
    {
        rglFill_slider_widget *widget = new rglFill_slider_widget();
        widget->set_position(rglVec2{0.0f, 0.0f});

        rglVec3 scale;
        scale.x = 0x1.8ec0fep-2f;
        scale.y = 1.0f;
        scale.z = 1.0f;
        widget->set_raw_mesh(RGL_WIDGET_MESH_0, rgl_rm.get_mesh(rglString("progressbar"))->create_copy());
        widget->meshes[0]->scale_vertices(scale, false, 1.0f);
        widget->set_raw_mesh(RGL_WIDGET_MESH_4, rgl_rm.get_mesh(rglString("handle_hor"))->create_copy());
        *(rglMesh **)((char *)widget + 0x328) = rgl_rm.get_mesh(rglString("progressbar_handle"));
        *(rglVec3 *)((char *)widget + 0x338) = scale;

        widget->calculate_size_from_meshes();
        widget->set_size(rglVec2{0.25f, widget->layout_size.y});

        float value = (float)a;
        *(float *)((char *)widget + 0x308) = value;
        *(float *)((char *)widget + 0x30c) = (float)b;
        widget->set_value_f(value);

        rglContainer_widget *container = m_40 < 0 ? m_38 : ((rglScrollable_widget *)m_0[m_40])->f_830;
        typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
        add_child_fn add_child = ((add_child_fn *)(*(void ***)container))[0x1e8 / sizeof(void *)];
        add_child(container, widget);

        std::vector<rglWidget_base *> &objects = *reinterpret_cast<std::vector<rglWidget_base *> *>(this);
        rglWidget_base *object = widget;
        objects.emplace_back(std::move(object));
        return (int)objects.size() - 1;
    }

    // WBRE_EQUIV _ZN22Presentation_container45add_image_button_object_with_tableau_materialEiii: same
    // calls, values, mesh/material order and side effects (get_mesh_via_copy/get_tableau_material/
    // set_material twice for the mesh-id path, create_tableau_mesh twice for the negative path, plus the
    // same set_text_flags devirtualisation); only the inlined constructor's vptr store placement, a few
    // stack-slot assignments and the resulting register/cold-block layout differ.
    int add_image_button_object_with_tableau_material(int mesh_id, int a, int b)
    {
        rglImage_button_widget *widget = new rglImage_button_widget();
        widget->set_position(rglVec2{0.0f, 0.0f});

        unsigned int text_flags = (m_1c & 0x8000) ? 0x200 : 0x300;
        widget->set_text_flags(text_flags);

        if (mesh_id < 0)
        {
            widget->set_raw_mesh(RGL_WIDGET_MESH_4, tableau_manager.create_tableau_mesh(a, b));
            widget->set_raw_mesh((rglWidget_mesh_kind)3, tableau_manager.create_tableau_mesh(a, b));
        }
        else
        {
            rglMesh *mesh = game_mesh_manager.get_mesh_via_copy(mesh_id);
            mesh->set_material(tableau_manager.get_tableau_material(a, b));
            widget->set_raw_mesh(RGL_WIDGET_MESH_4, mesh);

            mesh = game_mesh_manager.get_mesh_via_copy(mesh_id);
            mesh->set_material(tableau_manager.get_tableau_material(a, b));
            widget->set_raw_mesh((rglWidget_mesh_kind)3, mesh);
        }
        widget->calculate_size_from_meshes();

        rglContainer_widget *container = m_40 < 0 ? m_38 : ((rglScrollable_widget *)m_0[m_40])->f_830;
        typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
        add_child_fn add_child = ((add_child_fn *)(*(void ***)container))[0x1e8 / sizeof(void *)];
        add_child(container, widget);

        std::vector<rglWidget_base *> &objects = *reinterpret_cast<std::vector<rglWidget_base *> *>(this);
        rglWidget_base *object = widget;
        objects.emplace_back(std::move(object));
        return (int)objects.size() - 1;
    }

    // WBRE_WIP _ZN22Presentation_container19add_text_box_objectEv: identical widget construction, [demoted seed=0xc632e5a082341143: insufficient coverage: only 1/29 target blocks executed]
    // position/text-size vectors, the two mesh create_copy + scale_vertices (0.5,0.5,1.0) sequences,
    // calculate_size_from_meshes and set_text("") calls; only register allocation around the final
    // add_child argument (target loads rsi earlier) and cold-block placement differ.
    int add_text_box_object()
    {
        rglText_box *widget = new rglText_box();
        widget->set_position(rglVec2{0.0f, 0.0f});
        widget->set_text_position(rglVec2{0.0f, 0x1.26e978p-7f});
        widget->set_text_size(rglVec2{0x1.47ae14p-6f, 0x1.47ae14p-6f});

        widget->set_raw_mesh(RGL_WIDGET_MESH_4, rgl_rm.get_mesh(rglString("party_button"))->create_copy());
        {
            rglVec3 scale;
            scale.x = 0.5f;
            scale.y = 0.5f;
            scale.z = 1.0f;
            widget->meshes[4]->scale_vertices(scale, false, 1.0f);
        }
        widget->set_raw_mesh((rglWidget_mesh_kind)3,
                             rgl_rm.get_mesh(rglString("party_button_down"))->create_copy());
        {
            rglVec3 scale;
            scale.x = 0.5f;
            scale.y = 0.5f;
            scale.z = 1.0f;
            widget->meshes[3]->scale_vertices(scale, false, 1.0f);
        }

        widget->calculate_size_from_meshes();
        widget->set_text(rglString(""));

        rglContainer_widget *container = m_40 < 0 ? m_38 : ((rglScrollable_widget *)m_0[m_40])->f_830;
        typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
        add_child_fn add_child = ((add_child_fn *)(*(void ***)container))[0x1e8 / sizeof(void *)];
        add_child(container, widget);

        std::vector<rglWidget_base *> &objects = *reinterpret_cast<std::vector<rglWidget_base *> *>(this);
        rglWidget_base *object = widget;
        objects.emplace_back(std::move(object));
        return (int)objects.size() - 1;
    }

    // WBRE_EQUIV _ZN22Presentation_container37add_mesh_object_with_tableau_materialEiii: identical calls,
    // values and side effects (same set_text_flags devirtualised store + update_text, get_mesh_via_copy /
    // get_tableau_material / set_material / set_raw_mesh / add_child / emplace_back sequence); only codegen
    // differs: the target keeps the mesh in r12 (hot path) / r14 (cold path), lays the mesh_id < 0 branch out
    // as a cold tail block and pads the block alignment, while our GCC merges both paths through r12 and
    // needs one fewer callee-saved register (register allocation / basic-block layout only).
    int add_mesh_object_with_tableau_material(int mesh_id, int a, int b)
    {
        rglWidget_base *widget = new rglImage_widget();
        rglVec2 position = {0.0f, 0.0f};
        widget->set_position(position);

        unsigned int text_flags = (m_1c & 0x8000) ? 0x200 : 0x300;
        widget->set_text_flags(text_flags);

        rglMesh *mesh;
        if (mesh_id < 0)
            mesh = tableau_manager.create_tableau_mesh(a, b);
        else
        {
            mesh = game_mesh_manager.get_mesh_via_copy(mesh_id);
            rglMaterial *material = tableau_manager.get_tableau_material(a, b);
            mesh->set_material(material);
        }
        widget->set_raw_mesh(RGL_WIDGET_MESH_0, mesh);
        widget->calculate_size_from_meshes();

        rglContainer_widget *container = m_40 < 0 ? m_38 : ((rglScrollable_widget *)m_0[m_40])->f_830;
        typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
        add_child_fn add_child = ((add_child_fn *)(*(void ***)container))[0x1e8 / sizeof(void *)];
        add_child(container, widget);

        std::vector<rglWidget_base *> &objects = *reinterpret_cast<std::vector<rglWidget_base *> *>(this);
        rglWidget_base *object = widget;
        objects.emplace_back(std::move(object));
        return (int)objects.size() - 1;
    }

    // WBRE_WIP _ZN22Presentation_container15add_object_itemEiRK9rglString: the target's inlined [demoted: flaky insufficient coverage 1/27] [demoted seed=0x9adb53c04cafb7bf: insufficient coverage: only 1/27 target blocks executed]
    // rglCombo_button::add_item uses the vector's const& emplace_back_aux while the standalone
    // add_item definition our TU sees uses its rvalue overload (rglString has no move ctor, so the
    // called copy constructor and resulting items are identical); only that relocation differs.
    void add_object_item(int index, rglString const &text)
    {
        if (m_0[index]->get_type() == 5)
            ((rglCombo_button *)m_0[index])->add_item(text);
        else if (m_0[index]->get_type() == 0xc)
        {
            typedef void (*add_item_fn)(rglWidget_base *, rglString const &);
            add_item_fn fn = ((add_item_fn *)(*(void ***)m_0[index]))[0x228 / sizeof(void *)];
            fn(m_0[index], text);
        }
        else if (m_0[index]->get_type() == 0xe)
        {
            typedef void (*add_item_fn)(rglWidget_base *, rglString const &);
            add_item_fn fn = ((add_item_fn *)(*(void ***)m_0[index]))[0x208 / sizeof(void *)];
            fn(m_0[index], text);
        }
    }

    int add_button_object(rglString const &text, int flags);

    void set_object_tooltip(int index, rglString &text)
    {
        if (m_0[index]->get_type() == 0 || m_0[index]->get_type() == 1 || m_0[index]->get_type() == 10 ||
            m_0[index]->get_type() == 6 || m_0[index]->get_type() == 7 || m_0[index]->get_type() == 4 ||
            m_0[index]->get_type() == 9)
        {
            m_0[index]->set_tooltip_text(text);
            return;
        }
        if (m_0[index]->get_type() == 8)
            ((rglScrollable_widget *)m_0[index])->f_830->m_children[0]->set_tooltip_text(text);
    }

    // WBRE_WIP _ZN22Presentation_container15set_object_textEiR9rglString: same calls and values; our [demoted: flaky insufficient coverage 1/16] [demoted seed=0xa6e7485167347e30: insufficient coverage: only 1/16 target blocks executed]
    // GCC keeps the inner child pointer in rdi across the text_position store and reuses it for the
    // following update_text call, while the target writes through rax and reloads the child from
    // f_830->m_children for that call (register allocation / one extra reload only).
    void set_object_text(int index, rglString &text)
    {
        if (m_0[index]->get_type() == 0 || m_0[index]->get_type() == 1 || m_0[index]->get_type() == 10 ||
            m_0[index]->get_type() == 6 || m_0[index]->get_type() == 7)
        {
            m_0[index]->set_text(text);
            return;
        }
        if (m_0[index]->get_type() == 8)
        {
            rglScrollable_widget *widget = (rglScrollable_widget *)m_0[index];
            widget->f_830->m_children[0]->set_text(text);
            float x = *(float *)((char *)widget + 0x840);
            float y = *(float *)((char *)widget + 0x844);
            float length = sqrtf(x * x + y * y);
            if (length > 0.0f)
            {
                widget->f_830->m_children[0]->set_size(*(rglVec2 *)((char *)widget + 0x840));
                rglVec2 result = widget->f_830->m_children[0]->update_text();
                widget->f_830->m_children[0]->set_size(result);
                float text_size_y = *(float *)((char *)widget + 0x2d4);
                {
                    rglWidget_base *child = widget->f_830->m_children[0];
                    *(float *)((char *)child + 0x2cc) = result.y - 0.63f * text_size_y - 0.001f;
                }
                widget->f_830->m_children[0]->update_text();
            }
            widget->do_updates_for_size_change();
        }
    }

    // WBRE_EQUIV _ZN22Presentation_container28set_object_container_overlayERKiS1_: original inlined a
    // devirtualized rglContainer_widget::remove_child but kept add_child a virtual call; our TU has
    // add_child's body visible (header inline) so GCC inlines it instead.
    void set_object_container_overlay(int const &index, int const &overlay)
    {
        bool flag = false;
        rglContainer_widget *container = (rglContainer_widget *)m_0[index]->parent;
        container->remove_child(m_0[index], flag);
        if (overlay < 0)
            m_38->add_child(m_0[index]);
        else
            ((rglScrollable_widget *)m_0[overlay])->f_830->add_child(m_0[index]);
    }

    // WBRE_EQUIV _ZN22Presentation_container16set_object_colorEij: same calls, values and side effects;
    // the target lays the type-8 (scroll child) block before the type-9 (image-button meshes) block and
    // branches forward to the latter, while our GCC lays type 9 inline after its test (branch polarity /
    // basic-block ordering only).
    void set_object_color(int index, unsigned int color)
    {
        if (m_0[index]->get_type() == 0 || m_0[index]->get_type() == 1 || m_0[index]->get_type() == 10 ||
            m_0[index]->get_type() == 5 || m_0[index]->get_type() == 6 || m_0[index]->get_type() == 7)
        {
            m_0[index]->set_text_color(color | (m_0[index]->color & 0xff000000));
            m_0[index]->update_text();
            return;
        }
        if (m_0[index]->get_type() == 4)
        {
            for (int i = 0; i < 6; i++)
            {
                rglMesh *mesh = m_0[index]->meshes[i];
                if (mesh != 0)
                    mesh->color = color | (mesh->color & 0xff000000);
            }
        }
        else if (m_0[index]->get_type() == 9)
        {
            rglMesh *mesh = m_0[index]->meshes[4];
            mesh->color = color | (mesh->color & 0xff000000);
            mesh = m_0[index]->meshes[3];
            mesh->color = color | (mesh->color & 0xff000000);
        }
        else if (m_0[index]->get_type() == 8)
        {
            rglScrollable_widget *widget = (rglScrollable_widget *)m_0[index];
            widget->f_830->m_children[0]->set_text_color(color |
                                                         (widget->f_830->m_children[0]->color & 0xff000000));
            widget->f_830->m_children[0]->update_text();
            return;
        }
        else
            return;
        m_0[index]->set_text_color(color | (m_0[index]->color & 0xff000000));
    }

    void set_object_hilight_color(int index, unsigned int color)
    {
        if (m_0[index]->get_type() == 0 || m_0[index]->get_type() == 1 || m_0[index]->get_type() == 10 ||
            m_0[index]->get_type() == 5 || m_0[index]->get_type() == 6 || m_0[index]->get_type() == 7)
        {
            rglWidget_base *widget = m_0[index];
            // The target dispatches virtual slot 0x188 (rglWidget_base::set_highlight_text_color(unsigned
            // int const&)); our header keeps that setter non-virtual (vtable placeholder _vpad42), so
            // dispatch through the raw vtable slot instead.
            typedef void (*set_hilight_fn)(rglWidget_base *, unsigned int const &);
            set_hilight_fn fn = ((set_hilight_fn *)(*(void ***)widget))[0x188 / sizeof(void *)];
            unsigned int c = color | (widget->color & 0xff000000);
            fn(widget, c);
            m_0[index]->update_text();
        }
    }

    void set_object_hilight_alpha(int index, unsigned int alpha)
    {
        if (m_0[index]->get_type() == 0 || m_0[index]->get_type() == 1 || m_0[index]->get_type() == 10 ||
            m_0[index]->get_type() == 5 || m_0[index]->get_type() == 6 || m_0[index]->get_type() == 7)
        {
            rglWidget_base *widget = m_0[index];
            // Same raw-vtable dispatch as set_object_hilight_color: slot 0x188 is the setter and the
            // alpha byte replaces the top byte of the colour while the rgb part is kept.
            typedef void (*set_hilight_fn)(rglWidget_base *, unsigned int const &);
            set_hilight_fn fn = ((set_hilight_fn *)(*(void ***)widget))[0x188 / sizeof(void *)];
            unsigned int c = (alpha << 24) | (widget->highlight_color & 0xffffff);
            fn(widget, c);
            m_0[index]->update_text();
        }
    }

    // WBRE_WIP _ZN22Presentation_container19set_object_positionEiRK7rglVec2: same operations and calls; [demoted: flaky insufficient coverage 1/28] [demoted seed=0x96bce36cc37e927a: insufficient coverage: only 1/28 target blocks executed]
    // GCC lays the horizontal-offset 3-way branch out on the opposite arm than the target and its
    // PIC build compares the update_children vtable slot through the GOT where the target used a
    // direct absolute function address; only branch placement and that guard relocation differ.
    void set_object_position(int index, rglVec2 const &p)
    {
        if (m_0[index]->get_type() == 8)
        {
            rglContainer_widget *widget = (rglContainer_widget *)m_0[index];
            widget->local_position = p;
            if (widget->parent != 0)
                widget->parent->update_child(widget);
            else
                widget->position = widget->local_position;
            widget->update_children();
            ((rglScrollable_widget *)widget)->do_updates_for_size_change();
            return;
        }

        int flags = *(int *)((char *)m_0[index] + 0x2dc);
        float offset_x;
        if (flags & 0x10)
            offset_x = 0.5f * m_0[index]->layout_size.x;
        else
        {
            offset_x = 0.0f;
            if (flags & 8)
                offset_x = m_0[index]->layout_size.x;
        }

        float offset_y = 0.0f;
        if (flags & 0x1000)
            offset_y = 0.5f * m_0[index]->layout_size.y;

        rglVec2 pos;
        pos.y = p.y - offset_y;
        pos.x = p.x - offset_x;
        m_0[index]->set_position(pos);
        m_0[index]->update_text();

        if (m_0[index]->parent->parent->get_type() == 8)
            ((rglScrollable_widget *)m_0[index]->parent->parent)->do_updates_for_size_change();
    }

    void set_object_value(int index, int value)
    {
        if (m_0[index]->get_type() == 2 || m_0[index]->get_type() == 3)
        {
            rglWidget_base *widget = m_0[index];
            typedef void (*set_value_f_fn)(rglWidget_base *, float);
            set_value_f_fn fn = ((set_value_f_fn *)(*(void ***)widget))[0x98 / sizeof(void *)];
            fn(widget, (float)value);
            char *p = (char *)m_0[index];
            float cur = *(float *)(p + 0x304);
            float lo = *(float *)(p + 0x308);
            float hi = *(float *)(p + 0x30c);
            if (cur < lo)
                *(float *)(p + 0x304) = lo;
            else if (cur > hi)
                *(float *)(p + 0x304) = hi;
            return;
        }
        if (m_0[index]->get_type() == 5 || m_0[index]->get_type() == 0xb || m_0[index]->get_type() == 0xc ||
            m_0[index]->get_type() == 0xe)
        {
            char *p = (char *)m_0[index];
            int lo = *(int *)(p + 0x2fc);
            if (value < lo)
                value = lo;
            else
            {
                int hi = *(int *)(p + 0x300);
                if (value > hi)
                    value = hi;
            }
            m_0[index]->set_value_i(value);
            return;
        }
        if (m_0[index]->get_type() == 1 || m_0[index]->get_type() == 0xa || m_0[index]->get_type() == 9)
        {
            char *p = (char *)m_0[index];
            if (*(int *)(p + 0x31c) != 1)
                return;
            value = value > 2 ? 2 : value;
            value = value < 0 ? 0 : value;
            m_0[index]->set_value_i(value);
            p = (char *)m_0[index];
            *(bool *)(p + 0x318) = value != 0;
        }
    }

    void set_object_boundaries(int index, int a, int b)
    {
        if (m_0[index]->get_type() != 2 && m_0[index]->get_type() != 3)
            return;
        char *p = (char *)m_0[index];
        float scale = (float)basic_game.fixed_point_multiplier;
        float va = (float)a / scale;
        float vb = (float)b / scale;
        float cur = *(float *)(p + 0x304);
        *(float *)(p + 0x308) = va;
        *(float *)(p + 0x30c) = vb;
        if (cur < va)
        {
            *(float *)(p + 0x304) = va;
            return;
        }
        if (cur > vb)
            *(float *)(p + 0x304) = vb;
    }

    // WBRE_EQUIV _ZN22Presentation_container24set_object_mesh_rotationEiRK7rglMat3: same five guarded
    // frame writes (meshes 0/4/3/5/6, rotation copied, origin zeroed); the target stages the 0x30-byte
    // rotation in a stack buffer up front and re-stores it per block (stack-protector buffer), while our
    // GCC keeps the frame in registers/store slots per block (codegen/register allocation only).
    void set_object_mesh_rotation(int index, rglMat3 const &rot)
    {
        rglMatrix_frame frame;
        frame.rot_s = rot.rot_s;
        frame.rot_f = rot.rot_f;
        frame.rot_u = rot.rot_u;
        frame.o.x = 0.0f;
        frame.o.y = 0.0f;
        frame.o.z = 0.0f;
        rglWidget_base *widget = m_0[index];
        if (widget->meshes[0])
            widget->meshes[0]->f_278 = frame;
        if (widget->meshes[4])
            widget->meshes[4]->f_278 = frame;
        if (widget->meshes[3])
            widget->meshes[3]->f_278 = frame;
        if (widget->meshes[5])
            widget->meshes[5]->f_278 = frame;
        if (widget->meshes[6])
            widget->meshes[6]->f_278 = frame;
    }

    // WBRE_EQUIV _ZN22Presentation_container16set_object_alphaEij: identical type-dispatch order (0/1,
    // 4, 9/0xa, 2, 3, 5/6/7, 8, 0xc), identical mesh-alpha byte stores at 0x167, per-type extra stores and
    // set_text_color/update_text calls; only basic-block layout and register allocation differ (the target
    // lays the shared type-0/1 colour block out of line and re-tests types in a different block order).
    void set_object_alpha(int index, unsigned int alpha)
    {
        if (m_0[index]->get_type() == 0)
        {
            m_0[index]->set_text_color((alpha << 24) | (m_0[index]->color & 0xffffff));
            m_0[index]->update_text();
            return;
        }
        if (m_0[index]->get_type() == 1)
        {
            m_0[index]->set_text_color((alpha << 24) | (m_0[index]->color & 0xffffff));
            m_0[index]->update_text();
            return;
        }
        if (m_0[index]->get_type() == 4)
        {
            for (int i = 0; i < 6; i++)
            {
                rglMesh *mesh = m_0[index]->meshes[i];
                if (mesh != 0)
                    *(unsigned char *)((char *)mesh + 0x167) = (unsigned char)alpha;
            }
            m_0[index]->set_text_color((alpha << 24) | (m_0[index]->color & 0xffffff));
            return;
        }
        if (m_0[index]->get_type() == 9 || m_0[index]->get_type() == 0xa)
        {
            *(unsigned char *)((char *)m_0[index]->meshes[4] + 0x167) = (unsigned char)alpha;
            *(unsigned char *)((char *)m_0[index]->meshes[3] + 0x167) = (unsigned char)alpha;
            m_0[index]->set_text_color((alpha << 24) | (m_0[index]->color & 0xffffff));
            return;
        }
        if (m_0[index]->get_type() == 2)
        {
            *(unsigned char *)((char *)m_0[index]->meshes[0] + 0x167) = (unsigned char)alpha;
            *(unsigned char *)((char *)m_0[index]->meshes[4] + 0x167) = (unsigned char)alpha;
            m_0[index]->set_text_color((alpha << 24) | (m_0[index]->color & 0xffffff));
            return;
        }
        if (m_0[index]->get_type() == 3)
        {
            *(unsigned char *)((char *)m_0[index]->meshes[0] + 0x167) = (unsigned char)alpha;
            *(unsigned char *)((char *)m_0[index]->meshes[4] + 0x167) = (unsigned char)alpha;
            *(int *)((char *)m_0[index] + 0x348) = (int)(alpha << 24);
            *(int *)((char *)m_0[index] + 0x334) = 0xcb3c57cb;
            m_0[index]->set_text_color((alpha << 24) | (m_0[index]->color & 0xffffff));
            return;
        }
        if (m_0[index]->get_type() == 5 || m_0[index]->get_type() == 6 || m_0[index]->get_type() == 7)
        {
            *(unsigned char *)((char *)m_0[index]->meshes[4] + 0x167) = (unsigned char)alpha;
            *(unsigned char *)((char *)m_0[index]->meshes[3] + 0x167) = (unsigned char)alpha;
            if (m_0[index]->get_type() == 5)
                *(unsigned char *)((char *)m_0[index]->meshes[5] + 0x167) = (unsigned char)alpha;
            m_0[index]->set_text_color((alpha << 24) | (m_0[index]->color & 0xffffff));
            m_0[index]->update_text();
            return;
        }
        if (m_0[index]->get_type() == 8)
        {
            ((rglScrollable_widget *)m_0[index])->presentation_set_alpha(alpha);
            return;
        }
        if (m_0[index]->get_type() == 0xc)
        {
            *(unsigned char *)((char *)m_0[index] + 0x463) = (unsigned char)alpha;
            return;
        }
    }

    rglWidget_base **m_0;      // 0x00
    void *m_8;                 // 0x08
    void *m_10;                // 0x10
    int m_18;                  // 0x18
    int m_1c;                  // 0x1c
    int m_20;                  // 0x20
    char pad_24[4];            // 0x24
    long m_28;                 // 0x28
    float m_30;                // 0x30
    char pad_34[4];            // 0x34
    rglContainer_widget *m_38; // 0x38
    int m_40;                  // 0x40
};

#endif
