// rglGrid_node: a grid cell holding physics body parts.
#ifndef WBRE_RGL_GRID_NODE_H
#define WBRE_RGL_GRID_NODE_H

#include <cstdint>

#include "rgl_body_part.h"
#include "rgl_vec.h"

struct rglDimension
{
    int field_0; // 0x00
    int field_4; // 0x04
};

class rglGrid_node
{
  public:
    // WBRE_EQUIV _ZN12rglGrid_node25merge_intersecting_bodiesERK7rglVec3S2_RK12rglDimensioniPP12rglBody_partRi: same sorted merge of intersecting bodies; visible inline box_min/box_max definitions trigger GCC devirtualisation and a different register/frame layout
    __attribute__((noinline)) void merge_intersecting_bodies(const rglVec3 &a, const rglVec3 &b,
                                                             const rglDimension &dim, int mask,
                                                             rglBody_part **out, int &out_count)
    {
        rglBody_part *temp[8192];
        int out_i = 0;
        int temp_count = 0;
        int vec_i = 0;

        while ((unsigned long)vec_i < (unsigned long)(m_end - m_begin))
        {
            rglBody_part *body = m_begin[vec_i];
            if (body->flags & mask)
            {
                ++vec_i;
                continue;
            }

            const rglVec3 *bmax = body->box_max();
            const rglVec3 *bmin = m_begin[vec_i]->box_min();

            bool hit;
            if (dim.field_0 != 0)
                hit = !(bmax->x < a.x || b.x < bmin->x || bmax->y < a.y || b.y < bmin->y || bmax->z < a.z ||
                        b.z < bmin->z);
            else
                hit = !(bmax->x < a.x || b.x < bmin->x || bmax->y < a.y || b.y < bmin->y);

            if (!hit)
            {
                ++vec_i;
                continue;
            }

            if (out_i >= out_count)
            {
                temp[temp_count++] = body;
                ++vec_i;
                continue;
            }

            rglBody_part *existing = out[out_i];
            if ((uintptr_t)body < (uintptr_t)existing)
            {
                temp[temp_count++] = body;
                ++vec_i;
                continue;
            }
            if (body == existing)
            {
                temp[temp_count++] = body;
                ++out_i;
                ++vec_i;
                continue;
            }
            temp[temp_count++] = existing;
            ++out_i;
        }

        if (out_i < out_count)
        {
            int final_count = temp_count + (out_count - out_i);
            while (temp_count != final_count)
                temp[temp_count++] = out[out_i++];
            out_count = temp_count;
        }
        else
        {
            out_count = temp_count;
            if (temp_count == 0)
                return;
        }

        for (int k = 0; k < temp_count; ++k)
            out[k] = temp[k];
    }

    rglBody_part **m_begin; // 0x00
    rglBody_part **m_end;   // 0x08
    rglBody_part **m_cap;   // 0x10
};

#endif
