// rglQuad: a ground/navigation quad (physics body part). The vtable layout is
// pinned by the disassembly: D1 at slot 2, D0 at slot 3, write at slot 7, and
// the virtual calls in skip_reading hit slots 17 and 28.

#ifndef WBRE_RGL_QUAD_H
#define WBRE_RGL_QUAD_H

#include "../src/rgl/rgl_io.h"
#include "rgl_math.h"
#include <cmath>

class rglQuad
{
  public:
    virtual void vf_0();
    virtual void vf_1();
    virtual ~rglQuad() {}
    virtual int body_type() const
    {
        return 2;
    }
    virtual char *type_name()
    {
        return "face";
    }
    virtual void vf_6();
    virtual void write(rglIO_Stream &stream) const
    {
        stream << vertex_count;
        for (int i = 0; i < vertex_count; i++)
            stream << vertices[i];
        stream << flags;
    }
    virtual void vf_8();
    virtual void vf_9();
    virtual void vf_10();
    virtual void vf_11();
    virtual void vf_12();
    virtual void vf_13();
    virtual void vf_14();
    virtual void vf_15();
    virtual void vf_16();
    virtual void vf_17(int &x);
    virtual void vf_18();
    virtual void vf_19();
    virtual void vf_20();
    virtual void vf_21();
    virtual void vf_22();
    virtual void vf_23();
    virtual void vf_24();
    virtual void vf_25();
    virtual void vf_26();
    virtual void vf_27();
    virtual void vf_28(int n);
    virtual void read(rglIO_Stream &stream);

    void skip_reading(rglIO_Stream &stream);

    // Recomputes the per-edge normals (vertices[5..8]) from the transformed
    // world vertices and the face normal (vertices[4]).
    // WBRE_EQUIV _ZN7rglQuad20refresh_edge_normalsEv: identical math; GCC picks a different register
    // allocation/scheduling (cross component and square-sum order, edge.y-based addressing, +8 bytes)
    void refresh_edge_normals()
    {
        for (int i = 0; i < vertex_count; i++)
        {
            const rglVec3 &a = world_vertices[i];
            const rglVec3 &b = world_vertices[(i + 1) % vertex_count];
            rglVec3 d;
            d.z = b.z - a.z;
            d.y = b.y - a.y;
            d.x = b.x - a.x;
            rglVec3 &edge = vertices[5 + i];
            edge = cross(vertices[4], d);
            edge.w = edge.x * edge.x + edge.y * edge.y + edge.z * edge.z;
            if (edge.w > 0.0f)
            {
                float inv = 1.0f / sqrtf(edge.w);
                edge.x *= inv;
                edge.y *= inv;
                edge.z *= inv;
            }
            else
            {
                edge.x = 0.0f;
                edge.y = 1.0f;
                edge.z = 0.0f;
            }
        }
    }

    int id;        // 0x08
    int flags;     // 0x0c
    int entity_no; // 0x10 index of the scene entity the quad belongs to (-1: terrain)
    char pad_14[0x50 - 0x14];
    rglVec3 world_vertices[4]; // 0x50 transformed vertices
    rglVec3 vertices[9];       // 0x90 local vertices, then normal (4), edge normals (5..8)
    int vertex_count;          // 0x120
};

#endif
