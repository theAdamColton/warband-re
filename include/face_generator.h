// Reconstructed Face_generator: owns a raw array of Face_instance (the skin
// table). The destructor iterates the range and calls operator delete on the
// base pointer.

#ifndef WBRE_FACE_GENERATOR_H
#define WBRE_FACE_GENERATOR_H

#include <new>

#include "face_instance.h"

extern unsigned long long _rgl_two_to_the_power_table[64];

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

    // WBRE_EQUIV _ZN14Face_generator15set_numeric_keyEPKy: identical unpack/clamp/weights logic (same header bitfields,
    // same clamps, same key[1]/key[2] 3-bit chunks); only the loop transformation differs: the target rotates the loop
    // and recomputes word/(i-21)*3 at the back edge, ours strength-reduces the shift into a +3 induction variable with
    // a top-of-loop branch (register allocation / scheduling choices only).
    void set_numeric_key(const unsigned long long *key)
    {
        unsigned long long k = *key;
        unsigned long long mask = _rgl_two_to_the_power_table[6] - 1;
        Face_instance &fi = skins[skins_index];
        int beard = (int)((k >> 6) & mask) - 1;
        int hair = (int)(k & mask) - 1;
        int mat = (int)((k >> 12) & mask);
        int tex = (int)((k >> 18) & mask);
        material = mat;
        variant = tex;
        field_4 = hair;
        field_0 = beard;
        if (hair >= fi.n_hair)
            field_4 = -1;
        if (beard >= fi.n_beard)
            field_0 = -1;
        if (mat >= fi.n_face_tex)
            material = 0;
        if (tex >= fi.n_hair_tex)
            variant = 0;
        scale_y = (float)(int)((k >> 24) & mask) / 63.0f;
        scale_x = (float)(int)((k >> 30) & mask) / 63.0f;
        int n = fi.num_faces;
        unsigned long long wmask = _rgl_two_to_the_power_table[3] - 1;
        for (int i = 0; i < n; ++i)
        {
            int w = 1;
            int sh = i * 3;
            if (sh >= 63)
            {
                w = 2;
                sh -= 63;
            }
            weights[i] = (float)(int)((key[w] >> sh) & wmask) / 7.0f;
        }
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
