#include "../../include/presentation_container.h"

#include <utility>

#include "../rgl/rgl_container_widget.h"
#include "../rgl/rgl_image_button_widget.h"
#include "../rgl/rgl_game_button_widget.h"
#include "../rgl/rgl_image_widget.h"
#include "../rgl/rgl_mesh_translate.h"
#include "../rgl/rgl_scrollable_widget.h"
#include "../../include/game.h"
#include "../../include/item.h"

extern template void std::vector<rglWidget_base *>::emplace_back<rglWidget_base *>(rglWidget_base *&&);

__attribute__((weak)) int Presentation_container::add_button_object(rglString const &text, int flags)
{
    rglWidget_base *button = new rglSimple_button();
    button->set_position(rglVec2{0.0f, 0.0f});

    button->set_text_flags((flags & 0x181c) | 0x200);
    button->set_highlight_text_color(0xff55ff50);
    button->set_size(rglVec2{1.0f, 0.75f});
    button->set_text(text);

    typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
    if (m_40 < 0)
    {
        rglContainer_widget *container = m_38;
        add_child_fn add_child = ((add_child_fn *)(*(void ***)container))[0x1e8 / sizeof(void *)];
        add_child(container, button);
    }
    else
    {
        rglContainer_widget *container = ((rglScrollable_widget *)m_0[m_40])->f_830;
        add_child_fn add_child = ((add_child_fn *)(*(void ***)container))[0x1e8 / sizeof(void *)];
        add_child(container, button);
    }

    std::vector<rglWidget_base *> &objects = *reinterpret_cast<std::vector<rglWidget_base *> *>(this);
    rglWidget_base *object = button;
    objects.emplace_back(std::move(object));
    return (int)objects.size() - 1;
}

rglWidget_base *widget_create_number_box(rglContainer_widget *parent, rglString const &name, int const &a,
                                         int const &b, float const &f1, float const &f2, float const &f3,
                                         float const &f4, int const &unknown);

rglWidget_base *widget_create_combo_label(rglContainer_widget *parent, rglString const &name, float const &a,
                                          float const &b, float const &c);

// WBRE_EQUIV _ZN22Presentation_container21add_number_box_objectEii: target reuses one stack slot for the
// flags argument and the widget result and keeps the result in r13 across the string destructor; our GCC
// gives them separate slots (reloading from the frame), so only stack/register allocation and block layout differ.
int Presentation_container::add_number_box_object(int a, int b)
{
    rglWidget_base *widget;
    {
        int unknown = 0;
        float f4 = 0.02f;
        float f3 = 0.05f;
        float f2 = 0.0f;
        float f1 = 0.0f;

        if (m_40 < 0)
            widget = widget_create_number_box(m_38, "number_box", a, b, f1, f2, f3, f4, unknown);
        else
            widget = widget_create_number_box(((rglScrollable_widget *)m_0[m_40])->f_830, "number_box", a, b,
                                              f1, f2, f3, f4, unknown);
    }

    std::vector<rglWidget_base *> &objects = *reinterpret_cast<std::vector<rglWidget_base *> *>(this);
    objects.emplace_back(std::move(widget));
    return (int)objects.size() - 1;
}

// WBRE_EQUIV _ZN22Presentation_container22add_combo_label_objectEv: like add_number_box_object, the target
// reuses the f3 stack slot for the emplace_back argument and keeps the widget result in r13 across the string
// destructor; our GCC gives them separate slots (reloading from the frame), so only slot/register allocation differs.
int Presentation_container::add_combo_label_object()
{
    float f1 = 0.0f;
    float f2 = 0.0f;
    float f3 = 0.02f;
    rglWidget_base *widget;

    if (m_40 < 0)
        widget = widget_create_combo_label(m_38, "combo_label", f1, f2, f3);
    else
        widget =
            widget_create_combo_label(((rglScrollable_widget *)m_0[m_40])->f_830, "combo_label", f1, f2, f3);

    std::vector<rglWidget_base *> &objects = *reinterpret_cast<std::vector<rglWidget_base *> *>(this);
    objects.emplace_back(std::move(widget));
    return (int)objects.size() - 1;
}

rglWidget_base *widget_create_text_box_simple(rglContainer_widget *parent, rglString const &name,
                                              rglString const &text, float const &f1, float const &f2,
                                              float const &f3, float const &f4, int const &unknown);

