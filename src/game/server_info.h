// Server_info: network server info record with 5 rglString fields and
// scalar/pointer data. Non-polymorphic; D1==D2.

#ifndef WBRE_SERVER_INFO_H
#define WBRE_SERVER_INFO_H

#include <vector>

#include "../rgl/rgl_string.h"

struct Server_info
{
    inline Server_info()
    {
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

    ~Server_info() {}

    // WBRE_EQUIV _ZN11Server_infoC2ERKS_: same as the C1 alias above
    // WBRE_EQUIV _ZN11Server_infoC1ERKS_: identical statements (same member order, same vector copy); GCC 5.4 schedules the vector end-of-storage store and the trailing f_340/f_344 copies differently
    Server_info(const Server_info &other)
        : str0(other.str0), f_98(other.f_98), f_9c(other.f_9c), f_a0(other.f_a0), f_a4(other.f_a4),
          f_a8(other.f_a8), str1(other.str1), str2(other.str2), str3(other.str3), str4(other.str4),
          f_310(other.f_310), f_314(other.f_314), f_318(other.f_318), f_31c(other.f_31c), f_320(other.f_320),
          f_324(other.f_324), vec(other.vec), f_340(other.f_340), f_344(other.f_344)
    {
    }

    rglString str0;       // 0x00
    int f_98;             // 0x98
    int f_9c;             // 0x9c
    int f_a0;             // 0xa0
    int f_a4;             // 0xa4
    long long f_a8;       // 0xa8
    rglString str1;       // 0xb0
    rglString str2;       // 0x148
    rglString str3;       // 0x1e0
    rglString str4;       // 0x278
    int f_310;            // 0x310
    int f_314;            // 0x314
    int f_318;            // 0x318
    int f_31c;            // 0x31c
    int f_320;            // 0x320
    int f_324;            // 0x324
    std::vector<int> vec; // 0x328 int array
    int f_340;            // 0x340
    int f_344;            // 0x344
};

#endif
