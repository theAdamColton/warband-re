// rglTerrain_map: height-field lookup for the terrain grid.
#ifndef WBRE_RGL_TERRAIN_MAP_H
#define WBRE_RGL_TERRAIN_MAP_H

#include <cmath>
#include <math.h>

#include "rgl_vec.h"

#include "../../include/rgl_math.h"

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

    // WBRE_EQUIV _ZNK14rglTerrain_map13get_height_atE7rglVec2RfRi: identical lazy height-field loads and interpolation; GCC 5.4 keeps indices in different registers, uses cmov for the row/column clamps, and orders the triangle branches differently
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

        info = c->field_8;
        int flags = c->flags;

        if (flags & 2)
        {
            if (fx > fy)
            {
                float h00 = c->height;
                float h10 = *(float *)(next_row + col_off);
                float h11 = *(float *)(next_row + next_col_off);
                height = h10 + (1.0f - fx) * (h00 - h10) + fy * (h11 - h10);
                return;
            }
            float h01 = *(float *)(row + next_col_off);
            float h11 = *(float *)(next_row + next_col_off);
            float h00 = c->height;
            height = h01 + fx * (h11 - h01) + (1.0f - fy) * (h00 - h01);
        }
        else
        {
            if (1.0f - fx > fy)
            {
                float h00 = c->height;
                float h10 = *(float *)(next_row + col_off);
                float h01 = *(float *)(row + next_col_off);
                height = h00 + fx * (h10 - h00) + fy * (h01 - h00);
                return;
            }
            float h01 = *(float *)(row + next_col_off);
            float h11 = *(float *)(next_row + next_col_off);
            float h10 = *(float *)(next_row + col_off);
            height = h11 + (1.0f - fx) * (h01 - h11) + (1.0f - fy) * (h10 - h11);
        }

        if (flags & 1)
            info = c->field_c;
    }

    // WBRE_WIP _ZN14rglTerrain_map25check_point_can_see_pointERK7rglVec3S2_: fails gate --seed 0xce3d66aa1d045191 (run #8): return (i32) differs: target=0x0 vs ours=0x1; was EQUIV: same segment clipping, normalized-direction DDA, per-cell height interpolation and early-out; only register allocation, spill ordering and branch layout differ (2199 vs 2212 bytes)
    bool check_point_can_see_point(const rglVec3 &from, const rglVec3 &to)
    {
        float dy = to.y - from.y;
        float dx = to.x - from.x;
        float dz = to.z - from.z;
        float max_x = (float)m_dim_x * m_cell_size + m_min_x;
        float max_y = m_cell_size * (float)m_dim_y + m_min_y;
        float dist = sqrtf(dx * dx + dy * dy + dz * dz);

        float start = 0.0f;
        float end = dist;
        float ux;
        float uy;
        float uz;

        if (dist > 1.0e-10f)
        {
            float inv = 1.0f / dist;
            ux = dx * inv;
            uy = dy * inv;
            uz = dz * inv;

            float px = ux * 0.0f + from.x;
            if (!(m_min_x > px))
            {
                if (max_x < px && ux < 0.0f)
                {
                    start = (max_x - px) / ux + 0.0f;
                    px = start * uy;
                }
                else
                {
                    start = 0.0f;
                    px = uy * 0.0f;
                }
            }
            else
            {
                if (!(ux > 0.0f))
                {
                    start = 0.0f;
                    px = uy * 0.0f;
                }
                else
                {
                    start = (m_min_x - px) / ux + 0.0f;
                    px = start * uy;
                }
            }

            float py = px + from.y;
            if (!(m_min_y > py))
            {
                if (max_y < py && uy < 0.0f)
                    start += (max_y - py) / uy;
            }
            else if (uy > 0.0f)
            {
                start += (m_min_y - py) / uy;
            }
        }
        else
        {
            ux = 0.0f;
            uy = 1.0f;
            uz = 0.0f;
            start = 0.0f;

            float py = from.y;
            if (!(m_min_y > py))
            {
                if (max_y < py && uy < 0.0f)
                    start += (max_y - py) / uy;
            }
            else
            {
                start += (m_min_y - py) / uy;
            }
        }

        float px_end = ux * end + from.x;
        if (!(m_min_x > px_end))
        {
            if (max_x < px_end && 0.0f < ux)
                end = (max_x - px_end) / ux + end;
        }
        else if (ux < 0.0f)
        {
            end = (m_min_x - px_end) / ux + end;
        }

        float py_end = uy * end + from.y;
        if (!(m_min_y > py_end))
        {
            if (max_y < py_end && 0.0f < uy)
                end += (max_y - py_end) / uy;
        }
        else if (uy < 0.0f)
        {
            end += (m_min_y - py_end) / uy;
        }

        if (!(start >= end))
        {
            float p0_x = ux * start + from.x;
            float p0_y = uy * start + from.y;
            float p0_z = uz * start + from.z;
            float p1_x = from.x + ux * end;
            float p1_y = from.y + uy * end;
            float p1_z = from.z + uz * end;
            float sx = p1_x - p0_x;
            float sy = p1_y - p0_y;
            float seg_len_limit = sqrtf(sx * sx + sy * sy);

            if (!(seg_len_limit > 1.0e10f))
            {
                float seg_len = sqrtf(sx * sx + sy * sy);
                float dir_x;
                float dir_y;
                if (!(seg_len > 0.0f))
                {
                    dir_x = 0.0f;
                    dir_y = 1.0f;
                }
                else
                {
                    dir_x = sx / seg_len;
                    dir_y = sy / seg_len;
                }

                int cell_index[2];
                int step[2];
                float cell_step[2];
                float next_dist[2];
                float dir[2] = {dir_x, dir_y};
                float p0[2] = {p0_x, p0_y};

                for (int i = 0; i < 2; i++)
                {
                    float origin = (i == 0) ? m_min_x : m_min_y;
                    step[i] = dir[i] > 0.0f ? 1 : -1;
                    cell_step[i] = fabsf(m_cell_size / dir[i]);
                    cell_index[i] = (int)floorf((p0[i] - origin) / m_cell_size);
                    float frac = fmodf(p0[i] - origin, m_cell_size);
                    if (dir[i] == 0.0f)
                        next_dist[i] = 1.0e10f;
                    else if (step[i] < 1)
                        next_dist[i] = fabsf(frac / dir[i]);
                    else
                        next_dist[i] = fabsf((m_cell_size - frac) / dir[i]);
                }

                float traveled = 0.0f;
                for (;;)
                {
                    if (!(seg_len > next_dist[0] + traveled))
                    {
                        if (!(seg_len > next_dist[1] + traveled))
                            return true;
                    }

                    bool axis = !(next_dist[1] > next_dist[0]);
                    int other = !axis;
                    float selected = next_dist[axis];
                    traveled += selected;
                    float diff = next_dist[other] - selected;
                    next_dist[other] = diff;

                    if (cell_index[0] < 0 || cell_index[0] >= m_dim_x || cell_index[1] < 0 ||
                        cell_index[1] >= m_dim_y)
                    {
                        next_dist[axis] = cell_step[axis];
                        cell_index[axis] += step[axis];
                        continue;
                    }

                    int cur_x = cell_index[0];
                    int cur_y = cell_index[1];
                    if (step[axis] == 1)
                    {
                        if (axis)
                            cur_y++;
                        else
                            cur_x++;
                    }
                    int next_x = cur_x;
                    int next_y = cur_y;
                    if (other)
                        next_y++;
                    else
                        next_x++;

                    float frac = fabsf(diff * dir[other] / m_cell_size);
                    if (step[other] == 1)
                        frac = 1.0f - frac;

                    cell_index[axis] += step[axis];

                    float h_cur = *(float *)(*(char **)(m_data + cur_x * 8) + cur_y * 0x10);
                    float h_next = *(float *)(*(char **)(m_data + next_x * 8) + next_y * 0x10);
                    float ray_z = ((p1_z - p0_z) * (traveled / seg_len)) + p0_z;
                    if (frac * h_next + (1.0f - frac) * h_cur > ray_z)
                        return false;

                    next_dist[axis] = cell_step[axis];
                }
            }
        }

        return true;
    }

    char *m_data;  // 0x00
    float m_min_x; // 0x08
    float m_min_y; // 0x0c
    char pad_10[8];
    int m_dim_x;       // 0x18
    int m_dim_y;       // 0x1c
    float m_cell_size; // 0x20
};

#endif