// WBRE_EQUIV _ZN22Presentation_container26add_text_box_simple_objectEv: target reuses the `unknown`
// stack slot for the widget pointer before emplace_back and keeps it plus both empty-string temporaries
// in callee-saved registers (r15/r14/r13/r12); our GCC spills the widget and recomputes the slot
// addresses, so only stack slots and register allocation differ.
int Presentation_container::add_text_box_simple_object()
{
    int unknown = 0;
    float f4 = 0.02f;
    float f3 = 0.2f;
    float f2 = 0.0f;
    float f1 = 0.0f;
    rglWidget_base *widget;

    if (m_40 < 0)
        widget = widget_create_text_box_simple(m_38, "", "", f1, f2, f3, f4, unknown);
    else
        widget = widget_create_text_box_simple(((rglScrollable_widget *)m_0[m_40])->f_830, "", "", f1, f2, f3,
                                               f4, unknown);

    std::vector<rglWidget_base *> &objects = *reinterpret_cast<std::vector<rglWidget_base *> *>(this);
    objects.emplace_back(std::move(widget));
    return (int)objects.size() - 1;
}

// WBRE_EQUIV _ZN22Presentation_container15add_mesh_objectEi: same logic; the target keeps the
// set_raw_mesh function pointer in r14 and the emplace slot address in r13 and compares the two
// devirtualised slots against their base-function addresses, while our GCC spills the widget to
// the frame and uses a null test for the same guard.
__attribute__((weak)) int Presentation_container::add_mesh_object(int mesh_id)
{
    rglWidget_base *widget = new rglImage_widget();
    rglVec2 position = {0.0f, 0.0f};
    widget->set_position(position);

    unsigned int text_flags = (m_1c & 0x8000) ? 0x200 : 0x300;
    widget->set_text_flags(text_flags);

    widget->set_raw_mesh(RGL_WIDGET_MESH_0, game_mesh_manager.get_mesh_via_copy(mesh_id));
    widget->calculate_size_from_meshes();

    rglContainer_widget *container = m_40 < 0 ? m_38 : ((rglScrollable_widget *)m_0[m_40])->f_830;
    typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
    add_child_fn add_child = ((add_child_fn *)(*(void ***)container))[0x1e8 / sizeof(void *)];
    add_child(container, widget);

    std::vector<rglWidget_base *> &objects = *reinterpret_cast<std::vector<rglWidget_base *> *>(this);
    objects.emplace_back(std::move(widget));
    return (int)objects.size() - 1;
}

// WBRE_EQUIV _ZN22Presentation_container23add_image_button_objectEii: same calls, values and widget [demoted: flaky insufficient coverage 1/23]
// initialisation; the target devirtualises the two setters against their base-function addresses and
// keeps the mesh ids/widget in r14/r13/rbx while our GCC uses the null-test form, spills the widget to
// the frame and numbers the saved registers differently (register allocation / guard relocation only).
__attribute__((weak)) int Presentation_container::add_image_button_object(int mesh_id, int highlight_mesh_id)
{
    rglWidget_base *widget = new rglImage_button_widget();
    rglVec2 position = {0.0f, 0.0f};
    widget->set_position(position);

    unsigned int text_flags = (m_1c & 0x8000) ? 0x200 : 0x300;
    widget->set_text_flags(text_flags);

    widget->set_raw_mesh(RGL_WIDGET_MESH_4, game_mesh_manager.get_mesh_via_copy(mesh_id));
    widget->set_raw_mesh((rglWidget_mesh_kind)3, game_mesh_manager.get_mesh_via_copy(highlight_mesh_id));
    widget->calculate_size_from_meshes();

    rglContainer_widget *container = m_40 < 0 ? m_38 : ((rglScrollable_widget *)m_0[m_40])->f_830;
    typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
    add_child_fn add_child = ((add_child_fn *)(*(void ***)container))[0x1e8 / sizeof(void *)];
    add_child(container, widget);

    std::vector<rglWidget_base *> &objects = *reinterpret_cast<std::vector<rglWidget_base *> *>(this);
    objects.emplace_back(std::move(widget));
    return (int)objects.size() - 1;
}

