// rglManifold: a polygon mesh used for path-finding and collision.

#ifndef WBRE_RGL_MANIFOLD_H
#define WBRE_RGL_MANIFOLD_H

#include <vector>

struct rglVec3;

struct rglManifold_vertex
{
    float x;
    float y;
    float z;
};

struct rglManifold_face
{
    int vertex_count;  // 0x00
    int vertices[8];   // 0x04
    int flags;         // 0x24
    int neighbours[8]; // 0x28
    int f_48;          // 0x48
    int f_4c;          // 0x4c
    int f_50;          // 0x50
    char pad_0x54[0x90 - 0x54];
};

class rglManifold
{
  public:
    bool regions_are_same(const int &i1, const int &i2, const bool &b);

    // Face-to-face path search (A* over the face graph). Reconstructed
    // elsewhere; declared so callers emit the real call site.
    bool get_path_bwn_faces(int, int, int *, rglVec3 *, int &, int &, float const &, int, int, int, int, int,
                            bool const &);

    // WBRE_WIP _ZN11rglManifold37find_region_with_tag_for_joker_regionERKiS1_PiRiS1_S1_S1_: GCC 5.4 recursively inlines the inline self-recursive call up to its recursion-size budget, producing a much larger function; the target emits the recursive call out of line with identical control flow and data access. [demoted seed=0x6fecf86cb435c756: run #52 (m4:0x30100000=-1): stop mismatch: target=steps vs ours=pages]
    int find_region_with_tag_for_joker_region(const int &region, const int &joker_region, int *path,
                                              int &depth, const int &mask, const int &tag, const int &target)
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
                    if (a != b)
                        continue;
                }
                else
                {
                    if (tag != b)
                        return f.f_48;
                    continue;
                }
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

    std::vector<rglManifold_vertex> vertices;
    std::vector<rglManifold_face> faces;
};

#endif
