#include "../../include/rgl_quad.h"

void rglQuad::skip_reading(rglIO_Stream &stream)
{
    int x;
    stream >> x;
    stream.seek_forward(x * 12 + 4);
}

// WBRE_EQUIV _ZN7rglQuad20refresh_edge_normalsEv: identical math; GCC picks a different register
// allocation/scheduling (cross component and square-sum order, edge.y-based addressing, +8 bytes)
__attribute__((weak)) void rglQuad::refresh_edge_normals()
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

// WBRE_EQUIV _ZN7rglQuad4readER12rglIO_Stream: identical read/copy/edge-normal/box refresh
// semantics; GCC assigns stream to rbx and the vertex pointer to r12 (the target does the
// reverse) and schedules the cross product differently, so only registers differ.
__attribute__((weak)) void rglQuad::read(rglIO_Stream &stream)
{
    stream >> vertex_count;
    for (int i = 0; i < vertex_count; i++)
    {
        stream >> vertices[i].x >> vertices[i].y >> vertices[i].z;
        world_vertices[i] = vertices[i];
    }
    stream >> flags;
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
