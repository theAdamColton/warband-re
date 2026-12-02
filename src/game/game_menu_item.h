// Game_menu_item: a menu item with rglString fields and two heap pointers.

#ifndef WBRE_GAME_MENU_ITEM_H
#define WBRE_GAME_MENU_ITEM_H

#include "../rgl/rgl_string.h"

class Game_menu_item
{
  public:
    inline ~Game_menu_item()
    {
        if (ptr_270_)
            operator delete[](ptr_270_);
        reinterpret_cast<rglString *>(reinterpret_cast<char *>(this) + 0x280)->~rglString();
        if (ptr_1c8_)
            operator delete[](ptr_1c8_);
        reinterpret_cast<rglString *>(reinterpret_cast<char *>(this) + 0x1d8)->~rglString();
        reinterpret_cast<rglString *>(reinterpret_cast<char *>(this) + 0x130)->~rglString();
        reinterpret_cast<rglString *>(reinterpret_cast<char *>(this) + 0x98)->~rglString();
        reinterpret_cast<rglString *>(reinterpret_cast<char *>(this))->~rglString();
    }

    char pad_0[0x1c8]; // 0x00
    void *ptr_1c8_;    // 0x1c8
    char pad_1d0[0x270 - 0x1d0];
    void *ptr_270_; // 0x270
    char pad_278[0x318 - 0x278];
};

#endif
