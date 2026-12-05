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

unsigned int d3d_blend_op_to_gl_blend_op(_D3DBLENDOP op)
{
    switch (op.value)
    {
    case 2:
        return 0x800A;
    case 3:
        return 0x800B;
    case 4:
        return 0x8007;
    case 5:
        return 0x8008;
    default:
        return 0x8006;
    }
}

unsigned int d3d_comp_func_to_gl_comp_func(_D3DCMPFUNC func)
{
    switch (func.value)
    {
    case 1:
        return 0x200;
    case 2:
        return 0x201;
    case 3:
        return 0x202;
    case 4:
        return 0x203;
    case 5:
        return 0x204;
    case 6:
        return 0x205;
    case 7:
        return 0x206;
    case 8:
        return 0x207;
    default:
        return 0x203;
    }
}

unsigned int d3d_texture_address_mode_to_gl_texture_address_mode(_D3DTEXTUREADDRESS mode)
{
    switch (mode.value)
    {
    case 2:
        return 0x8370;
    case 3:
        return 0x812F;
    case 4:
        return 0x812D;
    default:
        return 0x2901;
    }
}
