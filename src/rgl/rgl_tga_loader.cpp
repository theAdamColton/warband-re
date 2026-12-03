// Reconstructed rglTGA_loader methods.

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

void rglTGA_loader::BGRtoRGB()
{
    unsigned char *p = data;
    int total = (int)width * (int)height;
    int stride = bpp / 8;
    for (int i = 0; i != total; i++)
    {
        unsigned char tmp = p[0];
        p[0] = p[2];
        p[2] = tmp;
        p += stride;
    }
}
