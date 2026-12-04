// Module_ini_options: a single rglString member whose destructor is the
// entire class teardown.

#ifndef WBRE_MODULE_INI_OPTIONS_H
#define WBRE_MODULE_INI_OPTIONS_H

#include "../src/rgl/rgl_string.h"

class Module_ini_options
{
  public:
    ~Module_ini_options() {}

    rglString m_0;
    char pad_98[0x1b8 - 0x98];   // 0x98
    int m_1b8;                   // 0x1b8 enables multiplayer sound events
    char pad_1bc[0x24c - 0x1bc]; // 0x1bc
    int m_24c;                   // 0x24c
    int m_250;                   // 0x250
};

#endif
