// rglQuad: a ground/navigation quad (physics body part). It derives from
// rglBody_part; the vtable order (body_type/type_name/read/write/copy/display/
// scale_body/...) matches the base class declaration order.

#ifndef WBRE_RGL_QUAD_H
#define WBRE_RGL_QUAD_H

#include "../src/rgl/rgl_io.h"
#include "../src/rgl/rgl_body_part.h"
#include "rgl_math.h"
#include <cmath>

class rglQuad : public rglBody_part
{
  public:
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
    virtual rglVec3 box_min_();
    virtual rglVec3 box_max_();
    virtual void operator=(const rglQuad &other);

    static void skip_reading(rglIO_Stream &stream);

    // Recomputes the per-edge normals (vertices[5..8]) from the transformed
    // world vertices and the face normal (vertices[4]).
    void refresh_edge_normals();

    rglVec3 world_vertices[4]; // 0x50 transformed vertices
    rglVec3 vertices[9];       // 0x90 local vertices, then normal (4), edge normals (5..8)
    int vertex_count;          // 0x120
};

#endif
