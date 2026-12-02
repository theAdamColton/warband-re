// Reconstructed rglTGA_loader methods. ReadHeader/LoadTgaPalette/BGRtoRGB are
// declared-only (not yet byte-matched; see /tmp/wbre_majordomo/rgl_graphics_remaining.txt).

#include <cstring>

#include "rgl_tga_loader.h"

rglTGA_loader::rglTGA_loader()
{
    header = NULL;
    palette = NULL;
    data = NULL;
    image_type = 0;
    bpp = 0;
    height = 0;
    width = 0;
    size = 0;
}

rglTGA_loader::~rglTGA_loader()
{
    if (data != NULL)
    {
        delete[] data;
        data = NULL;
    }
    if (palette != NULL)
    {
        delete[] palette;
        palette = NULL;
    }
    if (header != NULL)
        delete[] header;
}

// FlipImg is declared-only (register allocation mismatch in prologue).
// ReadHeader, LoadTgaPalette are declared-only (not yet
// byte-matched; see /tmp/wbre_majordomo/rgl_graphics_remaining.txt).

int rglTGA_loader::LoadRawData()
{
    if (data != NULL)
        delete[] data;
    data = new unsigned char[size];
    const unsigned char *p = header;
    short offset = *p + 0x12;
    if (p[1] == 1)
        offset = *p + 0x312;
    memcpy(data, p + offset, (size_t)size);
    return 1;
}
