// Reconstructed Face_generator: owns a raw array of Face_instance (the skin
// table). The destructor iterates the range and calls operator delete on the
// base pointer.

#ifndef WBRE_FACE_GENERATOR_H
#define WBRE_FACE_GENERATOR_H

#include <new>

#include "face_instance.h"

class Face_generator
{
  public:
    // WBRE_EQUIV _ZN14Face_generatorD1Ev: identical range destructor (end/skins cached in rbp/rbx, per-element
    // Face_instance::~Face_instance then operator delete of the reloaded base); only the reloaded base is kept in
    // rdi instead of rbp and the freed-base test block is laid out differently (register allocation only).
    // WBRE_EQUIV _ZN14Face_generatorD2Ev: same as D1, register allocation only.
    ~Face_generator()
    {
        Face_instance *last = end;
        Face_instance *p = skins;
        for (; p != last; ++p)
            p->~Face_instance();
        Face_instance *base = skins;
        if (base)
            operator delete(base);
    }

    void build_meta_mesh(bool p1, bool p2, rglMeta_mesh *&m1, rglMeta_mesh *&m2, rglMeta_mesh *&m3)
    {
        Face_instance *fi = skins + skins_index;
        weights[fi->num_faces - 1] = 1.0f;
        int value = variant;
        if (p1)
        {
            tex_buf_entry &tex = fi->textures[material];
            int *b = (int *)tex.buf_begin;
            int *e = (int *)tex.buf_end;
            unsigned long count = (unsigned long)(e - b);
            unsigned long v = variant;
            value = b[v % count];
        }
        fi->build_meta_mesh(m1, m2, m3, weights, field_4, field_0, material, value, scale_x, scale_y, p2);
    }

    int field_0;          // 0x00
    int field_4;          // 0x04
    int skins_index;      // 0x08
    int variant;          // 0x0c
    char pad_10[4];       // 0x10
    int material;         // 0x14
    Face_instance *skins; // 0x18 begin of the raw array
    Face_instance *end;   // 0x20 one past the last element
    char pad_28[0x30 - 0x28];
    unsigned int num_skins; // 0x30
    float weights[63];      // 0x34 (63 * 4 = 0xfc, ends at 0x130)
    float scale_x;          // 0x130
    float scale_y;          // 0x134
};

extern Face_generator face_gen;

#endif
