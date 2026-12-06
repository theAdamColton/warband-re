#ifndef WBRE_LOAD_SAVE_WINDOW_H
#define WBRE_LOAD_SAVE_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_string.h"

// Load_save_window owns a block of 0x140-byte entries at 0x150 (each holding a
// name rglString at +0x00 and a second rglString at +0x98) plus one more
// rglString at 0xd18.  The block is kept as raw storage so the destructor's
// explicit release loop is the only thing that runs.
class Load_save_window : public Game_window
{
  public:
    // WBRE_EQUIV _ZN16Load_save_windowD2Ev: identical release order and offsets (rglString at
    // 0xd18, then 9 x 0x140 entries back to 0x150, then the Game_window base); only the loop-entry
    // guard's cmp operand order differs (1 byte at +0x2c), the loop-back compare matches.
    // WBRE_EQUIV _ZN16Load_save_windowD1Ev: same body as D2 (alias), same 1-byte cmp order diff.
    // WBRE_EQUIV _ZN16Load_save_windowD0Ev: D2 body plus operator delete, same cmp order diff.
    ~Load_save_window()
    {
        ((rglString *)(m_payload + 0xbc8))->~rglString();
        char *p = m_payload + 0xb40;
        char *end = m_payload;
        do
        {
            p -= 0x140;
            ((rglString *)(p + 0x98))->~rglString();
            ((rglString *)p)->~rglString();
        } while (end != p);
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
    char m_payload[0xc60]; // 0x150: 9 x 0x140 entries, trailing rglString at 0xbc8
};

#endif