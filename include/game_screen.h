// Reconstructed Game_screen: holds a deque of ints (offset 0x100) whose
// destruction is the whole body of the destructor.

#ifndef WBRE_GAME_SCREEN_H
#define WBRE_GAME_SCREEN_H

#include <deque>

#include "game_window.h"
#include "rgl_window_manager.h"

extern void *cur_presentation_container;

class Game_screen
{
  public:
    ~Game_screen() {}

    void set_active_window(int window_id);
    void push_active_window(int window_id);
    void pop_active_window();

    std::deque<int> &active_windows()
    {
        return m_100;
    }
    Game_window *window(int window_id)
    {
        return m_windows[window_id];
    }

  public:
    Game_window *m_windows[0x100 / sizeof(Game_window *)];
    std::deque<int> m_100;

  private:
};

extern Game_screen game_screen;

#endif
