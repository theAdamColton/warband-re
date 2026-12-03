// Reconstructed Face_instance: the layout needed for ~Face_generator and
// Agent::make_voice. sizeof(Face_instance) == 0x478.

#ifndef WBRE_FACE_INSTANCE_H
#define WBRE_FACE_INSTANCE_H

#include "../src/rgl/rgl_entity.h"

// A texture vertex buffer entry; 0x150 bytes.
struct tex_buf_entry
{
    char pad_0[0xb0];
    void *buf_begin; // 0xb0
    void *buf_end;   // 0xb8
    char pad_c0[0x150 - 0xc0];
};

class Face_instance
{
  public:
    ~Face_instance();

    void build_meta_mesh(rglMeta_mesh *&m1, rglMeta_mesh *&m2, rglMeta_mesh *&m3, float *weights, int a,
                         int b, int c, int d, float e, float f, bool g);

    char pad_0[0x168];
    int num_faces; // 0x168
    char pad_16c[0x428 - 0x16c];
    tex_buf_entry *textures; // 0x428 base of 0x150-stride texture buffer table
    char pad_430[0x440 - 0x430];
    int voices[14]; // 0x440 sound per voice type, -1 if none
};

#endif
