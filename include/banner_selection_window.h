// Banner_selection_window: the banner selection dialog. Inherits Game_window.

#ifndef WBRE_BANNER_SELECTION_WINDOW_H
#define WBRE_BANNER_SELECTION_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

class Banner_selection_window : public Game_window
{
  public:
    void deactivate()
    {
        rgl_window_manager.clear_all();
    }

    void activate()
    {
        create_window();
    }

    bool full_screen()
    {
        return true;
    }

  private:
    void create_window();
};

#endif
