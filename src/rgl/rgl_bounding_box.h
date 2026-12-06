// rglBounding_box: an axis-aligned box with a centre and enclosing radius.
#ifndef WBRE_RGL_BOUNDING_BOX_H
#define WBRE_RGL_BOUNDING_BOX_H

#include "../../include/rgl_math.h"

#include <cmath>

struct rglBounding_box
{
    rglVec3 min;    // 0x00
    rglVec3 max;    // 0x10
    rglVec3 center; // 0x20
    float radius;   // 0x30

    // Expands this box to contain the given box after it is transformed by
    // frame. Does nothing for an empty box.
    void relax_with_transformed_bounding_box(const rglBounding_box &box, const rglMatrix_frame &frame);

    // Recomputes the centre and enclosing radius from the min/max corners.
    // Does nothing for an empty box (max.x < min.x).
    // WBRE_EQUIV _ZN15rglBounding_box16recompute_radiusEv: identical centre/radius math and sqrtf NaN fallback; differs only in xmm register allocation (target keeps min.x/max.x in xmm3/xmm1, the 0.5-factor path in xmm0/xmm4 vs our xmm4/xmm6 swap)
    inline void recompute_radius()
    {
        if (max.x >= min.x)
        {
            float cx = (min.x + max.x) * 0.5f;
            float cy = (min.y + max.y) * 0.5f;
            float cz = (min.z + max.z) * 0.5f;
            float dx = max.x - cx;
            float dy = max.y - cy;
            float dz = max.z - cz;
            center.x = cx;
            center.y = cy;
            center.z = cz;
            float sum = dx * dx + dy * dy + dz * dz;
            radius = sqrtf(sum);
        }
    }
};

#endif
