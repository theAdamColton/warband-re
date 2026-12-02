// Free functions: D3D-to-GL enum conversion tables.

#include "../rgl/rgl_gl_common.h"

unsigned int d3d_blend_to_gl_blend(_D3DBLEND blend)
{
    static const int table[] = {0, 1, 768, 769, 770, 771, 772, 773};
    unsigned i = (unsigned)blend.value - 1;
    if (i > 14)
        return 1;
    return table[i];
}

unsigned int d3d_texture_address_mode_to_gl_texture_address_mode(_D3DTEXTUREADDRESS);
