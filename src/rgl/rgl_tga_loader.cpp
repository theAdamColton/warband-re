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

// WBRE_EQUIV _ZN13rglTGA_loader14LoadTgaRLEDataEv: register allocation and instruction scheduling differ (pixel-size division, induction variable width); semantics identical
int rglTGA_loader::LoadTgaRLEData()
{
    const unsigned char *p = header;
    short offset = *p + 0x12;
    if (p[1] == 1)
        offset = *p + 0x312;
    p += offset;
    short pixelSize = bpp / 8;
    if (data != NULL)
        delete[] data;
    data = new unsigned char[size];
    unsigned int pos = 0;
    while (pos < size)
    {
        unsigned char pkt = *p;
        if (pkt & 0x80)
        {
            p++;
            int count = (pkt & 0x7f) + 1;
            for (int i = 0; i < count; i++)
                memcpy(data + pos + i * pixelSize, p, pixelSize);
            p += pixelSize;
            pos += count * pixelSize;
        }
        else
        {
            p++;
            int count = pkt + 1;
            for (int i = 0; i < count; i++)
                memcpy(data + pos + i * pixelSize, p + i * pixelSize, pixelSize);
            p += count * pixelSize;
            pos += count * pixelSize;
        }
    }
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
