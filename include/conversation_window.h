// Reconstructed Conversation_window: a game window with inline overrides
// for full_screen/deactivate.

#ifndef WBRE_CONVERSATION_WINDOW_H
#define WBRE_CONVERSATION_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

class Conversation_window : public Game_window
{
  public:
    ~Conversation_window() {}

    bool full_screen()
    {
        return true;
    }

    void deactivate()
    {
        rgl_window_manager.clear_all();
    }
};

#endif
