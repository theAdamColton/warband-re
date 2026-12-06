// Mission template table (the module's mission_templates array): the trigger
// records and the template entries the script interpreter and mission start
// read.

#ifndef WBRE_MISSION_TEMPLATE_H
#define WBRE_MISSION_TEMPLATE_H

#include "script.h"

// Mission template trigger; 0x190 bytes. status: 0 armed, 1 waiting for
// its delay, 2 waiting to re-arm.
struct Mission_trigger
{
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

// Mission template table entry; 0x208 bytes.
struct Mission_template
{
    ~Mission_template()
    {
        if (entries)
            delete[] entries;
        delete[] triggers;
    }

    rglString name;      // 0x000
    rglString field_98;  // 0x098
    unsigned int flags;  // 0x130 bit 1: agents may cheer
    rglString field_138; // 0x138
    char *entries;       // 0x1d0 Mission_entry array (tick_entries)
    int num_entries;     // 0x1d8 count of Mission_entry elements
    char pad_1dc[0x1f0 - 0x1dc];
    int num_triggers;          // 0x1f0
    Mission_trigger *triggers; // 0x1f8
    char pad_200[0x208 - 0x200];
};

extern Mission_template *mission_templates;

#endif