// Server_info: network server info record with 5 rglString fields and
// scalar/pointer data. Non-polymorphic; D1==D2.

#ifndef WBRE_SERVER_INFO_H
#define WBRE_SERVER_INFO_H

#include "../rgl/rgl_string.h"

struct Server_info
{
    inline Server_info()
    {
        f_328 = 0;
        f_330 = 0;
        f_338 = 0;
        f_98 = 0;
        f_9c = -1;
        f_a0 = -1;
        f_a8 = 0;
        f_a4 = -1;
        f_310 = 0;
        f_314 = 0;
        f_318 = 0;
        f_31c = 0;
        f_320 = 0;
        f_324 = 0;
        f_340 = 0;
        f_344 = 0;
    }

    ~Server_info()
    {
        if (f_328)
            ::operator delete(f_328);
    }

    rglString str0; // 0x00
    int f_98;       // 0x98
    int f_9c;       // 0x9c
    int f_a0;       // 0xa0
    int f_a4;       // 0xa4
    long long f_a8; // 0xa8
    rglString str1; // 0xb0
    rglString str2; // 0x148
    rglString str3; // 0x1e0
    rglString str4; // 0x278
    int f_310;      // 0x310
    int f_314;      // 0x314
    int f_318;      // 0x318
    int f_31c;      // 0x31c
    int f_320;      // 0x320
    int f_324;      // 0x324
    void *f_328;    // 0x328
    void *f_330;    // 0x330
    void *f_338;    // 0x338
    int f_340;      // 0x340
    int f_344;      // 0x344
};

#endif
