// Tableau_manager: owns the inline Tableau_material array and the record
// indices of the five game tableaus (set up by name from the materials).

#ifndef WBRE_TABLEAU_MANAGER_H
#define WBRE_TABLEAU_MANAGER_H

#include <cstddef>
#include <vector>

#include "../src/rgl/rgl_entity.h"
#include "../src/rgl/rgl_io.h"
#include "../src/rgl/rgl_resource_manager.h"
#include "../src/rgl/rgl_scene.h"
#include "map_icon.h"
#include "tableau_material.h"

class Tableau_manager
{
  public:
    // WBRE_EQUIV _ZN15Tableau_manager27setup_game_tableau_code_mapEv: identical logic (scan the materials for
    // each of the five game tableau names, warn and store -1 when absent), but only codegen differs: the target
    // keeps the code-table pointer in a stack slot and peels the first iteration (r12d = first name up front),
    // tracks j in rbp / byte offset in rbx, and branches `cmp count,j; ja` into the compare, while our GCC
    // keeps the table pointer in rbx, uses r14/r15 for the counters, and inverts the bounds branch
    // (241 vs 223 bytes).
    void setup_game_tableau_code_map()
    {
        static const char *const game_tableau_codes[] = {
            "tab_game_character_sheet", "tab_game_inventory_window", "tab_game_party_window",
            "tab_game_troop_label_banner", "tab_game_profile_window"};
        const char *const *code = game_tableau_codes;
        int *out = game_tableaus;
        while (out != game_tableaus + 5)
        {
            int found = -1;
            size_t j = 0;
            while (j < materials.size())
            {
                if (materials[j] == *code)
                {
                    found = (int)j;
                    break;
                }
                j++;
            }
            if (found < 0)
                rgl_log << "WARNING: UNABLE TO MAP GAME TABLEAU CODE: " << *code << "\n";
            *out = found;
            code++;
            out++;
        }
    }

    // WBRE_EQUIV _ZN15Tableau_manager24tableau_add_tableau_meshEiiRK15rglMatrix_frameRK7rglVec3: identical add_entity/new/add_rect/get_tableau_material/set_material/scale_vertices/
    // emplace_back/compute_radius/frame-copy sequence with the same values; only GCC's stack-slot
    // assignment (it keeps the mesh local in memory from creation instead of spilling it at the
    // push) and instruction scheduling differ.
    void tableau_add_tableau_mesh(int material, int value, const rglMatrix_frame &frame, const rglVec3 &scale)
    {
        rglEntity *entity = scenes[scenes.size() - 1]->add_entity(9);
        rglMesh *mesh = new rglMesh();
        Tableau_material &mat = materials[material];
        rglVec2 uv1 = {1.0f, 1.0f};
        rglVec2 uv0 = {0.0f, 0.0f};
        rglVec3 size = {mat.f_b8, mat.f_bc, 0.0f};
        rglVec3 pos = {mat.f_b0, mat.f_b4, 0.0f};
        unsigned int color = 0xffffffff;
        mesh->add_rect(pos, size, uv0, uv1, color);
        mesh->set_material(get_tableau_material(material, value));
        if (!(scale.x >= 0.9999899864196777f && scale.x < 1.0000100135803223f &&
              scale.y >= 0.9999899864196777f && scale.y < 1.0000100135803223f &&
              scale.z >= 0.9999899864196777f && scale.z < 1.0000100135803223f))
            mesh->scale_vertices(scale, false, 1.0f);
        entity->meshes.emplace_back(static_cast<rglMesh *const &>(mesh));
        entity->compute_radius();
        entity->initial_frame = frame;
    }

