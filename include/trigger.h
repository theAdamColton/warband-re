// Trigger: a mission trigger (a condition block and a consequence block plus
// the timings that decide when they run). Used by the trigger lists.

#ifndef WBRE_TRIGGER_H
#define WBRE_TRIGGER_H

#include <cmath>
#include <cstdio>

#include "../src/rgl/rgl_io.h"
#include "../src/rgl/rgl_timer.h"
#include "script.h"

// Trigger; 0x190 bytes. status: 0 armed, 1 waiting for its delay, 2 waiting
// to re-arm.
struct Trigger
{
    Trigger()
    {
        check_timer_type = 0;
        delay_timer_type = 0;
        rearm_timer_type = 0;
        check_msec = rgl_cur_msec[0];
        delay_msec = check_msec;
        rearm_msec = check_msec;
        status = 0;
    }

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

    // WBRE_EQUIV _ZN7Trigger4tickEi: same CFG, but GCC 5.4 hoists &conditions
    // into r12 and lays blocks out differently (numeric path first, tail-call
    // epilogue split); only register allocation/scheduling differ.
    void tick(int param)
    {
        // Event triggers (check_interval <= -0.1) re-check their delay right
        // after their conditions matched, hence the goto. A failed conditions.run
        // only re-dispatches into the status==1 delay check (the binary jumps
        // straight past the status 2/0 arms of the dispatch), hence the two
        // `if (status == 1) goto delay` tails.
        if (status == 2)
        {
            float elapsed = (float)(long)(rgl_cur_msec[rearm_timer_type] - rearm_msec) / 100000.0f;
            if (elapsed >= rearm_interval)
            {
                status = 0;
                check_msec = rgl_cur_msec[check_timer_type];
            }
            else
            {
                return;
            }
        }
        else if (status == 0)
        {
        }
        else if (status == 1)
        {
        delay:
            float elapsed = (float)(long)(rgl_cur_msec[delay_timer_type] - delay_msec) / 100000.0f;
            if (elapsed >= delay)
            {
                status = 2;
                rearm_msec = rgl_cur_msec[rearm_timer_type];
                consequences.run(param);
            }
            return;
        }
        else
        {
            return;
        }
        if (check_interval <= -0.1f)
        {
            float floored = floorf(check_interval);
            int rounded = (int)floored;
            if (!(check_interval - floored <= 0.5f))
                ++rounded;
            if (param != rounded)
                return;
            if (conditions.run(param))
            {
                status = 2;
                rearm_msec = rgl_cur_msec[rearm_timer_type];
                consequences.run(param);
                return;
            }
            if (status == 1)
                goto delay;
            return;
        }
        if (param < 0)
            return;
        float elapsed = (float)(long)(rgl_cur_msec[check_timer_type] - check_msec) / 100000.0f;
        if (check_interval > elapsed)
            return;
        check_msec = rgl_cur_msec[check_timer_type];
        if (conditions.run(param))
        {
            status = 1;
            delay_msec = rgl_cur_msec[delay_timer_type];
            goto delay;
        }
        if (status == 1)
            goto delay;
        return;
    }

    float check_interval;         // 0x000 negative: an event trigger id
    float delay;                  // 0x004 seconds
    float rearm_interval;         // 0x008 seconds
    int status;                   // 0x00c
    Statement_block conditions;   // 0x010
    Statement_block consequences; // 0x0b8
    int check_timer_type;         // 0x160 rgl_cur_msec index
    long long check_msec;         // 0x168
    int delay_timer_type;         // 0x170 rgl_cur_msec index
    long long delay_msec;         // 0x178
    int rearm_timer_type;         // 0x180 rgl_cur_msec index
    long long rearm_msec;         // 0x188
};

#endif
