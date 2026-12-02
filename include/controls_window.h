#ifndef WBRE_CONTROLS_WINDOW_H
#define WBRE_CONTROLS_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

class Controls_window : public Game_window
{
  public:
    virtual ~Controls_window() {}

    bool full_screen()
    {
        return true;
    }

    void deactivate()
    {
        m_659 = true;
        rgl_window_manager.clear_all();
    }

  private:
    char pad_150[0x509]; // 0x150
    bool m_659;          // 0x659
};

#endif
