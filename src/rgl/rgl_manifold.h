// rglManifold: a polygon mesh used for path-finding and collision.

#ifndef WBRE_RGL_MANIFOLD_H
#define WBRE_RGL_MANIFOLD_H

#include <algorithm>
#include <functional>
#include <vector>

#include <math.h>

#include "../../include/rgl_math.h"
#include "rgl_vec.h"

struct rglManifold_vertex
{
    rglVec3 pos;    // 0x00
    rglVec3 normal; // 0x10 face normal (w unused)
    float f_20;     // 0x20
};

struct rglManifold_face
{
    int vertex_count;  // 0x00
    int vertices[4];   // 0x04 polygon vertex indices
    int edges[4];      // 0x14 per-edge tag
    int flags;         // 0x24
    int neighbours[4]; // 0x28 neighbouring regions per edge
    int weights[4];    // 0x38 per-edge weight
    int f_48;          // 0x48
    int f_4c;          // 0x4c
    int f_50;          // 0x50
    char pad_0x54[0x68 - 0x54];
    int f_68; // 0x68
    char pad_0x6c[0x74 - 0x6c];
    rglVec3 centroid; // 0x74 sum of the face's vertex positions
    char pad_0x84[0x90 - 0x84];
};

struct rglManifold_face;

// Priority-queue entry of the manifold path finder; compared by estimated total cost.
struct que_element
{
    int face;  // 0x00 face index the entry stands for
    float f_4; // 0x04 cost from the start
    float f_8; // 0x08 estimated total cost
    bool operator<(const que_element &other) const
    {
        return f_8 > other.f_8;
    }
};

class rglManifold
{
  public:
    rglManifold()
    {
        f_30 = 0;
        f_38 = 0;
        f_40 = 0;
    }

    // Rebuilds the face graph (edge list, neighbours and centroids); defined
    // out of line elsewhere, declared so callers emit the real call site.
    void recompute();

    // Whether regions i1 and i2 belong to the same region group: the two
    // face tags, or (with `b`) the joker tags of the two faces.
    // WBRE_EQUIV _ZN11rglManifold16regions_are_sameERKiS1_RKb: same tag/joker reads, same four equality tests and short-circuit order; only register allocation and block layout differ.
    bool regions_are_same(const int &i1, const int &i2, const bool &b)
    {
        int tag1 = faces[i1].f_48;
        int alt1 = -2;
        int alt2 = -1;
        if (tag1 == 99999999 && b)
        {
            tag1 = faces[i1].f_4c;
            alt2 = faces[i1].f_50;
        }
        int tag2 = faces[i2].f_48;
        if (tag2 == 99999999 && b)
        {
            int joker = faces[i2].f_50;
            alt1 = joker < 0 ? -2 : joker;
            tag2 = faces[i2].f_4c;
        }
        return tag2 == tag1 || alt1 == tag1 || tag2 == alt2 || alt1 == alt2;
    }

    // Face-to-face path search (A* over the face graph). Reconstructed
    // elsewhere; declared so callers emit the real call site.
    bool get_path_bwn_faces(int, int, int *, rglVec3 *, int &, int &, float const &, int, int, int, int, int,
                            bool const &);

    // WBRE_EQUIV _ZN11rglManifold37find_region_with_tag_for_joker_regionERKiS1_PiRiS1_S1_S1_: same region walk, path scan, tag/mask tests and recursion (kept out of line by noinline); only block order and register allocation differ.
    __attribute__((noinline)) int find_region_with_tag_for_joker_region(const int &region,
                                                                        const int &joker_region, int *path,
                                                                        int &depth, const int &mask,
                                                                        const int &tag, const int &target)
    {
        for (int i = 0; i < faces[region].vertex_count; ++i)
        {
            int next = faces[region].neighbours[i];
            if (depth >= 0)
            {
                if (next == path[0])
                    continue;
                int j = 0;
                do
                {
                    ++j;
                    if (depth < j)
                        goto not_in_path;
                } while (next != path[j]);
                continue;
            }
        not_in_path:
            if (next < 0)
                continue;
            const rglManifold_face &f = faces[next];
            if (f.f_48 < 0)
            {
                if (f.flags != target)
                    continue;
            }
            else if (f.flags != target)
            {
                int a = faces[joker_region].flags & mask;
                int b = f.flags & mask;
                if (a == tag)
                {
                    if (a == b)
                        return f.f_48;
                    continue;
                }
                if (tag != b)
                    return f.f_48;
                continue;
            }
            int old = depth;
            ++depth;
            path[depth] = region;
            int result =
                find_region_with_tag_for_joker_region(next, joker_region, path, depth, mask, tag, target);
            depth = old;
            if (result >= 0)
                return result;
        }
        return -1;
    }

