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

unsigned int CD3DFont::DrawText(float &x, float y, unsigned int color, rglString text, unsigned int)
{
    if (_count >= 0x1000)
        return 0;
    _entries[_count]._text = text;
    // _x/_y are at entry+0x98/0x9c; the original pairs them through a +0x88 base.
    float *pos = (float *)((char *)_entries + _count * sizeof(Entry) + 0x88);
    pos[4] = x;
    pos[5] = y;
    _entries[_count]._color = color;
    _count++;
    return 0;
}
