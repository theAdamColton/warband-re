// Reconstructed Options_window: a game window that takes the full screen
// and sets a flag on deactivate before clearing all windows.

#ifndef WBRE_OPTIONS_WINDOW_H
#define WBRE_OPTIONS_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

class Options_window : public Game_window
{
  public:
    virtual ~Options_window() {}

    bool full_screen()
    {
        return true;
    }

    void deactivate()
    {
        m_298 = true;
        rgl_window_manager.clear_all();
    }

  private:
    char pad_150[0x298 - 0x150]; // 0x150
    bool m_298;                  // 0x298
};

#endif
