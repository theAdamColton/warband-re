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
    // WBRE_WIP _ZNK7rglQuad4copyEv: identical default-construct/field-copy, edge-normal loop and [demoted seed=0xf47113b6f4637655: run #6 (eq1): stop mismatch: target=ret vs ours=noreturn:__assert_fail]
    // box reduction (the target devirtualises and inlines box_min_/box_max_ with their asserts; the
    // inline ternaries here reproduce the target's fused minss/maxss semantics exactly, NaN and
    // signed zeros included); differs only in register allocation and loop scheduling.
    virtual rglBody_part *copy() const
    {
        rglQuad *result = new rglQuad();
        result->flags = flags;
        result->vertex_count = vertex_count;
        for (int i = 0; i < vertex_count; i++)
            result->vertices[i] = vertices[i];
        result->field_124 = -1;
        for (int i = 0; i < vertex_count; i++)
        {
            const rglVec3 &a = result->world_vertices[i];
            const rglVec3 &b = result->world_vertices[(i + 1) % vertex_count];
            rglVec3 d;
            d.z = b.z - a.z;
            d.y = b.y - a.y;
            d.x = b.x - a.x;
            rglVec3 &edge = result->vertices[5 + i];
            edge = cross(result->vertices[4], d);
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
        // The target devirtualises and inlines box_min_()/box_max_() here, assert
        // included (a virtual dispatch would skip the assert under the fuzzer's
        // synthetic vtable); the ternaries reproduce the target's fused
        // minss/maxss semantics exactly, NaN and signed zeros included.
        if (result->vertex_count <= 0)
            __assert_fail("num_edges > 0", "/home/taleworlds/Develop/MBExp/Program/src/../../rgl/rglBody.h",
                          733, "virtual rglVec3 rglQuad::box_min_()");
        rglVec3 mn = result->world_vertices[0];
        for (int i = 1; i < result->vertex_count; i++)
        {
            const rglVec3 &v = result->world_vertices[i];
            mn.x = (mn.x < v.x) ? mn.x : v.x;
            mn.y = (mn.y < v.y) ? mn.y : v.y;
            mn.z = (mn.z < v.z) ? mn.z : v.z;
        }
        result->m_box_min = mn;
        if (result->vertex_count > 0)
            __assert_fail("num_edges > 0", "/home/taleworlds/Develop/MBExp/Program/src/../../rgl/rglBody.h",
                          742, "virtual rglVec3 rglQuad::box_max_()");
        rglVec3 mx = result->world_vertices[0];
        for (int i = 1; i < result->vertex_count; i++)
        {
            const rglVec3 &v = result->world_vertices[i];
            mx.x = (mx.x > v.x) ? mx.x : v.x;
            mx.y = (mx.y > v.y) ? mx.y : v.y;
            mx.z = (mx.z > v.z) ? mx.z : v.z;
        }
        result->m_box_max = mx;
        return result;
    }
    // WBRE_EQUIV _ZN7rglQuad9set_frameERK15rglMatrix_frame: identical frame transform (same
    // coefficients, same per-component accumulation order), face normal (cross of the first two
    // edges), 1e-10f normalise with isnan sqrtf path, (0,1,0) fallback, edge-normal loop and
    // virtual refresh_min_max; the target hoists all 12 frame loads (o.x first) and packs the
    // world-vertex stores, while GCC 5.4 reloads per iteration -- same values, only register
    // allocation/scheduling differs (the o.x pre-read only reproduces the target's first-load order).
    virtual void set_frame(const rglMatrix_frame &frame)
    {
        // The target hoists the frame coefficients before the loop and reads
        // frame.o.x first; hoisting it here reproduces that first-load order
        // (the guard keeps the frame unread when vertex_count <= 0, as in the
        // target). Component order z/y/x matches transform_to_parent.
        if (vertex_count > 0)
        {
            const float ox = frame.o.x;
            for (int i = 0; i < vertex_count; i++)
            {
                const rglVec3 &v = vertices[i];
                rglVec3 w;
                w.z = frame.rot_s.z * v.x + frame.rot_f.z * v.y + frame.rot_u.z * v.z + frame.o.z;
                w.y = frame.rot_s.y * v.x + frame.rot_f.y * v.y + frame.rot_u.y * v.z + frame.o.y;
                w.x = frame.rot_s.x * v.x + frame.rot_f.x * v.y + frame.rot_u.x * v.z + ox;
                w.w = 0.0f;
                world_vertices[i] = w;
            }
        }
        rglVec3 e1 = world_vertices[1] - world_vertices[0];
        rglVec3 e2 = world_vertices[2] - world_vertices[1];
        vertices[4].x = e1.y * e2.z - e1.z * e2.y;
        vertices[4].y = e1.z * e2.x - e1.x * e2.z;
        vertices[4].z = e1.x * e2.y - e1.y * e2.x;
        float len2 =
            vertices[4].x * vertices[4].x + vertices[4].y * vertices[4].y + vertices[4].z * vertices[4].z;
        float len = std::isnan(len2) ? sqrtf(len2) : sqrtf(len2);
        if (len > 1e-10f)
        {
            float inv = 1.0f / len;
            vertices[4].x *= inv;
            vertices[4].y *= inv;
            vertices[4].z *= inv;
        }
        else
        {
            vertices[4].x = 0.0f;
            vertices[4].y = 1.0f;
            vertices[4].z = 0.0f;
        }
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
    // WBRE_EQUIV _ZN7rglQuad8box_min_Ev: same count-guarded scan (assert on <= 0, no loop when
    // vertex_count == 1, do-while over world_vertices[1..vertex_count)) and identical fused
    // minss-with-memory-operand loop body, packing and stack-protector epilogue; differs only in
    // the count register (ecx vs edx), the 32-bit (n-2)+7 vs sign-extended n+5 end-pointer
    // computation, the n == 1 branch placement and the cmp operand order (codegen only).
    virtual rglVec3 box_min_()
    {
        if (!(vertex_count > 0))
            __assert_fail("num_edges > 0", "/home/taleworlds/Develop/MBExp/Program/src/../../rgl/rglBody.h",
                          733, "virtual rglVec3 rglQuad::box_min_()");
        rglVec3 result = world_vertices[0];
        const rglVec3 *p = &world_vertices[1];
        const rglVec3 *last = &world_vertices[vertex_count];
        if (vertex_count != 1)
        {
            do
            {
                result.x = (result.x < p->x) ? result.x : p->x;
                result.y = (result.y < p->y) ? result.y : p->y;
                result.z = (result.z < p->z) ? result.z : p->z;
                ++p;
            } while (p != last);
        }
        return result;
    }
    // WBRE_EQUIV _ZN7rglQuad8box_max_Ev: same count-guarded scan (assert on <= 0, no loop when
    // vertex_count == 1, do-while over world_vertices[1..vertex_count)) and identical fused
    // maxss-with-memory-operand loop body, packing and stack-protector epilogue; differs only in
    // the count register (ecx vs edx), the 32-bit (n-2)+7 vs sign-extended n+5 end-pointer
    // computation, the n == 1 branch placement and the cmp operand order (codegen only).
    virtual rglVec3 box_max_()
    {
        if (!(vertex_count > 0))
            __assert_fail("num_edges > 0", "/home/taleworlds/Develop/MBExp/Program/src/../../rgl/rglBody.h",
                          742, "virtual rglQuad::box_max_()");
        rglVec3 result = world_vertices[0];
        const rglVec3 *p = &world_vertices[1];
        const rglVec3 *last = &world_vertices[vertex_count];
        if (vertex_count != 1)
        {
            do
            {
                result.x = (result.x > p->x) ? result.x : p->x;
                result.y = (result.y > p->y) ? result.y : p->y;
                result.z = (result.z > p->z) ? result.z : p->z;
                ++p;
            } while (p != last);
        }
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
