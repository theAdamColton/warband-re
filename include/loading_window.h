#ifndef WBRE_LOADING_WINDOW_H
#define WBRE_LOADING_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

// WBRE_EQUIV _ZN14Loading_windowD1Ev: only register/scheduling differences (the original keeps
// &m_220 in rbp and lays the vptr store after the &m_2b8 lea; same member/base destruction order).
// WBRE_EQUIV _ZN14Loading_windowD2Ev: same as D1.
// WBRE_EQUIV _ZN14Loading_windowD0Ev: same destroy sequence as D1 followed by operator delete.
class Loading_window : public Game_window
{
  public:
    ~Loading_window() {}

    void deactivate()
    {
        rgl_window_manager.clear_all();
    }

    bool full_screen()
    {
        return true;
    }

  private:
    char pad_150[0x38]; // 0x150
    rglString m_188;    // 0x188
    rglString m_220;    // 0x220
    rglString m_2b8;    // 0x2b8
};

#endif
