// CD3DFont: D3D text rendering wrapper.
#include "../../include/d3d_font.h"

void CD3DFont::BeginRendering(bool const &)
{
    _count = 0;
}

void CD3DFont::EndRendering() {}

bool CD3DFont::RestoreDeviceObjects()
{
    return false;
}

// WBRE_EQUIV _ZN8CD3DFont8DrawTextERffj9rglStringj: GCC 5.4 codegen differs in effective-address computation (target uses separate shl+lea with 8-bit displacements; ours combines shift into lea with 32-bit displacements)
unsigned int CD3DFont::DrawText(float &x, float y, unsigned int color, rglString text, unsigned int)
{
    if (_count >= 0x1000)
        return 0;
    _entries[_count]._text = text;
    _entries[_count]._x = x;
    _entries[_count]._y = y;
    _entries[_count]._color = color;
    _count++;
    return 0;
}
