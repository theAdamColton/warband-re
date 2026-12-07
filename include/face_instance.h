// Reconstructed Face_instance: the layout needed for ~Face_generator and
// Agent::make_voice. sizeof(Face_instance) == 0x478.

#ifndef WBRE_FACE_INSTANCE_H
#define WBRE_FACE_INSTANCE_H

#include <cstddef>
#include <new>
#include <vector>

#include "../src/rgl/rgl_entity.h"
#include "vertex_map_rec_group.h"

// A texture vertex buffer entry; 0x150 bytes. The buffer itself is owned
// (freed with operator delete) and the entry carries a name.
struct tex_buf_entry
{
    rglString name;           // 0x00
    char pad_98[0xb0 - 0x98]; // 0x98
    void *buf_begin;          // 0xb0
    void *buf_end;            // 0xb8
    char pad_c0[0x150 - 0xc0];

    ~tex_buf_entry()
    {
        if (buf_begin)
            operator delete(buf_begin);
    }
};

// One bone/weight influence within a Face_constraint; 8 bytes.
struct Face_constraint_influence
{
    float weight;   // 0x00
    int bone_index; // 0x04
};

// A single linear constraint on the face weight vector; 0x204 bytes.
struct Face_constraint
{
    int num_influences;                       // 0x000
    Face_constraint_influence influences[63]; // 0x004 (ends 0x1fc)
    int type;                                 // 0x1fc -1 upper bound, 1 lower bound
    float limit;                              // 0x200
};

// Element of the raw new[] array stored at 0x170: two names and an owned
// pointer array. 0x148 bytes; the array is freed with delete[].
struct face_arr_170_item
{
    rglString name;  // 0x00
    rglString name2; // 0x98
    char pad_130[0x140 - 0x130];
    void **data; // 0x140

    ~face_arr_170_item()
    {
        if (data)
            operator delete[](data);
    }
};

// Element of the raw new[] array stored at 0x178: a single name. 0xb0 bytes.
struct face_arr_178_item
{
    rglString name;           // 0x00
    char pad_98[0xb0 - 0x98]; // 0x98
};

// One entry of a face option group: a name and five owned arrays. Allocated
// with new and freed with operator delete; the arrays are freed with
// delete[].
struct face_group_entry
{
    rglString name;           // 0x00
    char pad_98[0xb0 - 0x98]; // 0x98
    void *fields[5];          // 0xb0..0xd0

    ~face_group_entry()
    {
        for (int i = 0; i < 5; ++i)
            if (fields[i])
                operator delete[](fields[i]);
    }
};

// One face option group (element of the vectors at 0x180/0x198/0x1b0): a name
// and a list of face_group_entry pointers. 0xb0 bytes; the list buffer is
// freed with operator delete.
struct face_group
{
    rglString name;                          // 0x00
    std::vector<face_group_entry *> entries; // 0x98
};

class Face_instance
{
  public:
    // WBRE_EQUIV _ZN13Face_instanceD1Ev: identical operation sequence (delete[] the two raw
    // arrays, destroy+null+clear the three entry lists, then the member vectors/strings in
    // reverse declaration order); only GCC loop transformations (induction slot, counter base,
    // branch polarity) and register allocation/scheduling differ.
    // WBRE_EQUIV _ZN13Face_instanceD2Ev: same body as D1, same codegen-only differences.
    // noinline: the target's ~Face_generator calls this out of line (a real
    // call to 0xee5aa0), so the inliner must not inline it into the loop.
    __attribute__((noinline)) ~Face_instance()
    {
        delete[] face_arr_170;
        delete[] face_arr_178;
        for (size_t i = 0; i < face_vec_180.size(); ++i)
        {
            face_group &g = face_vec_180[i];
            for (size_t j = 0; j < g.entries.size(); ++j)
            {
                face_group_entry *entry = g.entries[j];
                if (entry != 0)
                {
                    delete entry;
                    g.entries[j] = 0;
                }
            }
            g.entries.clear();
        }
        for (size_t i = 0; i < face_vec_198.size(); ++i)
        {
            face_group &g = face_vec_198[i];
            for (size_t j = 0; j < g.entries.size(); ++j)
            {
                face_group_entry *entry = g.entries[j];
                if (entry != 0)
                {
                    delete entry;
                    g.entries[j] = 0;
                }
            }
            g.entries.clear();
        }
        for (size_t i = 0; i < face_vec_1b0.size(); ++i)
        {
            face_group &g = face_vec_1b0[i];
            for (size_t j = 0; j < g.entries.size(); ++j)
            {
                face_group_entry *entry = g.entries[j];
                if (entry != 0)
                {
                    delete entry;
                    g.entries[j] = 0;
                }
            }
            g.entries.clear();
        }
        // Member destructors run here in reverse declaration order:
        // textures, str_vec_410, str_vec_3f8, constraints, face_vec_1b0,
        // face_vec_198, face_vec_180, field_c8, field_00.
    }

