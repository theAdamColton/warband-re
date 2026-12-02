// Game_header: two rglString members (name + description?).

#ifndef WBRE_GAME_HEADER_H
#define WBRE_GAME_HEADER_H

#include "../src/rgl/rgl_string.h"

class Game_header
{
  public:
    Game_header() {}

    rglString m_0;  // 0x00
    rglString m_98; // 0x98
};

#endif
