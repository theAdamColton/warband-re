#ifndef WBRE_LOAD_SAVE_WINDOW_H
#define WBRE_LOAD_SAVE_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_string.h"

struct Load_save_window_entry
{
    rglString str_a; // 0x00
    rglString str_b; // 0x98
    char pad[0x10];  // 0x130
}; // 0x140

class Load_save_window : public Game_window
{
  public:
    // WBRE_WIP _ZN16Load_save_windowD1Ev: pointer loop codegen differs (201B vs 115B)
    // WBRE_WIP _ZN16Load_save_windowD0Ev: side-effect of D1
    // WBRE_WIP _ZN16Load_save_windowD2Ev: side-effect of D1
    ~Load_save_window()
    {
        string_d18.~rglString();
        Load_save_window_entry *p = entries + 9;
        Load_save_window_entry *end = entries;
        while (p != end)
        {
            p--;
            p->str_b.~rglString();
            p->str_a.~rglString();
        }
    }

    void deactivate()
    {
        rgl_window_manager.clear_all();
    }

    bool full_screen()
    {
        return true;
    }

  private:
    Load_save_window_entry entries[9]; // 0x150
    char pad_c90[0xd18 - 0xc90];       // 0xc90
    rglString string_d18;              // 0xd18
};

#endif
