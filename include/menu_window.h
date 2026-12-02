// Menu_window: the main menu window. Inherits Game_window; adds a
// window pointer at 0x150 (the rglWindow created in activate) and an
// additional virtual setup_menu().

#ifndef WBRE_MENU_WINDOW_H
#define WBRE_MENU_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

extern void *cur_presentation_container;

class Menu_window : public Game_window
{
  public:
    ~Menu_window()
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
        m_150 = nullptr;
    }

    void reset() {}

    bool full_screen()
    {
        return true;
    }

    virtual void setup_menu();

  private:
    void *m_150;               // 0x150
    void *presentation;        // 0x158
    void *presentation_backup; // 0x160
};

#endif