    // WBRE_EQUIV _ZN13Face_instance19enforce_constraintsEiPf: register/loop-induction and iteration back-edge layout differ; algorithm identical
    void enforce_constraints(int bone, float *weights)
    {
        if (constraints.size() == 0)
            return;
        for (Face_constraint &c : constraints)
        {
            for (int iteration = 0; iteration < 32; ++iteration)
            {
                int sum_count = 0;
                float sum = 0.0f;
                for (int i = 0; i < c.num_influences; ++i)
                {
                    int idx = c.influences[i].bone_index;
                    sum += weights[idx] * c.influences[i].weight;
                    if (idx != bone)
                        ++sum_count;
                }
                float diff;
                if (c.type == -1)
                {
                    if (!(c.limit > sum))
                        break;
                    diff = c.limit - sum;
                }
                else if (c.type == 1)
                {
                    if (!(sum > c.limit))
                        break;
                    diff = c.limit - sum;
                }
                else
                    break;
                float count_f = sum_count;
                float denom = count_f > 1.0f ? count_f : 1.0f;
                diff /= denom;
                for (int i = 0; i < c.num_influences; ++i)
                {
                    int idx = c.influences[i].bone_index;
                    if (idx == bone)
                        continue;
                    float *value = &weights[idx];
                    float next = *value + diff / c.influences[i].weight;
                    if (next < 0.0f)
                        *value = 0.0f;
                    else if (next > 1.0f)
                        *value = 1.0f;
                    else
                        *value = next;
                }
            }
        }
    }

    void build_meta_mesh(rglMeta_mesh *&m1, rglMeta_mesh *&m2, rglMeta_mesh *&m3, float *weights, int a,
                         int b, int c, int d, float e, float f, bool g);

    // Not reconstructed (declaration only). The body is understood: per LOD mesh it finds the
    // Vertex_map_rec whose name matches mesh->base_mesh's, then deforms the mesh's vertices by
    // blending each weight's [blend_a, blend_b] range. It is not shippable: every matched record
    // calls rglMesh::ensure_local() — the target's unnamed 945B static helper (0xff1820) has no
    // body here, so the equiv runner's call traps and EQUIV is impossible (the same blocker as
    // rglMesh::rescale_mesh_2d). The only shippable form is a byte-MATCH, which would additionally
    // require re-laying-out Vertex_map_rec_group (a record-pointer array at 0x98) plus two new
    // record types and reproducing this 812B float/loop body's exact GCC 5.4 codegen; not
    // tractable here, so the declaration is left in place.
    void apply_deform_vmap_to_meta_mesh_new(rglMeta_mesh *meta, Vertex_map_rec_group const &vmap,
                                            float *weights);

    rglString field_00; // 0x000 destroyed last
    char pad_98[0xc8 - 0x98];
    rglString field_c8; // 0x0c8
    char pad_160[0x168 - 0x160];
    int num_faces; // 0x168
    char pad_16c[0x170 - 0x16c];
    face_arr_170_item *face_arr_170;          // 0x170 raw new[] array
    face_arr_178_item *face_arr_178;          // 0x178 raw new[] array
    std::vector<face_group> face_vec_180;     // 0x180
    std::vector<face_group> face_vec_198;     // 0x198
    std::vector<face_group> face_vec_1b0;     // 0x1b0
    std::vector<Face_constraint> constraints; // 0x1c8
    int n_beard;                              // 0x1e0 number of beard variants
    char pad_1e4[0x3e8 - 0x1e4];
    int n_hair;     // 0x3e8 number of hair variants
    int n_face_tex; // 0x3ec number of face textures
    int n_hair_tex; // 0x3f0 number of hair textures
    char pad_3f4[0x3f8 - 0x3f4];
    std::vector<rglString> str_vec_3f8;  // 0x3f8
    std::vector<rglString> str_vec_410;  // 0x410
    std::vector<tex_buf_entry> textures; // 0x428 texture buffer table
    int voices[14];                      // 0x440 sound per voice type, -1 if none
};

#endif