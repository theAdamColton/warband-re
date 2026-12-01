// rglQuad: a ground/navigation quad. Only the members read by the
// reconstructed code are laid out.

#ifndef WBRE_RGL_QUAD_H
#define WBRE_RGL_QUAD_H

struct rglQuad
{
    char pad_0[8]; // 0x00
    int id;        // 0x08
    char pad_c[4]; // 0x0c
    int entity_no; // 0x10 index of the scene entity the quad belongs to (-1: terrain)
};

#endif
