// Reconstructed Game_screen: holds a deque of ints (offset 0x100) whose
// destruction is the whole body of the destructor.

#ifndef WBRE_GAME_SCREEN_H
#define WBRE_GAME_SCREEN_H

#include <deque>

#include "game_window.h"
#include "rgl_window_manager.h"

class Game_screen
{
  public:
    ~Game_screen() {}

    // WBRE_EQUIV _ZN11Game_screen18push_active_windowEi: gate's -fkeep-inline-functions
    // inlines _M_push_back_aux and GCC speculatively devirtualizes the empty
    // Game_window slots; the target calls both out of line.
    void push_active_window(int window_id)
    {
        rgl_window_manager.set_overlay_mesh(0, true);
        m_100.push_back(window_id);
        m_windows[window_id]->activate();
        rgl_window_manager.set_mouse_visible(m_windows[m_100.back()]->mouse_visible());
    }

    void set_active_window(int window_id);
    void pop_active_window();

  private:
    Game_window *m_windows[0x100 / sizeof(Game_window *)];
    std::deque<int> m_100;
};

extern Game_screen game_screen;

#endif