// WBRE_EQUIV _ZN22Presentation_container25add_in_game_button_objectERK9rglString: identical widget
// construction, field stores, mesh loads/copies, setter order, add_child and emplace_back; our PIC build
// keeps rgl_rm's GOT address in a callee-saved register and compares the devirtualised slots through the
// GOT, while the target used direct absolute addresses, so only register allocation/cold-block layout differ.
int Presentation_container::add_in_game_button_object(rglString const &text)
{
    rglGame_button_widget *widget = new rglGame_button_widget();
    widget->set_position(rglVec2{0.0f, 0.0f});
    widget->set_text_flags(0x10);

    rglMesh *mesh = rgl_rm.get_mesh(rglString("mp_inventory_button"))->create_copy();
    widget->set_raw_mesh(RGL_WIDGET_MESH_4, mesh);
    mesh = rgl_rm.get_mesh(rglString("mp_inventory_button"))->create_copy();
    widget->set_raw_mesh((rglWidget_mesh_kind)3, mesh);
    widget->set_highlight_text_color(0xff00ff00);
    widget->set_size(rglVec2{0x1.b2ca58p-3f, 0x1.47ae14p-5f});
    widget->set_text(text);
    widget->size = rglVec2{0x1.53ae14p+2f, 1.0f};

    rglContainer_widget *container = m_40 < 0 ? m_38 : ((rglScrollable_widget *)m_0[m_40])->f_830;
    typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
    add_child_fn add_child = ((add_child_fn *)(*(void ***)container))[0x1e8 / sizeof(void *)];
    add_child(container, widget);

    std::vector<rglWidget_base *> &objects = *reinterpret_cast<std::vector<rglWidget_base *> *>(this);
    rglWidget_base *object = widget;
    objects.emplace_back(std::move(object));
    return (int)objects.size() - 1;
}

// WBRE_EQUIV _ZN22Presentation_container28add_mesh_object_with_item_idEi: identical operations -- widget
// construction, set_position/set_text_flags, create_item_meta_mesh(0.088, player_troop), the per-part
// translate_vertices((0, 0, -(float)i)) (ensure-local copy, vertex/deform-record/bounds shift, f_2cc),
// the 1/2/3/4/7/9 mesh-slot mapping with the devirtualised set_raw_mesh, the mesh_flags store and
// o.z += 2.0, meshes[i] = 0, the guarded-then-reverse meta-mesh release, calculate_size_from_meshes,
// the f_198 clear, add_child and emplace_back; only codegen differs: GCC hoists the loop-invariant
// mesh-vector size test out of the part loop and derives the deform-record block end from its count
// cookie while the target's inlined translate_vertices walks the record offsets and reloads the
// deform handle, and the two release loops use different cursors/spill slots.
int Presentation_container::add_mesh_object_with_item_id(int item_id)
{
    rglImage_widget *widget = new rglImage_widget();
    rglVec2 position = {0.0f, 0.0f};
    widget->set_position(position);

    unsigned int text_flags = (m_1c & 0x8000) ? 0x200 : 0x300;
    widget->set_text_flags(text_flags);

    {
        Item item;
        item.item_id = item_id;
        item.cur_ammo = 0;

        rglMeta_mesh *meta = item.create_item_meta_mesh(0.088f, cur_game->player_troop);
        if (meta != 0)
        {
            std::vector<rglMesh *> &meshes = meta->lods[0].meshes;
            for (int i = 0; i < meshes.size() && i < 6; i++)
            {
                rglMesh *mesh = meshes[i];

                rglTrueVec3 offset;
                offset.x = 0.0f;
                offset.y = 0.0f;
                offset.z = -(float)i;
                mesh->translate_vertices(offset);

                int kind = i + 1;
                if (i > 3)
                    kind += (i != 4) ? 3 : 2;
                widget->set_raw_mesh((rglWidget_mesh_kind)kind, mesh);
                widget->mesh_flags[kind] = true;
                mesh->f_278.o.z += 2.0f;
                meshes[i] = 0;
            }

            item_kind_release_meta_mesh(meta);
        }
    }

    widget->calculate_size_from_meshes();
    *(bool *)((char *)widget + 0x198) = false;

    rglContainer_widget *container = m_40 < 0 ? m_38 : ((rglScrollable_widget *)m_0[m_40])->f_830;
    typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
    add_child_fn add_child = ((add_child_fn *)(*(void ***)container))[0x1e8 / sizeof(void *)];
    add_child(container, widget);

    std::vector<rglWidget_base *> &objects = *reinterpret_cast<std::vector<rglWidget_base *> *>(this);
    rglWidget_base *object = widget;
    objects.emplace_back(std::move(object));
    return (int)objects.size() - 1;
}
