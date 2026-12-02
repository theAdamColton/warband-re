#ifndef WBRE_D3D_FONT_H
#define WBRE_D3D_FONT_H

#include "../src/rgl/rgl_string.h"

class CD3DFont
{
    unsigned int _count; // 0x00

  public:
    struct Entry
    {
        rglString _text; // 0x00 (0x98 bytes)
        float _x;        // 0x98
        float _y;        // 0x9c
        unsigned int _color;
        char _pad[4]; // 0xa4, total 0xa8
    };

    Entry _entries[4096]; // 0x08

  public:
    void BeginRendering(bool const &b);
    void EndRendering();
    bool RestoreDeviceObjects();
    unsigned int DrawText(float &x, float y, unsigned int color, rglString text, unsigned int flags);
};

#endif
