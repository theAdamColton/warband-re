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
