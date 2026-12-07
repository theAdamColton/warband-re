// Tableau_manager: owns the inline Tableau_material array and the record
// indices of the five game tableaus (set up by name from the materials).

#ifndef WBRE_TABLEAU_MANAGER_H
#define WBRE_TABLEAU_MANAGER_H

#include <cstddef>
#include <cstring>
#include <new>
#include <stdexcept>
#include <vector>

#include "../src/rgl/rgl_entity.h"
#include "../src/rgl/rgl_gl_common.h"
#include "../src/rgl/rgl_io.h"
#include "../src/rgl/rgl_resource_manager.h"
#include "../src/rgl/rgl_scene.h"
#include "../src/rgl/rgl_texture.h"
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

    // Recycles every unused render-target instance (f_1a0 == 0) across all
    // materials with swap-pop removals, then returns the instance of the
    // material at `index` whose f_19c equals `key`, creating a render-target
    // material clone of the template source when none exists yet.
    // WBRE_EQUIV _ZN15Tableau_manager20get_tableau_materialERKiS1_: identical swap-pop recycle, f_19c lookup,
    // detail-scaled render-target clone (rgl_config.m_at_0xa8 thresholds 0x3b/0x18) and instance append;
    // only codegen differs: the target routes both vector-growth paths through the shared out-of-line
    // _M_check_len-style helper (with a zero-fill realloc branch in the recycle loop) and peels the first
    // lookup iteration, while ours inlines the growth and keeps different registers (974 vs 1523 bytes).
    // noinline: the windows call it out of line in the target (and inlining
    // it here would rewrite tableau_add_tableau_mesh, which matches the target's call).
    __attribute__((noinline)) rglMaterial *get_tableau_material(int const &index, int const &key)
    {
        for (size_t i = 0; i < materials.size(); i++)
        {
            Tableau_material &tm = materials[i];
            int last = (int)(tm.m_170 - tm.m_168) - 1;
            size_t scan = 0;
            while (last >= 0)
            {
                rglMaterial *inst = tm.m_168[scan];
                if (inst->f_1a0 > 0)
                {
                    scan++;
                    if (last < (int)scan)
                        break;
                    continue;
                }
                inst->f_198 = -1;
                inst->f_19c = -1;
                rgl_rm.return_render_target_material(inst);
                rglMaterial *swapped = tm.m_168[last];
                tm.m_168[scan] = swapped;
                last--;
                if (last < (int)scan)
                    break;
            }
            tm.m_170 = tm.m_168 + (last + 1);
        }
        Tableau_material &tm = materials[index];
        rglMaterial *found = 0;
        for (size_t j = 0; j < (size_t)(tm.m_170 - tm.m_168); j++)
        {
            rglMaterial *inst = tm.m_168[j];
            if (inst->f_19c == key)
            {
                found = inst;
                break;
            }
        }
        if (!found)
        {
            int w = tm.f_a0;
            int h = tm.f_a4;
            int detail = rgl_config.m_at_0xa8;
            if (detail > 0x3b)
            {
                tm.f_a8 = w;
                tm.f_ac = h;
            }
            else if (detail > 0x18)
            {
                tm.f_a8 = (w + (w >> 31)) >> 1;
                tm.f_ac = (h + (h >> 31)) >> 1;
            }
            else
            {
                tm.f_a8 = (w < 0 ? w + 3 : w) >> 2;
                tm.f_ac = (h < 0 ? h + 3 : h) >> 2;
            }
            found = rgl_rm.get_free_render_target_material(w, h, (_D3DFORMAT)0x15, 1);
            found->f_1a0 = 0;
            found->f_19c = key;
            found->textures[0]->m_0x10c = 0;
            rglMaterial *source = tm.source_material;
            if (source)
            {
                found->shader = source->shader;
                found->m_at_0xb8 = source->m_at_0xb8;
                found->flags = source->flags | 0x20000000;
                found->m_name = source->m_name;
                found->f_150 = source->f_150;
                found->f_158 = source->f_158;
                found->f_160 = source->f_160;
                found->textures[1] = source->textures[1];
                found->textures[2] = source->textures[2];
                found->textures[3] = source->textures[3];
                found->textures[4] = source->textures[4];
            }
            rglMaterial **end = tm.m_170;
            if (end != tm.m_178)
            {
                *end = found;
                tm.m_170 = end + 1;
            }
            else
            {
                size_t size = tm.m_170 - tm.m_168;
                if (1 > ((size_t)-1 / sizeof(rglMaterial *)) - size)
                    throw std::length_error("vector::_M_emplace_back_aux");
                size_t new_len = size + (size > 1 ? size : 1);
                rglMaterial **buf = (rglMaterial **)operator new(new_len * sizeof(rglMaterial *));
                if (size)
                    memmove(buf, tm.m_168, size * sizeof(rglMaterial *));
                buf[size] = found;
                if (tm.m_168)
                    operator delete(tm.m_168);
                tm.m_168 = buf;
                tm.m_170 = buf + size + 1;
                tm.m_178 = buf + new_len;
            }
        }
        found->f_198 = index;
        return found;
    }

    // Builds the tableau quad mesh for record `index`, recycling unused
    // render-target instances across EVERY material first, then looking up (or
    // creating) the instance of materials[index] whose f_19c equals `key` and
    // attaching it to the new mesh.
    // WBRE_EQUIV _ZN15Tableau_manager19create_tableau_meshERKiS1_: identical add_rect/recycle-all-materials/
    // f_19c lookup/detail-scaled render-target clone/instance append/set_material sequence with the same
    // values; only codegen differs: the target spills the mesh local and stack temporaries in different frame
    // slots, keeps r15 = the index argument through the prologue, routes the instance-vector growth through the
    // shared out-of-line _M_check_len-style helpers, and peels the first lookup iteration.
    rglMesh *create_tableau_mesh(int const &index, int const &key)
    {
        rglMesh *mesh = new rglMesh();
        Tableau_material &src = materials[index];
        rglVec3 pos = {src.f_b0, src.f_b4, 0.0f};
        rglVec3 size = {src.f_b8, src.f_bc, 0.0f};
        rglVec2 uv0 = {0.0f, 0.0f};
        rglVec2 uv1 = {1.0f, 1.0f};
        unsigned int color = 0xffffffff;
        mesh->add_rect(pos, size, uv0, uv1, color);
        for (size_t i = 0; i < materials.size(); i++)
        {
            Tableau_material &tm = materials[i];
            int last = (int)(tm.m_170 - tm.m_168) - 1;
            size_t scan = 0;
            while (last >= 0)
            {
                rglMaterial *inst = tm.m_168[scan];
                if (inst->f_1a0 > 0)
                {
                    scan++;
                    if (last < (int)scan)
                        break;
                    continue;
                }
                inst->f_198 = -1;
                inst->f_19c = -1;
                rgl_rm.return_render_target_material(inst);
                rglMaterial *swapped = tm.m_168[last];
                tm.m_168[scan] = swapped;
                last--;
                if (last < (int)scan)
                    break;
            }
            tm.m_170 = tm.m_168 + (last + 1);
        }
        Tableau_material &tm = materials[index];
        rglMaterial *found = 0;
        for (size_t j = 0; j < (size_t)(tm.m_170 - tm.m_168); j++)
        {
            rglMaterial *inst = tm.m_168[j];
            if (inst->f_19c == key)
            {
                found = inst;
                break;
            }
        }
        if (!found)
        {
            int w = tm.f_a0;
            int h = tm.f_a4;
            int detail = rgl_config.m_at_0xa8;
            if (detail > 0x3b)
            {
                tm.f_a8 = w;
                tm.f_ac = h;
            }
            else if (detail > 0x18)
            {
                tm.f_a8 = (w + (w >> 31)) >> 1;
                tm.f_ac = (h + (h >> 31)) >> 1;
            }
            else
            {
                tm.f_a8 = (w < 0 ? w + 3 : w) >> 2;
                tm.f_ac = (h < 0 ? h + 3 : h) >> 2;
            }
            found = rgl_rm.get_free_render_target_material(w, h, (_D3DFORMAT)0x15, 1);
            found->f_1a0 = 0;
            found->f_19c = key;
            found->textures[0]->m_0x10c = 0;
            rglMaterial *source = tm.source_material;
            if (source)
            {
                found->shader = source->shader;
                found->m_at_0xb8 = source->m_at_0xb8;
                found->flags = source->flags | 0x20000000;
                found->m_name = source->m_name;
                found->f_150 = source->f_150;
                found->f_158 = source->f_158;
                found->f_160 = source->f_160;
                found->textures[1] = source->textures[1];
                found->textures[2] = source->textures[2];
                found->textures[3] = source->textures[3];
                found->textures[4] = source->textures[4];
            }
            rglMaterial **end = tm.m_170;
            if (end != tm.m_178)
            {
                *end = found;
                tm.m_170 = end + 1;
            }
            else
            {
                size_t size = tm.m_170 - tm.m_168;
                if (1 > ((size_t)-1 / sizeof(rglMaterial *)) - size)
                    throw std::length_error("vector::_M_emplace_back_aux");
                size_t new_len = size + (size > 1 ? size : 1);
                rglMaterial **buf = (rglMaterial **)operator new(new_len * sizeof(rglMaterial *));
                if (size)
                    memmove(buf, tm.m_168, size * sizeof(rglMaterial *));
                buf[size] = found;
                if (tm.m_168)
                    operator delete(tm.m_168);
                tm.m_168 = buf;
                tm.m_170 = buf + size + 1;
                tm.m_178 = buf + new_len;
            }
        }
        found->f_198 = index;
        mesh->set_material(found);
        return mesh;
    }

    std::vector<Tableau_material> materials; // 0x00
    std::vector<rglScene *> scenes;          // 0x18
    int f_30;                                // 0x30
    int game_tableaus[5];                    // 0x34 record index per game tableau (-1 = none)
};

#endif