    // Walks the joker region's untagged neighbours (tag 99999999) depth-first
    // and records the first two distinct tags found around them in f_4c and
    // f_50; `path[0..depth]` holds the regions already on the walk.
    void find_accessible_regions_for_joker_region(const int &joker_region, const int &region, int *path,
                                                  int &depth)
    {
        for (int i = 0; i < faces[region].vertex_count; ++i)
        {
            int next = faces[region].neighbours[i];
            bool on_path = false;
            for (int j = 0; j <= depth; ++j)
            {
                if (next == path[j])
                {
                    on_path = true;
                    break;
                }
            }
            if (on_path || next < 0)
                continue;
            int tag = faces[next].f_48;
            if (tag != 99999999)
            {
                rglManifold_face &joker = faces[joker_region];
                if (joker.f_4c == -1)
                {
                    joker.f_4c = tag;
                    continue;
                }
                if (tag != joker.f_4c)
                {
                    joker.f_50 = tag;
                    break;
                }
            }
            else
            {
                int old = depth;
                ++depth;
                path[depth] = region;
                find_accessible_regions_for_joker_region(joker_region, next, path, depth);
                depth = old;
                if (faces[joker_region].f_50 != -1)
                    break;
            }
        }
    }

    // WBRE_EQUIV _ZN11rglManifold14add_extra_faceEiPK7rglVec3: fails fuzz --runs 1500 --seed 0x9e3779b97f4a7c15 (run #500): written pages differ: target_only=['0xf00000000'] ou; was EQUIV: identical resizes,
    // cross/normalise math (1e-10 test, isnan sqrtf path, (0,1,0) fallback), the
    // packed vertex stores and the face neighbour/centroid writes; only register
    // allocation and the polarity/layout of the cold normal-scaling block differ.
    // Appends a face over `vertex_count` consecutive points (each an rglVec3
    // whose x/y/z are the vertex position); the face normal is the cross
    // product of the first two edges.
    void add_extra_face(int vertex_count, rglVec3 const *points)
    {
        int base = (int)vertices.size();
        vertices.resize(base + vertex_count);

        rglVec3 a = points[1] - points[0];
        rglVec3 b = points[2] - points[0];
        rglVec3 n = cross(a, b);
        float len2 = n.x * n.x + n.y * n.y + n.z * n.z;
        float len = std::isnan(len2) ? sqrtf(len2) : sqrtf(len2);
        if (len > 1e-10f)
        {
            float inv = 1.0f / len;
            n.x *= inv;
            n.y *= inv;
            n.z *= inv;
        }
        else
        {
            n.x = 0.0f;
            n.y = 1.0f;
            n.z = 0.0f;
        }

        float sum_x = 0.0f;
        float sum_y = 0.0f;
        float sum_z = 0.0f;
        rglManifold_vertex *dst = &vertices[base];
        rglVec3 const *src = points;
        for (int i = 0; i < vertex_count; ++i)
        {
            dst->pos = *src;
            dst->normal = n;
            dst->f_20 = 0.0f;
            sum_x += src->x;
            sum_y += src->y;
            sum_z += src->z;
            ++dst;
            ++src;
        }

        int index = (int)faces.size();
        faces.resize(index + 1);
        rglManifold_face &face = faces[index];
        face.centroid.x = sum_x;
        face.vertex_count = vertex_count;
        face.centroid.y = sum_y;
        face.centroid.z = sum_z;
        face.flags = 0;
        face.f_68 = 0;
        for (int i = 0; i < vertex_count; ++i)
        {
            face.neighbours[i] = -1;
            face.weights[i] = 0;
            face.vertices[i] = base + i;
        }
    }

