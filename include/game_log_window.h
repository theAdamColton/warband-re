// Game_log_window: the in-game log window. Inherits from Game_window
// (polymorphic base); methods below hide (not override) the base virtuals.

#ifndef WBRE_GAME_LOG_WINDOW_H
#define WBRE_GAME_LOG_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

class Game_log_window : public Game_window
{
  public:
    ~Game_log_window() {}

    bool full_screen()
    {
        return true;
    }

    void deactivate()
    {
        rgl_window_manager.clear_all();
    }

    void activate()
    {
        create_window(m_8 != 0);
    }

  private:
    void create_window(bool show);
};

#endif
