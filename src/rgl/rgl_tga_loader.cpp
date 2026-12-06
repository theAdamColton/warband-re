// Reconstructed rglTGA_loader methods.

#include <cstring>
#include <fstream>
#include <ios>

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

// WBRE_EQUIV _ZN13rglTGA_loader10ReadHeaderEv: identical logic; GCC picks ja vs jg for the zero-extended byte compare, different load scheduling and a skipped redundant sign-extension in the size multiply
int rglTGA_loader::ReadHeader()
{
    const unsigned char *h = header;
    if (h == NULL)
        return 2;
    if (h[1] > 1)
        return 0x40;
    image_type = h[2];
    if ((char)image_type > 11)
        return 0x40;
    if (h[1] == 1)
    {
        if (*(const unsigned short *)(h + 3) != 0)
            return 0x40;
        if (*(const unsigned short *)(h + 5) != 0x100)
            return 0x40;
        if (h[7] != 0x18)
            return 0x40;
    }
    short w = (short)(*(const unsigned short *)(h + 0xc) - *(const unsigned short *)(h + 8));
    short ht = (short)(*(const unsigned short *)(h + 0xe) - *(const unsigned short *)(h + 0xa));
    width = w;
    height = ht;
    if (w <= 0 || ht <= 0)
        return 8;
    bpp = h[0x10];
    if (h[0x11] > 0x20)
        return 0x40;
    size = w * ht * (short)(bpp >> 3);
    return 1;
}

// WBRE_EQUIV _ZN13rglTGA_loader14LoadTgaPaletteEv: identical logic; the inlined memcpy length computation lands in different registers (lea+shr+zero-extend vs add+shr+mov)
int rglTGA_loader::LoadTgaPalette()
{
    if (palette != NULL)
    {
        delete[] palette;
        palette = NULL;
    }
    palette = new unsigned char[0x300];
    const unsigned char *p = header + header[0] + 0x12;
    memcpy(palette, p, 0x300);
    for (int i = 0; i < 0x300; i += 3)
    {
        unsigned char tmp = palette[i];
        palette[i] = palette[i + 2];
        palette[i + 2] = tmp;
    }
    return 1;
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

// WBRE_EQUIV _ZN13rglTGA_loader7FlipImgEv: identical row-swap logic; the target picks a cmov + 16-bit sar for the pixel-size rounding where we get a branch + 32-bit shr/cwtl (same low-16-bit result), and the swap loop's load/store order and register allocation differ
void rglTGA_loader::FlipImg()
{
    short pixel_size = (bpp >= 0 ? bpp : bpp + 7) >> 3;
    int line = width * pixel_size;
    unsigned char *p = data;
    unsigned char *q = data + (height - 1) * line;
    while (p < q)
    {
        if (line != 0)
        {
            unsigned char *end = p + line;
            unsigned char *r = q;
            do
            {
                unsigned char tmp = *r;
                *r = *p;
                *p = tmp;
                p++;
                r++;
            } while (p != end);
            q += line;
        }
        q -= 2 * line;
    }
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

// WBRE_EQUIV _ZN13rglTGA_loader14load_from_fileENSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEE: identical logic; GCC inlines BGRtoRGB with a different register split (total/stride in r8d/esi vs esi/edi) in the two image-type paths, costing 3 bytes
int rglTGA_loader::load_from_file(std::string file_name)
{
    std::ifstream file;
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
    file.open(file_name.c_str(), std::ios::in | std::ios::binary);
    if (!file)
        return 2;
    file.seekg(0, std::ios::end);
    unsigned int file_size = (unsigned int)file.tellg();
    file.seekg(0, std::ios::beg);
    if (header != NULL)
        delete[] header;
    header = new unsigned char[file_size];
    file.read((char *)header, file_size);
    file.close();

    int result = ReadHeader();
    if (result != 1)
        return result;

    switch (image_type)
    {
    case 1:
        if ((unsigned int)file_size < size + header[0] + 0x312)
            return 8;
        if (header[1] != 1)
            return 8;
        result = LoadRawData();
        if (result != 1)
            return result;
        result = LoadTgaPalette();
        if (result != 1)
            return result;
        break;
    case 2:
        if ((unsigned int)file_size < size + header[0] + 0x12)
            return 8;
        if (header[1] != 0)
            return 8;
        result = LoadRawData();
        if (result != 1)
            return result;
        BGRtoRGB();
        break;
    case 9:
        if (header[1] != 1)
            return 8;
        result = LoadTgaRLEData();
        if (result != 1)
            return result;
        result = LoadTgaPalette();
        if (result != 1)
            return result;
        break;
    case 10:
        if (header[1] != 0)
            return 8;
        result = LoadTgaRLEData();
        if (result != 1)
            return result;
        BGRtoRGB();
        break;
    default:
        return 0x40;
    }

    if (header[0x11] & 0x10)
        FlipImg();
    delete[] header;
    header = NULL;
    return 1;
}
