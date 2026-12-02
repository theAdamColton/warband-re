// Reconstructed Game_screen: holds a deque of ints (offset 0x100) whose
// destruction is the whole body of the destructor.

#ifndef WBRE_GAME_SCREEN_H
#define WBRE_GAME_SCREEN_H

#include <deque>

class Game_screen
{
  public:
    ~Game_screen() {}

    void set_active_window(int window_id);
    void pop_active_window();

  private:
    char pad_0[0x100];
    std::deque<int> m_100;
};

extern Game_screen game_screen;

#endif