    // WBRE_WIP _ZN15Tableau_manager20tableau_add_map_iconEiRK15rglMatrix_frameRKf: same record lookup, base-mesh copy, alpha scaling (vertices, deform records, bounds) and scene-entity attachment; blocked only on rglMesh::ensure_local, whose 945B body is not reconstructed in this TU.
    void tableau_add_map_icon(int icon, const rglMatrix_frame &frame, const float &alpha)
    {
        rglEntity *entity = scenes[scenes.size() - 1]->add_entity(9);
        rglMesh *base = rgl_rm.get_mesh(map_icons[icon].mesh);
        rglMesh *mesh = new rglMesh();
        mesh->set_base_mesh(base->base_mesh ? base->base_mesh : base);
        mesh->material = base->material;
        if (mesh->material)
            mesh->material->f_1a0++;
        mesh->f_158 = base->f_158;
        mesh->color = base->color;
        mesh->f_168 = base->f_168;
        mesh->has_own_vertices = false;
        mesh->has_own_faces = false;
        mesh->m_b8 = base->m_b8;
        mesh->f_390 = base->f_390;
        if (!(alpha >= 0.9999899864196777f && alpha < 1.0000100135803223f))
        {
            if (!mesh->has_own_faces)
                mesh->ensure_local();
            for (size_t i = 0; i < mesh->mesh_vertices.size(); i++)
            {
                mesh->mesh_vertices[i].a.x *= alpha;
                mesh->mesh_vertices[i].a.y *= alpha;
                mesh->mesh_vertices[i].a.z *= alpha;
                mesh->mesh_vertices[i].b.x *= alpha;
                mesh->mesh_vertices[i].b.y *= alpha;
                mesh->mesh_vertices[i].b.z *= alpha;
            }
            struct deform_record
            {
                rglTrueVec3 *begin;
                rglTrueVec3 *end;
                char pad[0x20];
            };
            deform_record *rec = (deform_record *)mesh->deform.handle;
            for (int i = 0; i < mesh->deform.count; i++)
            {
                for (rglTrueVec3 *p = rec[i].begin; p != rec[i].end; p++)
                {
                    p->x *= alpha;
                    p->y *= alpha;
                    p->z *= alpha;
                }
            }
            mesh->f_2cc = true;
            mesh->f_394.a.x *= alpha;
            mesh->f_394.a.y *= alpha;
            mesh->f_394.a.z *= alpha;
            mesh->f_394.b.x *= alpha;
            mesh->f_394.b.y *= alpha;
            mesh->f_394.b.z *= alpha;
            mesh->f_394.c.x *= alpha;
            mesh->f_394.c.y *= alpha;
            mesh->f_394.c.z *= alpha;
            mesh->f_394.r *= alpha;
        }
        entity->meshes.emplace_back(static_cast<rglMesh *const &>(mesh));
        entity->compute_radius();
        entity->initial_frame = frame;
    }

    // Flushes every material's render-target instances, then empties both
    // vectors: clear() destroys the materials in place (returning each
    // instance through rgl_rm) and resets the vector end pointers, and the
    // implicit member teardown frees the (now empty) scene list storage and
    // the material storage.
    // WBRE_EQUIV _ZN15Tableau_managerD1Ev: identical reset pass, clear() _Destroy loops and finish=start resets, and the same delete sequence, but only codegen differs (register allocation, frame layout, the dead second _Destroy loop of the implicit ~vector is placed/scheduled differently).
    // WBRE_EQUIV _ZN15Tableau_managerD2Ev: same body as D1 (the target aliases D2 to the same bytes at 0xed2550); identical behavior, codegen-only differences.
    ~Tableau_manager()
    {
        for (size_t i = 0; i < materials.size(); i++)
            materials[i].reset_material_instances();
        materials.clear();
        scenes.clear();
    }

    rglMaterial *get_tableau_material(int const &, int const &);

    std::vector<Tableau_material> materials; // 0x00
    std::vector<rglScene *> scenes;          // 0x18
    int f_30;                                // 0x30
    int game_tableaus[5];                    // 0x34 record index per game tableau (-1 = none)
};

#endif