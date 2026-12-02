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