    // WBRE_EQUIV _ZN11rglManifold22line_to_point_is_clearEi7rglVec2iRKS0_ii: same region walk, edge tests and returns; only register allocation/block order differ.
    // Walks the face graph from `region` towards `region_to`, testing each face's
    // edges against the segment from `from` to `to`. Returns false when the
    // segment leaves the allowed `mask` region tags or the walk runs out of
    // steps.
    __attribute__((noinline)) bool line_to_point_is_clear(int region, rglVec2 from, int region_to,
                                                          rglVec2 const &to, int mask, int max_steps)
    {
        bool result = regions_are_same(region, region_to, true);
        if (!result)
            return result;
        if (region < 0)
            return region_to == -1;
        if (region_to < 0)
            return region_to == -1;

        float dy = to.y - from.y;
        float dx = to.x - from.x;
        if (dx * dx + dy * dy < 0.0001f)
            return result;
        bool by_x = dx <= -0.001f || dx >= 0.001f;
        if (region == region_to)
            return result;
        if (max_steps <= 0)
            return false;

        int last_edge = -1;
        int steps = 0;
        int cur = region;
        for (;;)
        {
            ++steps;
            rglManifold_face const &face = faces[cur];
            int count = face.vertex_count;
            int best = -1;
            int edge = 1;
            for (int i = 0; i < count; ++i, ++edge)
            {
                if (face.edges[i] == last_edge)
                    continue;
                rglManifold_vertex const &a = vertices[face.vertices[i]];
                rglManifold_vertex const &b = vertices[face.vertices[edge % count]];
                float t = ((from.x - a.pos.x) * dy - (from.y - a.pos.y) * dx) /
                          (dy * (b.pos.x - a.pos.x) - dx * (b.pos.y - a.pos.y));
                float hit = by_x ? ((a.pos.x - from.x) + (b.pos.x - a.pos.x) * t) / dx
                                 : ((a.pos.y - from.y) + (b.pos.y - a.pos.y) * t) / dy;
                if (t < 0.07f)
                    continue;
                if (t > 0.93f)
                    continue;
                if (hit >= 0.0f && hit <= 1.0f)
                {
                    best = i;
                    break;
                }
                if (hit >= -0.1f)
                    best = i;
            }
            if (best < 0)
                return region_to == cur;
            int next = face.neighbours[best];
            last_edge = face.edges[best];
            if (next < 0)
                return region_to == cur;
            if ((float)face.weights[best] > 100.0f)
                return region_to == cur;
            if ((faces[next].flags & mask) == mask)
            {
                if (region_to == next)
                    return result;
                if (max_steps <= steps)
                    return false;
                cur = next;
                continue;
            }
            return region_to == cur;
        }
    }

    std::vector<rglManifold_vertex> vertices; // 0x00
    std::vector<rglManifold_face> faces;      // 0x18
    long long f_30;                           // 0x30 path-finder edge buffer
    long long f_38;                           // 0x38
    long long f_40;                           // 0x40
    std::vector<que_element> open;            // 0x48 A* open list
    char pad_60[0x68 - 0x60];                 // 0x60
    int f_68;                                 // 0x68
    int f_6c;                                 // 0x6c
    int f_70;                                 // 0x70
    char pad_74[0x78 - 0x74];                 // 0x74
    int f_78;                                 // 0x78
    int f_7c;                                 // 0x7c
    int f_80;                                 // 0x80
    char pad_84[0x88 - 0x84];                 // 0x84
    int stamp;                                // 0x88 A* visit stamp
};

#endif
