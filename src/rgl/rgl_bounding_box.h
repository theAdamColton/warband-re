// rglBounding_box: an axis-aligned box with a centre and enclosing radius.
#ifndef WBRE_RGL_BOUNDING_BOX_H
#define WBRE_RGL_BOUNDING_BOX_H

#include "../../include/rgl_math.h"

struct rglBounding_box
{
    rglVec3 min;    // 0x00
    rglVec3 max;    // 0x10
    rglVec3 center; // 0x20
    float radius;   // 0x30

    // Expands this box to contain the given box after it is transformed by
    // frame. Does nothing for an empty box.
    void relax_with_transformed_bounding_box(const rglBounding_box &box, const rglMatrix_frame &frame);
};

#endif
