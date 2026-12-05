// rglAI_mesh: a mesh used by the AI system.

#ifndef WBRE_RGL_AI_MESH_H
#define WBRE_RGL_AI_MESH_H

#include <algorithm>
#include <cstddef>
#include <math.h>
#include <vector>

#include "rgl_io.h"

// Priority-queue entries of the AI path finder; compared by cost only.
struct rglAIque_element
{
    float f_0;
    int f_4;
    bool operator<(const rglAIque_element &other) const
    {
        return f_0 < other.f_0;
    }
};
struct rglAIque_element2
{
    float f_0;
    int f_4;
    bool operator<(const rglAIque_element2 &other) const
    {
        return f_0 < other.f_0;
    }
};

// The heap queues are kept as raw pointers so the class destructor stays a
// plain two-free function; the heap operations cast the fields to a vector view.
typedef std::vector<rglAIque_element> rglAIque_vector;
typedef std::vector<rglAIque_element2> rglAIque_vector2;

typedef unsigned char rglAIque_element_pool[48];
typedef unsigned char rglAIque_element2_pool[48];
typedef unsigned char rglAI_mesh_vertex_pool[48];
typedef unsigned char rglAI_mesh_edge_pool[48];
typedef unsigned char rglAI_mesh_face_pool[48];

extern rglAIque_element_pool rglAIque_element_pool_0;
extern rglAIque_element2_pool rglAIque_element2_pool_0;
extern rglAI_mesh_vertex_pool rglAI_mesh_vertex_pool_0;
extern rglAI_mesh_edge_pool rglAI_mesh_edge_pool_0;
extern rglAI_mesh_face_pool rglAI_mesh_face_pool_0;

class rglAI_mesh_vertex
{
  public:
    rglAI_mesh_vertex()
    {
        clear();
    }

    void clear()
    {
        next = 0;
        f_14 = 0;
        f_18 = 0;
        f_8 = 0.f;
        f_c = 0.f;
        f_10 = 0.f;
    }

    rglAI_mesh_vertex *next; // 0x00
    float f_8;               // 0x08
    float f_c;               // 0x0c
    float f_10;              // 0x10
    bool f_14;               // 0x14
    char pad_15[3];
    int f_18; // 0x18
    char pad_1c[4];
};

class rglAI_mesh_face;

class rglAI_mesh_edge
{
  public:
    rglAI_mesh_edge *next; // 0x00
    rglAI_mesh_vertex *a;  // 0x08
    rglAI_mesh_vertex *b;  // 0x10
    rglAI_mesh_face *f_18; // 0x18
    rglAI_mesh_face *f_20; // 0x20
    int f_28;              // 0x28 attached-face count
    char pad_2c[0x48 - 0x2c];
    int index;  // 0x48
    float f_4c; // 0x4c midpoint x
    float f_50; // 0x50 midpoint y
    float f_54; // 0x54 midpoint z
};

class rglAI_mesh_face
{
  public:
    rglAI_mesh_edge *edges[4]; // 0x00
    rglAI_mesh_face *next;     // 0x20
    int f_28;                  // 0x28 visit stamp
    char pad_2c[0x38 - 0x2c];
    float f_38;                     // 0x38 centre x
    float f_3c;                     // 0x3c centre y
    float f_40;                     // 0x40 centre z
    float f_44;                     // 0x44 plane normal x
    float f_48;                     // 0x48 plane normal y
    float f_4c;                     // 0x4c plane normal z
    rglAI_mesh_vertex *vertices[4]; // 0x50
    int vertex_count;               // 0x70
    char pad_74[0x78 - 0x74];
    rglAI_mesh_face *neighbours[4]; // 0x78
    char pad_98[0xa0 - 0x98];
    int f_a0;  // 0xa0
    bool f_a4; // 0xa4

    // Replaces the edge in slot `slot`: the old edge loses this face (the edge
    // keeps at most two faces) and `edge`, if not null, becomes this face's new
    // edge.
    void set_edge(const int &slot, rglAI_mesh_edge *edge)
    {
        rglAI_mesh_edge *old = edges[slot];
        if (old)
        {
            if (old->f_18 == this)
            {
                old->f_28 -= 1;
                old->f_18 = old->f_20;
                old->f_20 = 0;
            }
            else if (old->f_20 == this)
            {
                old->f_28 -= 1;
                old->f_20 = 0;
            }
            edges[slot] = 0;
        }
        if (edge)
        {
            edges[slot] = edge;
            int n = edge->f_28;
            (&edge->f_18)[n] = this;
            edge->f_28 = n + 1;
        }
    }
};

template <class T> struct rglAI_mesh_list
{
    T *head;    // 0x00
    T *tail;    // 0x08
    void *pool; // 0x10
    int count;  // 0x18
};

// The constructor is not reconstructed yet: it stores the three static
// list-pool addresses (target 0x40fd8b8/0x40fd8e0/0x40fd908), unnamed statics
// in the stripped target that no .o relocation can name or match.
class rglAI_mesh
{
  public:
    void safe_remove_face(rglAI_mesh_face *face);
    rglAI_mesh_face *face_head() const
    {
        return m_faces.head;
    }

    ~rglAI_mesh()
    {
        if (m_at_28)
            ::operator delete(m_at_28);
        if (m_at_8)
            ::operator delete(m_at_8);
    }

