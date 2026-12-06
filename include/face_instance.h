// Reconstructed Face_instance: the layout needed for ~Face_generator and
// Agent::make_voice. sizeof(Face_instance) == 0x478.

#ifndef WBRE_FACE_INSTANCE_H
#define WBRE_FACE_INSTANCE_H

#include "../src/rgl/rgl_entity.h"
#include "vertex_map_rec_group.h"

// A texture vertex buffer entry; 0x150 bytes.
struct tex_buf_entry
{
    char pad_0[0xb0];
    void *buf_begin; // 0xb0
    void *buf_end;   // 0xb8
    char pad_c0[0x150 - 0xc0];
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

class Face_instance
{
  public:
    ~Face_instance();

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

    char pad_0[0x168];
    int num_faces; // 0x168
    char pad_16c[0x1c8 - 0x16c];
    std::vector<Face_constraint> constraints; // 0x1c8
    int n_beard;                              // 0x1e0 number of beard variants
    char pad_1e4[0x3e8 - 0x1e4];
    int n_hair;     // 0x3e8 number of hair variants
    int n_face_tex; // 0x3ec number of face textures
    int n_hair_tex; // 0x3f0 number of hair textures
    char pad_3f4[0x428 - 0x3f4];
    tex_buf_entry *textures; // 0x428 base of 0x150-stride texture buffer table
    char pad_430[0x440 - 0x430];
    int voices[14]; // 0x440 sound per voice type, -1 if none
};

#endif
