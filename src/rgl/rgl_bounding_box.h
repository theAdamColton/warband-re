// rglBounding_box: an axis-aligned box with a centre and enclosing radius.
#ifndef WBRE_RGL_BOUNDING_BOX_H
#define WBRE_RGL_BOUNDING_BOX_H

#include "../../include/rgl_skeleton_frames.h"

struct rglBounding_box
{
    rglVec3 min;    // 0x00
    rglVec3 max;    // 0x10
    rglVec3 center; // 0x20
    float radius;   // 0x30

    // Expands this box to contain the given box after it is transformed by
    // frame. Does nothing for an empty box.
    void relax_with_transformed_bounding_box(const rglBounding_box &box, const rglMatrix_frame &frame)
    {
        if (box.min.x > box.max.x)
            return;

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

        for (int i = 0; i < 8; ++i)
        {
            rglVec3 p = frame.transform_to_parent(corner[i]);

            if (p.x < min.x)
                min.x = p.x;
            if (p.y < min.y)
                min.y = p.y;
            if (p.z < min.z)
                min.z = p.z;
            if (p.x > max.x)
                max.x = p.x;
            if (p.y > max.y)
                max.y = p.y;
            if (p.z > max.z)
                max.z = p.z;
        }
    }
};

#endif