    // WBRE_EQUIV _ZN10rglAI_mesh14dump_to_streamER19rglIO_binary_stream: second face-index loop compares operands in the opposite order
    void dump_to_stream(rglIO_binary_stream &stream)
    {
        int vertex_count = m_vertices.count;
        int edge_count = m_edges.count;
        int face_count = m_faces.count;
        stream << vertex_count;
        int index = 0;
        for (rglAI_mesh_vertex *v = m_vertices.head; v; v = v->next)
        {
            stream << v->f_8 << v->f_c << v->f_10;
            v->f_18 = index++;
        }
        stream << edge_count;
        index = 0;
        for (rglAI_mesh_edge *e = m_edges.head; e; e = e->next)
        {
            stream << -1;
            stream << e->a->f_18;
            stream << e->b->f_18;
            stream << -1;
            stream << -1;
            e->index = index++;
        }
        stream << face_count;
        for (rglAI_mesh_face *f = m_faces.head; f; f = f->next)
        {
            stream << f->vertex_count;
            for (int i = 0; i < f->vertex_count; i++)
                stream << f->vertices[i]->f_18;
            for (int i = 0; i < f->vertex_count; i++)
                stream << f->edges[i]->index;
            stream << 1;
            stream << f->f_a0;
        }
    }

    // Starts a new search: faces visited before now carry an older stamp
    // (stamps are reset once they grow large).
    void advance_stamp()
    {
        if (m_0 > 1000000000)
        {
            for (rglAI_mesh_face *f = m_faces.head; f; f = f->next)
                f->f_28 = 0;
            m_0 = 3;
        }
        else
            m_0 += 3;
    }

    // WBRE_EQUIV _ZN10rglAI_mesh25recompute_face_neighboursEv: centre loop keeps faces head live in rbx across all passes and schedules the per-axis stores after the adds; same operations, different register allocation/scheduling
    void recompute_face_neighbours()
    {
        rglAI_mesh_face *face;
        rglAI_mesh_edge *edge;
        for (face = m_faces.head; face; face = face->next)
        {
            face->f_38 = 0.0f;
            face->f_3c = 0.0f;
            face->f_40 = 0.0f;
            for (int i = 0; i < face->vertex_count; i++)
            {
                rglAI_mesh_vertex *vertex = face->vertices[i];
                face->f_38 += vertex->f_8;
                face->f_3c += vertex->f_c;
                face->f_40 += vertex->f_10;
                edge = face->edges[i];
                face->neighbours[i] = 0;
                if (edge->f_28 == 2)
                {
                    if (edge->f_18 == face)
                        face->neighbours[i] = edge->f_20;
                    else if (edge->f_20 == face)
                        face->neighbours[i] = edge->f_18;
                }
            }
            float inv = 1.0f / (float)face->vertex_count;
            face->f_38 *= inv;
            face->f_3c *= inv;
            face->f_40 *= inv;
        }

        for (edge = m_edges.head; edge; edge = edge->next)
        {
            rglAI_mesh_vertex *a = edge->a;
            rglAI_mesh_vertex *b = edge->b;
            edge->f_54 = (a->f_10 + b->f_10) * 0.5f;
            edge->f_50 = (a->f_c + b->f_c) * 0.5f;
            edge->f_4c = (a->f_8 + b->f_8) * 0.5f;
        }

        for (face = m_faces.head; face; face = face->next)
        {
            rglAI_mesh_vertex *v2 = face->vertices[2];
            rglAI_mesh_vertex *v0 = face->vertices[0];
            rglAI_mesh_vertex *v1 = face->vertices[1];
            float z2 = v2->f_10 - v0->f_10;
            float z1 = v1->f_10 - v0->f_10;
            float y1 = v1->f_c - v0->f_c;
            float y2 = v2->f_c - v0->f_c;
            float x2 = v2->f_8 - v0->f_8;
            float x1 = v1->f_8 - v0->f_8;
            float nz = y2 * x1 - x2 * y1;
            float nx = y1 * z2 - z1 * y2;
            float ny = x2 * z1 - x1 * z2;
            face->f_4c = nz;
            face->f_44 = nx;
            face->f_48 = ny;
            float length = sqrtf(ny * ny + nx * nx + nz * nz);
            if (length > 1e-10f)
            {
                float inv = 1.0f / length;
                face->f_44 *= inv;
                face->f_4c *= inv;
                face->f_48 *= inv;
            }
            else
            {
                face->f_44 = 0.0f;
                face->f_48 = 1.0f;
                face->f_4c = 0.0f;
            }
        }
    }

  private:
    int m_0;       // 0x00 search stamp (rglScene::m_ai_mesh_stamp points here)
    void *m_at_8;  // 0x08 open-heap queue _M_start
    void *m_at_10; // 0x10 open-heap queue _M_finish
    void *m_at_18; // 0x18 open-heap queue _M_end_of_storage
    char pad_20[0x28 - 0x20];
    void *m_at_28; // 0x28 closed-heap queue _M_start
    void *m_at_30; // 0x30 closed-heap queue _M_finish
    void *m_at_38; // 0x38 closed-heap queue _M_end_of_storage
    char pad_40[0x48 - 0x40];
    rglAI_mesh_list<rglAI_mesh_vertex> m_vertices; // 0x48
    rglAI_mesh_list<rglAI_mesh_edge> m_edges;      // 0x68
    rglAI_mesh_list<rglAI_mesh_face> m_faces;      // 0x88
    int m_face_count;                              // 0xa8
    void *m_at_b0;                                 // 0xb0
    char pad_b8[0xd0 - 0xb8];
    float m_scale_x; // 0xd0
    float m_scale_y; // 0xd4
    float m_scale_z; // 0xd8
    int m_lod;       // 0xdc
};

#endif
