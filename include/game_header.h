// Game_header: game metadata loaded from stream.

#ifndef WBRE_GAME_HEADER_H
#define WBRE_GAME_HEADER_H

#include "../src/rgl/rgl_io.h"
#include "../src/rgl/rgl_string.h"

class Game_header
{
  public:
    Game_header() {}

    bool load(rglIO_Stream &stream)
    {
        stream >> m_13c;
        stream >> m_138;
        m_140 = 0;
        stream >> m_140;
        stream >> m_0;
        stream >> m_98 >> m_130;
        stream >> m_134;
        return true;
    }

    rglString m_0;  // 0x000
    rglString m_98; // 0x098
    int m_130;      // 0x130
    float m_134;    // 0x134
    int m_138;      // 0x138
    int m_13c;      // 0x13c
    int m_140;      // 0x140
};

#endif
