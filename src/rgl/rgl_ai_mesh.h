// rglAI_mesh: a mesh used by the AI system.

#ifndef WBRE_RGL_AI_MESH_H
#define WBRE_RGL_AI_MESH_H

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <list>
#include <math.h>
#include <vector>

#include "rgl_io.h"

class rglAI_mesh_face;

// Priority-queue entries of the AI path finder; compared by total cost only.
struct rglAIque_element
{
    rglAI_mesh_face *face; // 0x00
    float f_8;             // 0x08 cost from the start
    float f_c;             // 0x0c estimated total cost
    // A user-provided default constructor makes the type non-trivial, so the
    // heap vector's growth path moves old entries element-by-element (inline
    // movq loop) instead of the trivial-path std::copy -> memmove the binary
    // never calls.
    rglAIque_element() {}
    bool operator<(const rglAIque_element &other) const
    {
        return f_c > other.f_c;
    }
};
struct rglAIque_element2
{
    void *f_0;  // 0x00
    float f_8;  // 0x08
    float f_c;  // 0x0c
    void *f_10; // 0x10
    bool operator<(const rglAIque_element2 &other) const
    {
        return f_c > other.f_c;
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

template <class T> class rglList
{
  public:
    struct pool
    {
        std::list<T *> pages; // 0x00
        int page_size;        // 0x18
        T *free;              // 0x20
    };

    // WBRE_WIP _ZN7rglListI15rglAI_mesh_faceE13push_back_newEv: identical face clear() but GCC 5.4 assigns the page-fill loop's pointer/index the opposite registers
    // WBRE_WIP _ZN7rglListI15rglAI_mesh_edgeE13push_back_newEv: byte-identical except the page-fill (ctor) loop's element pointer/counter registers are swapped (target rax/rdx, ours rdx/rax); fuzz only diverges on the unhooked __cxa_throw_bad_array_new_length path.
    T *push_back_new()
    {
        pool *p = m_pool;
        T *v;
        if (p->free)
        {
            v = p->free;
        }
        else
        {
            T *block = new T[p->page_size];
            p->pages.push_back(block);
            for (int i = 0; i < p->page_size - 1; i++)
                block[i].next = &block[i + 1];
            __builtin_memcpy(&v, &block, sizeof v);
            block[p->page_size - 1].next = 0;
        }
        p->free = v->next;
        v->clear();
        if (m_head)
        {
            m_tail->next = v;
            m_tail = v;
            ++m_count;
            return v;
        }
        m_head = v;
        m_tail = v;
        ++m_count;
        return v;
    }

    // Returns the whole live list to the pool's free list.
    void clear()
    {
        if (m_head)
        {
            pool *p = m_pool;
            T *tail = m_head;
            while (tail->next)
                tail = tail->next;
            tail->next = p->free;
            p->free = m_head;
            m_head = 0;
            m_tail = 0;
            m_count = 0;
        }
    }

    T *m_head;    // 0x00
    T *m_tail;    // 0x08
    pool *m_pool; // 0x10
    int m_count;  // 0x18
};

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
class rglMesh;
class rglTerrain_map;

class rglAI_mesh_edge
{
  public:
    rglAI_mesh_edge *next; // 0x00
    rglAI_mesh_vertex *a;  // 0x08
    rglAI_mesh_vertex *b;  // 0x10
    rglAI_mesh_face *f_18; // 0x18
    rglAI_mesh_face *f_20; // 0x20
    int f_28;              // 0x28 attached-face count
    bool f_2c;             // 0x2c
    char pad_2d[3];
    float f_30[2]; // 0x30 residual normal z per adjacent face
    float f_38[4]; // 0x38 slope pairs per adjacent face
    int index;     // 0x48
    float f_4c;    // 0x4c midpoint x
    float f_50;    // 0x50 midpoint y
    float f_54;    // 0x54 midpoint z

    rglAI_mesh_edge()
    {
        clear();
    }

    void clear()
    {
        next = 0;
        f_2c = false;
        a = 0;
        b = 0;
        f_18 = 0;
        f_20 = 0;
        f_28 = 0;
        f_30[0] = 1.0f;
        f_30[1] = 1.0f;
        f_38[0] = 0.0f;
        f_38[1] = 0.0f;
        f_38[2] = 0.0f;
        f_38[3] = 0.0f;
        index = 0;
        f_4c = 0.0f;
        f_50 = 0.0f;
        f_54 = 0.0f;
    }
};

class rglAI_mesh_face
{
  public:
    rglAI_mesh_edge *edges[4]; // 0x00
    rglAI_mesh_face *next;     // 0x20
    int f_28;                  // 0x28 visit stamp
    char pad_2c[4];
    long long f_30;                 // 0x30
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
    int f_98;                       // 0x98 default 1
    bool f_9c;                      // 0x9c
    char pad_9d[3];
    int f_a0;  // 0xa0
    bool f_a4; // 0xa4

    rglAI_mesh_face()
    {
        clear();
    }

    // Replaces the edge in slot `slot`: the old edge loses this face (the edge
    // keeps at most two faces) and `edge`, if not null, becomes this face's new
    // edge.
    __attribute__((noinline)) void set_edge(const int &slot, rglAI_mesh_edge *edge)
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

    void clear()
    {
        next = 0;
        f_30 = 0;
        f_28 = 0;
        f_98 = 1;
        f_9c = false;
        vertices[0] = 0;
        vertices[1] = 0;
        vertices[2] = 0;
        vertices[3] = 0;
        vertex_count = 0;
        edges[0] = 0;
        edges[1] = 0;
        edges[2] = 0;
        edges[3] = 0;
        f_a0 = 0;
        f_a4 = true;
        f_38 = 0.0f;
        f_3c = 0.0f;
        f_40 = 0.0f;
        f_44 = 0.0f;
        f_48 = 0.0f;
        f_4c = 1.0f;
        neighbours[0] = 0;
        neighbours[1] = 0;
        neighbours[2] = 0;
        neighbours[3] = 0;
    }
};

// The edge and face versions of push_back_new stay out of line (as in the
// original build); the vertex version is called out of line in subdivide_edge
// but inlined in read_stream, so it keeps the generic inline definition.
template <> __attribute__((noinline)) inline rglAI_mesh_edge *rglList<rglAI_mesh_edge>::push_back_new()
{
    pool *p = m_pool;
    rglAI_mesh_edge *v;
    if (p->free)
    {
        v = p->free;
    }
    else
    {
        rglAI_mesh_edge *block = new rglAI_mesh_edge[p->page_size];
        p->pages.push_back(block);
        for (int i = 0; i < p->page_size - 1; i++)
            block[i].next = &block[i + 1];
        __builtin_memcpy(&v, &block, sizeof v);
        block[p->page_size - 1].next = 0;
    }
    p->free = v->next;
    v->clear();
    if (m_head)
    {
        m_tail->next = v;
        m_tail = v;
        ++m_count;
        return v;
    }
    m_head = v;
    m_tail = v;
    ++m_count;
    return v;
}

template <> __attribute__((noinline)) inline rglAI_mesh_face *rglList<rglAI_mesh_face>::push_back_new()
{
    pool *p = m_pool;
    rglAI_mesh_face *v;
    if (p->free)
    {
        v = p->free;
    }
    else
    {
        rglAI_mesh_face *block = new rglAI_mesh_face[p->page_size];
        p->pages.push_back(block);
        for (int i = 0; i < p->page_size - 1; i++)
            block[i].next = &block[i + 1];
        __builtin_memcpy(&v, &block, sizeof v);
        block[p->page_size - 1].next = 0;
    }
    p->free = v->next;
    v->clear();
    if (m_head)
    {
        m_tail->next = v;
        m_tail = v;
        ++m_count;
        return v;
    }
    m_head = v;
    m_tail = v;
    ++m_count;
    return v;
}

template <class T> struct rglAI_mesh_list
{
    T *head;    // 0x00
    T *tail;    // 0x08
    void *pool; // 0x10
    int count;  // 0x18
};

// One point of an AI path: a position on a mesh edge plus the edge itself.
struct rglPath_edge
{
    float x;               // 0x00
    float y;               // 0x04
    float z;               // 0x08
    char pad_c[4];         // 0x0c
    rglAI_mesh_edge *edge; // 0x10
};

// The heap queues are kept as raw pointers so the class destructor stays a
// plain two-free function; the heap operations cast the fields to a vector
// view. The three freelists point at static pools (.bss in the target).
class rglAI_mesh
{
  public:
    rglAI_mesh();
    void safe_remove_face(rglAI_mesh_face *face);
    void build_from_terrain_map(rglTerrain_map *, int);
    void build_face_mesh(rglMesh &);
    void build_edge_mesh(rglMesh &);
    void build_vertex_mesh(rglMesh &);
    rglAI_mesh_face *face_head() const
    {
        return m_faces.m_head;
    }

    ~rglAI_mesh()
    {
        if (m_at_28)
            ::operator delete(m_at_28);
        if (m_at_8)
            ::operator delete(m_at_8);
    }

    // WBRE_EQUIV _ZN10rglAI_mesh18get_path_bwn_facesEP15rglAI_mesh_faceS1_PS1_P12rglPath_edgeRiS5_RKiRKf: same heap setup, A* expansion and path collapse; a user-provided default constructor on the priority-queue entry keeps the heap vector's growth on the binary's inline movq move (the trivial-path std::copy -> memmove the binary never calls); GCC 5.4 schedules the priority-queue and edge-interpolation float temporaries in different SSE registers
    bool get_path_bwn_faces(rglAI_mesh_face *start, rglAI_mesh_face *goal, rglAI_mesh_face **path_faces,
                            rglPath_edge *path_edges, int &path_length, int &iterations, int const &side,
                            float const &t)
    {
        rglAIque_vector *open = reinterpret_cast<rglAIque_vector *>(&m_at_8);
        *open = rglAIque_vector();

        advance_stamp();

        float dx = goal->f_38 - start->f_38;
        float dy = goal->f_3c - start->f_3c;
        float dist = sqrtf(dx * dx + dy * dy);

        start->f_30 = (long long)start;
        start->f_28 = m_0 + 1;

        rglAIque_element element;
        element.face = start;
        element.f_8 = 0.0f;
        element.f_c = dist;
        open->push_back(element);
        std::push_heap(open->begin(), open->end(), std::less<rglAIque_element>());

        iterations = 0;

        while (goal->f_28 <= m_0)
        {
            // The guard reads the local element (the start element on the first
            // pass, the previously popped element afterwards) and bails on NaN.
            if (open->begin() == open->end() || !(element.f_8 < 1000000.0f))
            {
                path_length = 0;
                return false;
            }

            iterations = iterations + 1;

            element = open->front();
            std::pop_heap(open->begin(), open->end(), std::less<rglAIque_element>());
            open->pop_back();

            rglAI_mesh_face *face = element.face;
            float cost = element.f_8;
            int stamp = m_0;

            for (int i = 0; i < face->vertex_count; i++)
            {
                rglAI_mesh_face *neighbour = face->neighbours[i];
                if (!neighbour || !neighbour->f_a4 || neighbour->f_28 > stamp)
                    continue;

                neighbour->f_30 = (long long)face;
                neighbour->f_28 = stamp + 1;

                rglAI_mesh_edge *edge = face->edges[i];
                // The target reads edge->f_18 before forming the sqrt argument
                // (the compare sits ahead of the sqrt in the disassembly), so a
                // null edge faults before any sqrtf call.
                bool on_first = (neighbour == edge->f_18);
                float ndx = face->f_38 - neighbour->f_38;
                float ndy = face->f_3c - neighbour->f_3c;
                float g = cost + sqrtf(ndx * ndx + ndy * ndy);
                if (on_first)
                    g += edge->f_38[side];
                else
                    g += edge->f_38[side + 2];

                float hx = goal->f_38 - neighbour->f_38;
                float hy = goal->f_3c - neighbour->f_3c;
                float h = sqrtf(hx * hx + hy * hy);

                rglAIque_element next_elem;
                next_elem.face = neighbour;
                next_elem.f_8 = g;
                next_elem.f_c = g + h;
                open->push_back(next_elem);
                std::push_heap(open->begin(), open->end(), std::less<rglAIque_element>());
            }

            face->f_28 = stamp + 2;
        }

        rglAI_mesh_face *chain[0x2005];
        int count;
        if (start == goal)
        {
            chain[0] = start;
            count = 1;
        }
        else
        {
            rglAI_mesh_face *f = goal;
            count = 0;
            while (true)
            {
                chain[count] = f;
                f = (rglAI_mesh_face *)f->f_30;
                count = count + 1;
                if (f == start || count > 0x1fff)
                    break;
            }
            chain[count] = start;
            count = count + 1;
        }

        int path_count;
        int face_last;
        int edge_last;
        if (count <= 0x3ff)
        {
            path_count = count;
            face_last = count - 1;
            edge_last = count - 1;
        }
        else
        {
            path_count = 0x400;
            face_last = 0x3ff;
            edge_last = 0x3ff;
        }
        int stop = count - 1 - path_count;
        path_length = path_count;

        int chain_index = count - 2;
        int out_index = 0;
        rglAI_mesh_face *current = start;
        rglAI_mesh_face *next = start;

        while (true)
        {
            int vertex_count = current->vertex_count;
            path_faces[out_index] = next;

            int k = 0;
            if (vertex_count > 0)
            {
                while (k < vertex_count && current->neighbours[k] != next)
                    k++;
                if (k >= vertex_count)
                    k = 0;
            }

            rglAI_mesh_edge *edge = current->edges[k];
            path_edges[out_index].edge = edge;
            path_edges[out_index].x = edge->a->f_8 + (edge->b->f_8 - edge->a->f_8) * t;
            path_edges[out_index].y = edge->a->f_c + (edge->b->f_c - edge->a->f_c) * t;
            path_edges[out_index].z = edge->a->f_10 + (edge->b->f_10 - edge->a->f_10) * t;
            out_index = out_index + 1;

            current = next;
            if (chain_index == stop)
                break;
            next = chain[chain_index];
            chain_index = chain_index - 1;
        }

        if (path_count != 1)
        {
            // The target copies edge, x, y, z but leaves the 4-byte pad alone.
            for (int i = 0; i < path_count - 1; i++)
            {
                path_edges[i].edge = path_edges[i + 1].edge;
                path_edges[i].x = path_edges[i + 1].x;
                path_edges[i].y = path_edges[i + 1].y;
                path_edges[i].z = path_edges[i + 1].z;
            }
        }

        rglAI_mesh_face *goal_face = path_faces[face_last];
        path_edges[edge_last].x = goal_face->f_38;
        path_edges[edge_last].y = goal_face->f_3c;
        path_edges[edge_last].z = goal_face->f_40;
        return true;
    }

    // WBRE_EQUIV _ZN10rglAI_mesh11read_streamER19rglIO_binary_stream: same list clear, allocation, read order and face rebuild; GCC 5.4 assigns the vertex/edge arrays and stream pointer to different registers, shifting the inlined vertex-list page-fill loop
    // Replaces the mesh contents with the serialized form written by dump_to_stream.
    void read_stream(rglIO_binary_stream &stream)
    {
        m_vertices.clear();
        m_edges.clear();
        m_faces.clear();

        int vertex_count;
        stream >> vertex_count;
        rglAI_mesh_vertex **vertices = new rglAI_mesh_vertex *[vertex_count];
        for (int i = 0; i < vertex_count; i++)
        {
            rglAI_mesh_vertex *v = m_vertices.push_back_new();
            vertices[i] = v;
            stream >> v->f_8;
            stream >> v->f_c;
            stream >> v->f_10;
        }

        int edge_count;
        stream >> edge_count;
        rglAI_mesh_edge **edges = new rglAI_mesh_edge *[edge_count];
        for (int i = 0; i < edge_count; i++)
        {
            int tmp;
            rglAI_mesh_edge *e = m_edges.push_back_new();
            edges[i] = e;
            stream >> tmp;
            stream >> tmp;
            e->a = vertices[tmp];
            stream >> tmp;
            e->b = vertices[tmp];
            stream >> tmp;
            stream >> tmp;
        }

        int face_count;
        stream >> face_count;
        for (int i = 0; i < face_count; i++)
        {
            rglAI_mesh_face *f = m_faces.push_back_new();
            stream >> f->vertex_count;
            for (int j = 0; j < f->vertex_count; j++)
            {
                int idx;
                stream >> idx;
                f->vertices[j] = vertices[idx];
            }
            for (int j = 0; j < f->vertex_count; j++)
            {
                int idx;
                stream >> idx;
                f->set_edge(j, edges[idx]);
            }
            stream >> f->f_98;
            if (f->f_98 <= 0)
                f->f_98 = 0;
            else
                stream >> f->f_a0;
        }

        delete[] vertices;
        delete[] edges;
    }

    // WBRE_EQUIV _ZN10rglAI_mesh14dump_to_streamER19rglIO_binary_stream: second face-index loop compares operands in the opposite order
    void dump_to_stream(rglIO_binary_stream &stream)
    {
        int vertex_count = m_vertices.m_count;
        int edge_count = m_edges.m_count;
        int face_count = m_faces.m_count;
        stream << vertex_count;
        int index = 0;
        for (rglAI_mesh_vertex *v = m_vertices.m_head; v; v = v->next)
        {
            stream << v->f_8 << v->f_c << v->f_10;
            v->f_18 = index++;
        }
        stream << edge_count;
        index = 0;
        for (rglAI_mesh_edge *e = m_edges.m_head; e; e = e->next)
        {
            stream << -1;
            stream << e->a->f_18;
            stream << e->b->f_18;
            stream << -1;
            stream << -1;
            e->index = index++;
        }
        stream << face_count;
        for (rglAI_mesh_face *f = m_faces.m_head; f; f = f->next)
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
            for (rglAI_mesh_face *f = m_faces.m_head; f; f = f->next)
                f->f_28 = 0;
            m_0 = 3;
        }
        else
            m_0 += 3;
    }

    // WBRE_EQUIV _ZN10rglAI_mesh19compute_edge_slopesEP14rglTerrain_map: same edge-normal, face projection and double-threshold slope arithmetic; GCC 5.4 hoists the edge direction out of the face loop and assigns the many float temporaries to different SSE registers/stack slots
    void compute_edge_slopes(rglTerrain_map *)
    {
        for (rglAI_mesh_edge *edge = m_edges.m_head; edge; edge = edge->next)
        {
            float x = edge->b->f_8 - edge->a->f_8;
            float y = edge->b->f_c - edge->a->f_c;
            float z = edge->b->f_10 - edge->a->f_10;
            float length = sqrtf(y * y + x * x + z * z);
            if (1e-10f < length)
            {
                float inv = 1.0f / length;
                x *= inv;
                y *= inv;
                z *= inv;
            }
            else
            {
                x = 0.0f;
                y = 1.0f;
                z = 0.0f;
            }

            float edge_z = edge->f_54;
            for (int i = 0; i < edge->f_28; i++)
            {
                rglAI_mesh_face *face = (&edge->f_18)[i];
                float v = 1.0f;
                if (edge_z < face->f_40)
                {
                    float dot = (face->f_48 * y + face->f_44 * x + face->f_4c * z) * 0.2f;
                    float nx = face->f_44 - dot * x;
                    float ny = face->f_48 - dot * y;
                    float nz = face->f_4c - dot * z;
                    float nlen = sqrtf(ny * ny + nx * nx + nz * nz);
                    if (1e-10f < nlen)
                    {
                        float ninv = 1.0f / nlen;
                        v = ninv * nz;
                        edge->f_30[i] = v;
                    }
                    else
                    {
                        v = 0.0f;
                        edge->f_30[i] = 0.0f;
                    }

                    if (v < 0.56f)
                        edge->f_38[i * 2] = (0.56f - v) * 600.0f + 15.0f + 7.5 + 3.75;
                    else if (v < 0.61)
                        edge->f_38[i * 2] = (0.61 - v) * 300.0 + 7.5 + 3.75;
                    else if (v < 0.66)
                        edge->f_38[i * 2] = (0.66 - v) * 150.0 + 3.75;
                    else if (v < 0.71)
                        edge->f_38[i * 2] = (0.71 - v) * 75.0;
                    else
                        edge->f_38[i * 2] = 0.0f;
                }
                else
                {
                    edge->f_30[i] = 1.0f;
                    v = 1.0f;
                    edge->f_38[i * 2] = 0.0f;
                }

                if (v < 0.64f)
                    edge->f_38[i * 2 + 1] = (0.64f - v) * 600.0f + 15.0f + 7.5 + 3.75;
                else if (v < 0.69)
                    edge->f_38[i * 2 + 1] = (0.69 - v) * 300.0 + 7.5 + 3.75;
                else if (v < 0.74)
                    edge->f_38[i * 2 + 1] = (0.74 - v) * 150.0 + 3.75;
                else if (v < 0.79)
                    edge->f_38[i * 2 + 1] = (0.79 - v) * 75.0;
                else
                    edge->f_38[i * 2 + 1] = 0.0f;
            }
        }
    }

    // WBRE_EQUIV _ZN10rglAI_mesh25recompute_face_neighboursEv: centre loop keeps faces head live in rbx across all passes and schedules the per-axis stores after the adds; same operations, different register allocation/scheduling
    void recompute_face_neighbours()
    {
        rglAI_mesh_face *face;
        rglAI_mesh_edge *edge;
        for (face = m_faces.m_head; face; face = face->next)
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

        for (edge = m_edges.m_head; edge; edge = edge->next)
        {
            rglAI_mesh_vertex *a = edge->a;
            rglAI_mesh_vertex *b = edge->b;
            edge->f_54 = (a->f_10 + b->f_10) * 0.5f;
            edge->f_50 = (a->f_c + b->f_c) * 0.5f;
            edge->f_4c = (a->f_8 + b->f_8) * 0.5f;
        }

        for (face = m_faces.m_head; face; face = face->next)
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

    // WBRE_EQUIV _ZN10rglAI_mesh14subdivide_edgeEv: same edge search, midpoint construction and per-face re-triangulation; GCC 5.4 inlines the vertex-list push_back_new at its call site while the target calls it out of line (read_stream keeps it inlined in the target), shifting the frame and call layout
    bool subdivide_edge()
    {
        rglAI_mesh_edge *edge = 0;
        int count = 0;
        for (rglAI_mesh_edge *e = m_edges.m_head; e; e = e->next)
        {
            if (e->f_2c)
            {
                count++;
                edge = e;
            }
        }
        if (count != 1)
            return false;

        rglAI_mesh_vertex *mid = m_vertices.push_back_new();
        mid->f_8 = (edge->a->f_8 + edge->b->f_8) * 0.5f;
        mid->f_c = (edge->a->f_c + edge->b->f_c) * 0.5f;
        mid->f_10 = (edge->a->f_10 + edge->b->f_10) * 0.5f;

        rglAI_mesh_edge *split = m_edges.push_back_new();
        split->a = edge->a;
        split->b = mid;
        split->f_2c = true;

        rglAI_mesh_face *faces[2];
        faces[0] = edge->f_20;
        faces[1] = edge->f_18;

        for (int fi = 0; fi < edge->f_28; fi++)
        {
            rglAI_mesh_face *face = faces[fi];
            int n = face->vertex_count;
            rglAI_mesh_edge *face_edges[4];
            rglAI_mesh_vertex *face_verts[4];
            int indices[4];
            int last = -1;
            rglAI_mesh_edge *last_new = split;

            if (n < 1)
            {
                face->set_edge(0, 0);
                face->set_edge(1, 0);
                face->set_edge(2, 0);
                face->set_edge(3, 0);
                last = -1;
            }
            else
            {
                for (int j = 0; j < n; j++)
                {
                    face_edges[j] = face->edges[j];
                    face_verts[j] = face->vertices[j];
                }
                face->set_edge(0, 0);
                face->set_edge(1, 0);
                face->set_edge(2, 0);
                face->set_edge(3, 0);

                int k = 0;
                for (int j = 0; j < n; j++)
                {
                    if (face_verts[j] != edge->a && face_verts[j] != edge->b)
                        indices[k++] = j;
                }
                last = k - 1;
                if (k == 2)
                {
                    int diff = indices[0] - indices[1];
                    if ((diff ^ (diff >> 31)) - (diff >> 31) != 1)
                    {
                        int tmp = indices[0];
                        indices[0] = indices[1];
                        indices[1] = tmp;
                    }
                }

                if (k != 0)
                {
                    for (int t = 0; t < k; t++)
                    {
                        int cur = indices[t];
                        rglAI_mesh_face *nf = m_faces.push_back_new();
                        nf->vertex_count = 3;
                        int prev = (cur + n - 1) % n;
                        nf->vertices[0] = face_verts[prev];
                        nf->vertices[1] = face_verts[cur];
                        nf->vertices[2] = mid;
                        nf->set_edge(0, face_edges[prev]);
                        if ((nf->vertices[2] == last_new->a && nf->vertices[0] == last_new->b) ||
                            (last_new->b == nf->vertices[2] && last_new->a == nf->vertices[0]))
                            nf->set_edge(2, last_new);
                        else
                            nf->set_edge(2, edge);
                        rglAI_mesh_edge *ne = m_edges.push_back_new();
                        nf->set_edge(1, ne);
                        ne->a = nf->vertices[1];
                        ne->b = nf->vertices[2];
                        last_new = ne;
                    }
                }
            }

            face->vertex_count = 3;
            int last_index = indices[last];
            face->vertices[0] = face_verts[last_index];
            face->vertices[1] = face_verts[(last_index + 1) % n];
            face->vertices[2] = mid;
            face->set_edge(0, face_edges[last_index]);
            if ((face->vertices[1] == split->a && face->vertices[2] == split->b) ||
                (split->b == face->vertices[1] && split->a == face->vertices[2]))
                face->set_edge(1, split);
            else
                face->set_edge(1, last_new);
            face->set_edge(2, last_new);
        }

        edge->a = mid;
        return true;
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
    rglList<rglAI_mesh_vertex> m_vertices; // 0x48
    rglList<rglAI_mesh_edge> m_edges;      // 0x68
    rglList<rglAI_mesh_face> m_faces;      // 0x88
    int m_face_count;                      // 0xa8
    void *m_at_b0;                         // 0xb0
    char pad_b8[0xd0 - 0xb8];
    float m_scale_x; // 0xd0
    float m_scale_y; // 0xd4
    float m_scale_z; // 0xd8
    int m_lod;       // 0xdc
};

#endif
