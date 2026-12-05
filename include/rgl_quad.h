// rglQuad: a ground/navigation quad (physics body part). It derives from
// rglBody_part; the vtable order (body_type/type_name/read/write/copy/display/
// scale_body/...) matches the base class declaration order.

#ifndef WBRE_RGL_QUAD_H
#define WBRE_RGL_QUAD_H

#include "../src/rgl/rgl_io.h"
#include "../src/rgl/rgl_body_part.h"
#include "rgl_math.h"
#include <assert.h>
#include <cmath>

class rglQuad : public rglBody_part
{
  public:
    rglQuad() : vertex_count(0), field_124(-1) {}
    virtual ~rglQuad() {}
    virtual int body_type() const
    {
        return 2;
    }
    virtual char *type_name()
    {
        return "face";
    }
    virtual void read(rglIO_Stream &stream);
    virtual void write(rglIO_Stream &stream) const
    {
        stream << vertex_count;
        for (int i = 0; i < vertex_count; i++)
            stream << vertices[i];
        stream << flags;
    }
    virtual rglBody_part *copy() const;
    // WBRE_EQUIV _ZN7rglQuad10scale_bodyERK7rglVec3: identical semantics and math; GCC emits a
    // 9-byte loop-alignment nop the target lacks (its loop starts unaligned) and schedules the
    // face-normal negation sequentially instead of loading all three components first, +8 bytes
    virtual void scale_body(const rglVec3 &s)
    {
        for (int i = 0; i < vertex_count; i++)
        {
            vertices[i].x *= s.x;
            vertices[i].y *= s.y;
            vertices[i].z *= s.z;
        }
        // A mirrored transform (an odd number of negative scale components)
        // flips the face normal; fix the vertex winding to match.
        int mirrored = (s.x < 0.0f);
        if (s.y < 0.0f)
            mirrored++;
        if (s.z < 0.0f)
            mirrored++;
        if (mirrored == 1 || mirrored == 3)
        {
            vertices[4].z = -vertices[4].z;
            vertices[4].y = -vertices[4].y;
            vertices[4].x = -vertices[4].x;
            if (vertex_count == 3)
            {
                rglVec3 tmp = vertices[0];
                vertices[0] = vertices[2];
                vertices[2] = tmp;
            }
            else
            {
                rglVec3 tmp = vertices[1];
                vertices[1] = vertices[3];
                vertices[3] = tmp;
            }
            refresh_edge_normals();
        }
        else
        {
            refresh_edge_normals();
        }
        refresh_min_max();
    }
    // WBRE_WIP _ZN7rglQuad8box_min_Ev: fails gate --seed 0x2d6a602102915e6c (run #1): return (xmm01) differs: target=0x7ffffffff00000001 vs ours=0x70000000100000001; was EQUIV: identical min-reduction math; GCC picks non-fused
    // load/minss/movaps instead of the target's fused minss-mem, plus a loop-alignment nop and
    // different return-packing register schedule.
    virtual rglVec3 box_min_()
    {
        if (!(vertex_count > 0))
            __assert_fail("num_edges > 0", "/home/taleworlds/Develop/MBExp/Program/src/../../rgl/rglBody.h",
                          733, "virtual rglVec3 rglQuad::box_min_()");
        rglVec3 result = world_vertices[0];
        float mx = result.x;
        float my = result.y;
        float mz = result.z;
        for (int i = 1; i < vertex_count; i++)
        {
            const rglVec3 &v = world_vertices[i];
            if (v.x < mx)
                mx = v.x;
            if (v.y < my)
                my = v.y;
            if (v.z < mz)
                mz = v.z;
        }
        result.x = mx;
        result.y = my;
        result.z = mz;
        return result;
    }
    // WBRE_WIP _ZN7rglQuad8box_max_Ev: fails gate --seed 0x98fd41d0bbdeb95e (run #1): return (xmm01) differs: target=0x20000000100000010 vs ours=0x40000001000000028; was EQUIV: identical max-reduction math; GCC picks non-fused
    // load/maxss/movaps instead of the target's fused maxss-mem, plus a loop-alignment nop and
    // different return-packing register schedule.
    virtual rglVec3 box_max_()
    {
        if (!(vertex_count > 0))
            __assert_fail("num_edges > 0", "/home/taleworlds/Develop/MBExp/Program/src/../../rgl/rglBody.h",
                          742, "virtual rglVec3 rglQuad::box_max_()");
        rglVec3 result = world_vertices[0];
        float mx = result.x;
        float my = result.y;
        float mz = result.z;
        for (int i = 1; i < vertex_count; i++)
        {
            const rglVec3 &v = world_vertices[i];
            if (mx < v.x)
                mx = v.x;
            if (my < v.y)
                my = v.y;
            if (mz < v.z)
                mz = v.z;
        }
        result.x = mx;
        result.y = my;
        result.z = mz;
        return result;
    }
    // WBRE_EQUIV _ZN7rglQuadaSERKS_: identical semantics (copy field_8/vertex_count, copy
    // vertices[0..count), set flags and field_124=-1, rebuild edge normals, refresh box);
    // GCC differs only in copy-loop alignment nop, world-vertex address folding ((idx+5)<<4
    // vs idx<<4+0x50), and cross-product register scheduling.
    virtual void operator=(const rglQuad &other)
    {
        field_8 = other.field_8;
        vertex_count = other.vertex_count;
        for (int i = 0; i < vertex_count; i++)
            vertices[i] = other.vertices[i];
        flags = other.flags;
        field_124 = -1;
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
        refresh_min_max();
    }

    static void skip_reading(rglIO_Stream &stream);

    // Recomputes the per-edge normals (vertices[5..8]) from the transformed
    // world vertices and the face normal (vertices[4]).
    void refresh_edge_normals();

    rglVec3 world_vertices[4]; // 0x50 transformed vertices
    rglVec3 vertices[9];       // 0x90 local vertices, then normal (4), edge normals (5..8)
    int vertex_count;          // 0x120
    int field_124;             // 0x124
};

#endif
