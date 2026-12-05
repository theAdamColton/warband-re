// rglTerrain_map: height-field lookup for the terrain grid.
#ifndef WBRE_RGL_TERRAIN_MAP_H
#define WBRE_RGL_TERRAIN_MAP_H

#include <cmath>
#include <math.h>

#include "rgl_vec.h"

class rglTerrain_map
{
  public:
    // Height-field cell: height, flags, and two per-cell payload words.
    struct cell
    {
        float height; // 0x00
        int flags;    // 0x04
        int field_8;  // 0x08
        int field_c;  // 0x0c
    };

    // WBRE_WIP _ZNK14rglTerrain_map13get_height_atE7rglVec2RfRi: identical height-field lookup and bilinear/triangle interpolation; GCC 5.4 allocates registers and folds the index clamps/branches differently (616 vs 718 bytes) [demoted seed=0x8464d3850fc96088: stop mismatch: target=fault:0xffff96c29dda8 vs ours=fault:0xffff96c29ddb0]
    void get_height_at(rglVec2 pos, float &height, int &info) const
    {
        float inv = 1.0f / m_cell_size;
        float gx = pos.x * inv;
        float gy = pos.y * inv;

        int ix = (int)(gx > 0.0f ? gx : gx - 0.9999998807907104f);
        long row_off;
        long next_row_off;
        if (ix < 0)
        {
            row_off = 0;
            next_row_off = 8;
        }
        else
        {
            if (ix >= m_dim_x)
                ix = m_dim_x - 1;
            row_off = (long)ix * 8;
            next_row_off = row_off + 8;
        }

        int iy = (int)(gy > 0.0f ? gy : gy - 0.9999998807907104f);
        long col_off;
        long next_col_off;
        if (iy < 0)
        {
            col_off = 0;
            next_col_off = 0x10;
        }
        else
        {
            if (iy >= m_dim_y)
                iy = m_dim_y - 1;
            col_off = (long)iy * 0x10;
            next_col_off = col_off + 0x10;
        }

        float fx = fmodf(gx, 1.0f);
        float fy = fmodf(gy, 1.0f);

        char *base = (char *)m_data;
        char *row = *(char **)(base + row_off);
        char *next_row = *(char **)(base + next_row_off);
        cell *c = (cell *)(row + col_off);
        float h00 = c->height;
        float h01 = *(float *)(row + next_col_off);
        float h10 = *(float *)(next_row + col_off);
        float h11 = *(float *)(next_row + next_col_off);

        info = c->field_8;

        if (c->flags & 2)
        {
            if (fx > fy)
            {
                height = h10 + (1.0f - fx) * (h00 - h10) + fy * (h11 - h10);
                return;
            }
            height = h01 + fx * (h11 - h01) + (1.0f - fy) * (h00 - h01);
        }
        else
        {
            if (1.0f - fx > fy)
            {
                height = h00 + fx * (h10 - h00) + fy * (h01 - h00);
                return;
            }
            height = h11 + (1.0f - fx) * (h01 - h11) + (1.0f - fy) * (h10 - h11);
        }

        if (c->flags & 1)
            info = c->field_c;
    }

    char *m_data; // 0x00
    char pad_08[0x10];
    int m_dim_x;       // 0x18
    int m_dim_y;       // 0x1c
    float m_cell_size; // 0x20
};

#endif
