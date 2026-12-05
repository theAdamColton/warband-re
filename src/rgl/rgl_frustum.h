// rglFrustum: a set of clipping planes with a bounding-box enclosure test.
#ifndef WBRE_RGL_FRUSTUM_H
#define WBRE_RGL_FRUSTUM_H

#include "rgl_bounding_box.h"

#include <algorithm>

struct rglFrustum
{
    // A clipping plane: a point on the plane and its (outward) normal.
    struct plane
    {
        rglVec3 pos;    // 0x00
        rglVec3 normal; // 0x10
    };

    int num_planes;  // 0x00
    plane planes[8]; // 0x04

    // Returns true when the box (in frame's local space) is not completely
    // behind any of the frustum planes.
    // WBRE_EQUIV _ZN10rglFrustum21encloses_bounding_boxERK15rglBounding_boxRK15rglMatrix_frameRK7rglVec3: same plane/corner tests and calls; GCC rotates the plane loop with a normal-pointer induction variable and a precomputed end pointer instead of the target's plane-base pointer plus index, and schedules the max/corner loads differently (1053 vs 1055 bytes)
    bool encloses_bounding_box(const rglBounding_box &box, const rglMatrix_frame &frame,
                               const rglVec3 &view_pos)
    {
        rglVec3 center = frame.transform_to_parent(box.center);
        float radius = std::max(view_pos.x, 1.0f) * box.radius;
        if (num_planes <= 0)
            return true;

        int status[8];
        int all_front = 1;
        for (int i = 0; i < num_planes; ++i)
        {
            const plane &p = planes[i];
            float d = p.normal.x * (center.x - p.pos.x) + p.normal.y * (center.y - p.pos.y) +
                      p.normal.z * (center.z - p.pos.z);
            if (d < -radius)
                return false;
            if (radius > d)
            {
                status[i] = 1;
                all_front = 0;
            }
            else
            {
                status[i] = 0;
            }
        }
        if (all_front)
            return true;

        rglVec3 corner[8];
        corner[0].x = box.min.x;
        corner[0].y = box.min.y;
        corner[0].z = box.min.z;
        corner[1].x = box.max.x;
        corner[1].y = box.min.y;
        corner[1].z = box.min.z;
        corner[2].x = box.min.x;
        corner[2].y = box.max.y;
        corner[2].z = box.min.z;
        corner[3].x = box.max.x;
        corner[3].y = box.max.y;
        corner[3].z = box.min.z;
        corner[4].x = box.min.x;
        corner[4].y = box.min.y;
        corner[4].z = box.max.z;
        corner[5].x = box.max.x;
        corner[5].y = box.min.y;
        corner[5].z = box.max.z;
        corner[6].x = box.min.x;
        corner[6].y = box.max.y;
        corner[6].z = box.max.z;
        corner[7].x = box.max.x;
        corner[7].y = box.max.y;
        corner[7].z = box.max.z;

        rglMatrix_frame scaled = frame;
        scaled.rot_s.x /= view_pos.x;
        scaled.rot_s.y /= view_pos.x;
        scaled.rot_s.z /= view_pos.x;
        scaled.rot_f.x /= view_pos.y;
        scaled.rot_f.y /= view_pos.y;
        scaled.rot_f.z /= view_pos.y;
        scaled.rot_u.x /= view_pos.z;
        scaled.rot_u.y /= view_pos.z;
        scaled.rot_u.z /= view_pos.z;

        for (int i = 0; i < 8; ++i)
            corner[i] = scaled.transform_to_parent(corner[i]);

        for (int i = 0; i < num_planes; ++i)
        {
            if (!status[i])
                continue;
            const plane &p = planes[i];
            int j = 0;
            for (; j < 8; ++j)
            {
                float d = p.normal.x * (corner[j].x - p.pos.x) + p.normal.y * (corner[j].y - p.pos.y) +
                          p.normal.z * (corner[j].z - p.pos.z);
                if (d >= 0.0f)
                    break;
            }
            if (j == 8)
                return false;
        }
        return true;
    }
};

#endif
