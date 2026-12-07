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
    ~Load_save_window()
    {
        ((rglString *)(m_payload + 0xbc8))->~rglString();
        char *start = m_payload;
        char *p = m_payload + 0xb40;
        while (start != p)
        {
            p -= 0x140;
            ((rglString *)(p + 0x98))->~rglString();
            ((rglString *)p)->~rglString();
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
    char m_payload[0xc60]; // 0x150: 9 x 0x140 entries, trailing rglString at 0xbc8
};

#endif