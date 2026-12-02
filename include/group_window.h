#ifndef WBRE_GROUP_WINDOW_H
#define WBRE_GROUP_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

class Group_window : public Game_window
{
  public:
    bool full_screen()
    {
        return false;
    }

    void deactivate()
    {
        rgl_window_manager.m_4e99 = true;
    }
};

#endif
