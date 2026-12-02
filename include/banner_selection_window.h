// Banner_selection_window: the banner selection dialog. Inherits Game_window.

#ifndef WBRE_BANNER_SELECTION_WINDOW_H
#define WBRE_BANNER_SELECTION_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

extern void *cur_presentation_container;

class Banner_selection_window : public Game_window
{
  public:
    ~Banner_selection_window()
    {
        void *old = presentation;
        cur_presentation_container = 0;
        presentation_backup = old;
        if (old != 0)
            delete old;
    }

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

    char pad_150[0x158 - 0x150]; // 0x150
    void *presentation;          // 0x158
    void *presentation_backup;   // 0x160
};

#endif
