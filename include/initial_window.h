#ifndef WBRE_INITIAL_WINDOW_H
#define WBRE_INITIAL_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

extern void *cur_presentation_container;

class Initial_window : public Game_window
{
  public:
    ~Initial_window()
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

    bool full_screen()
    {
        return true;
    }

  private:
    char pad_150[8];           // 0x150
    void *presentation;        // 0x158
    void *presentation_backup; // 0x160
};

#endif
