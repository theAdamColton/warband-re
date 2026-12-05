// Reconstructed Map_window: a game window that occupies the full screen.
// Inherits from Game_window (vtable + int members + two rglStrings, 0x150
// bytes); adds an rglString at 0x1d8, an rglString at 0x270, an int at 0x308,
// and load_state fields at 0x43c+.

#ifndef WBRE_MAP_WINDOW_H
#define WBRE_MAP_WINDOW_H

#include "game_window.h"
#include "rgl_math.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_io.h"
#include "../src/rgl/rgl_renderer.h"

class Map_window : public Game_window
{
  public:
    virtual ~Map_window() {}
    virtual bool full_screen()
    {
        return true;
    }
    // WBRE_EQUIV _ZN10Map_window13mouse_visibleEv: same tests; GCC inverts the
    // m_4ea1 branch and keeps the float compare cold, giving 56 vs 67 bytes
    virtual bool mouse_visible()
    {
        if (!rgl_renderer.m_d6ac)
            return true;
        return rgl_window_manager.m_4ea0 && (rgl_window_manager.m_4ea1 || rgl_window_manager.m_feb8 <= 0.5f);
    }
    virtual void deactivate()
    {
        rgl_window_manager.clear_all();
        field_308 = -1;
        string_270 = "";
    }
    virtual void save_state(rglIO_Stream &stream) const
    {
        stream << vec_43c;
        stream << vec_44c;
        stream << f_45c;
        stream << f_460;
        stream << f_464;
    }
    virtual void load_state(rglIO_Stream &stream)
    {
        stream >> vec_43c;
        stream >> vec_44c;
        stream >> f_45c;
        stream >> f_460;
        stream >> f_464;
    }

  private:
    char pad_150[0x1d8 - 0x150]; // 0x150
    rglString string_1d8;        // 0x1d8
    rglString string_270;        // 0x270
    int field_308;               // 0x308
    char pad_30c[0x43c - 0x30c]; // 0x30c
    rglVec3 vec_43c;             // 0x43c
    rglVec3 vec_44c;             // 0x44c
    float f_45c;                 // 0x45c
    float f_460;                 // 0x460
    float f_464;                 // 0x464
};

#endif
