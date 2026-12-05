// Module_ini_options: a single rglString member whose destructor is the
// entire class teardown.

#ifndef WBRE_MODULE_INI_OPTIONS_H
#define WBRE_MODULE_INI_OPTIONS_H

#include "../src/rgl/rgl_string.h"

class Module_ini_options
{
  public:
    ~Module_ini_options() {}

    void reset_to_default();

    rglString m_0;
    int m_98;                    // 0x98 set once compatible module resources loaded
    char pad_9c[0x124 - 0x9c];   // 0x9c
    int m_124;                   // 0x124 number of entries in the ini file
    char pad_128[0x1b8 - 0x128]; // 0x128
    int m_1b8;                   // 0x1b8 enables multiplayer sound events
    char pad_1bc[0x1d8 - 0x1bc]; // 0x1bc
    int m_at_0x1d8;              // 0x1d8
    char pad_1dc[0x24c - 0x1dc]; // 0x1dc
    int m_24c;                   // 0x24c
    int m_250;                   // 0x250
    char pad_254[0x268 - 0x254]; // 0x254
    int m_268;                   // 0x268 attribute divisor for learning skills
};

#endif
