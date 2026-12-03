// Game_menu: the main game menu with a title string and a heap-allocated
// array of Game_menu_item entries (count in the 8-byte allocation header).

#ifndef WBRE_GAME_MENU_H
#define WBRE_GAME_MENU_H

#include <cstddef>
#include <cstdint>
#include "../rgl/rgl_string.h"
#include "game_menu_item.h"

class Game_menu
{
  public:
    // WBRE_EQUIV _ZN9Game_menuD1Ev: register allocation differs (target uses r12 for this, ours rbp; 233 vs 236 bytes), identical destruction logic
    // WBRE_EQUIV _ZN9Game_menuD2Ev: same register allocation diff as D1
    inline ~Game_menu()
    {
        if (items)
        {
            int64_t count = *(int64_t *)((char *)items - 8);
            Game_menu_item *end = items + count;
            if (items != end)
            {
                do
                {
                    end--;
                    end->~Game_menu_item();
                } while (items != end);
            }
            operator delete[]((char *)items - 8);
        }
        if (ptr_1d0_)
            operator delete[](ptr_1d0_);
        reinterpret_cast<rglString *>(reinterpret_cast<char *>(this) + 0x1e0)->~rglString();
        reinterpret_cast<rglString *>(reinterpret_cast<char *>(this) + 0x138)->~rglString();
        reinterpret_cast<rglString *>(reinterpret_cast<char *>(this) + 0x98)->~rglString();
        reinterpret_cast<rglString *>(reinterpret_cast<char *>(this))->~rglString();
    }

    char pad_0[0x98]; // 0x00
    char pad_98[0x138 - 0x98];
    char pad_138[0x1d0 - 0x138];
    void *ptr_1d0_; // 0x1d0
    char pad_1d8[0x1e0 - 0x1d8];
    char pad_1e0[0x280 - 0x1e0];
    Game_menu_item *items; // 0x280
};

#endif
