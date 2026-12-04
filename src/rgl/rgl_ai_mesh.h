// rglAI_mesh: a mesh used by the AI system.

#ifndef WBRE_RGL_AI_MESH_H
#define WBRE_RGL_AI_MESH_H

#include <algorithm>
#include <cstddef>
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

class rglAI_mesh_edge
{
  public:
    rglAI_mesh_edge *next; // 0x00
    rglAI_mesh_vertex *a;  // 0x08
    rglAI_mesh_vertex *b;  // 0x10
    char pad_18[0x48 - 0x18];
    int index; // 0x48
};

class rglAI_mesh_face
{
  public:
    rglAI_mesh_edge *edges[4]; // 0x00
    rglAI_mesh_face *next;     // 0x20
    int f_28;                  // 0x28 visit stamp
    char pad_2c[0x44 - 0x2c];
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
