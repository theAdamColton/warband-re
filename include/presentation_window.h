// Reconstructed Presentation_window: a full-screen game window that clears
// all windows on deactivate.

#ifndef WBRE_PRESENTATION_WINDOW_H
#define WBRE_PRESENTATION_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

extern void *cur_presentation_container;

class Presentation_window : public Game_window
{
  public:
    ~Presentation_window()
    {
        void *old = presentation;
        cur_presentation_container = 0;
        presentation_backup = old;
        if (old != 0)
            delete old;
    }
    bool full_screen()
    {
        return true;
    }

    void deactivate()
    {
        rgl_window_manager.clear_all();
    }

  private:
    char pad_150[8];           // 0x150
    void *presentation;        // 0x158
    void *presentation_backup; // 0x160
};

#endif
