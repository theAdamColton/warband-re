// Trigger: a mission trigger (a condition block and a consequence block plus
// the timings that decide when they run). Used by the trigger lists.

#ifndef WBRE_TRIGGER_H
#define WBRE_TRIGGER_H

#include <cstdio>

#include "../src/rgl/rgl_io.h"
#include "script.h"

// Trigger; 0x190 bytes. status: 0 armed, 1 waiting for its delay, 2 waiting
// to re-arm.
struct Trigger
{
    void read(rglIO_Stream &stream, char const *name, int trigger_no)
    {
        stream >> check_interval;
        stream >> delay;
        stream >> rearm_interval;
        conditions.read(stream);
        consequences.read(stream);
        char buf[512];
        snprintf(buf, 512, "%s trigger no: %d conditions", name, trigger_no);
        conditions.name = rglString(buf);
        snprintf(buf, 512, "%s trigger no: %d consequences", name, trigger_no);
        consequences.name = rglString(buf);
    }

    float check_interval;         // 0x000 negative: an event trigger id
    float delay;                  // 0x004 seconds
    float rearm_interval;         // 0x008 seconds
    int status;                   // 0x00c
    Statement_block conditions;   // 0x010
    Statement_block consequences; // 0x0b8
    int check_timer_type;         // 0x160 rgl_cur_msec index
    unsigned long check_msec;     // 0x168
    int delay_timer_type;         // 0x170 rgl_cur_msec index
    unsigned long delay_msec;     // 0x178
    int rearm_timer_type;         // 0x180 rgl_cur_msec index
    unsigned long rearm_msec;     // 0x188
};

#endif
