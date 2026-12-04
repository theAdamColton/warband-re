// Simple_trigger: a statement block with a leading float field, used by the
// script trigger system.

#ifndef WBRE_SIMPLE_TRIGGER_H
#define WBRE_SIMPLE_TRIGGER_H

#include <cstdio>

#include "../src/rgl/rgl_io.h"
#include "script.h"
#include "../src/rgl/rgl_timer.h"

class Simple_trigger
{
  public:
    void read(rglIO_Stream &stream, char const *name, int trigger_no)
    {
        stream >> interval;
        block.read(stream);
        char buf[512];
        snprintf(buf, 512, "%s trigger no: %d", name, trigger_no);
        block.name = rglString(buf);
    }

    float interval;        // 0x00
    Statement_block block; // 0x08
    rglTimer timer;        // 0xb0 the clock and the reading it was last ticked at
};

#endif
