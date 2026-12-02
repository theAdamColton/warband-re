// rglTimer: a start time against one of the rgl_cur_msec clocks.

#ifndef WBRE_RGL_TIMER_H
#define WBRE_RGL_TIMER_H

extern unsigned long rgl_cur_msec[5]; // per timer type

struct rglTimer
{
    rglTimer()
    {
        type = 0;
        start_msec = rgl_cur_msec[0];
    }

    int type;
    unsigned long start_msec;
};

#endif
