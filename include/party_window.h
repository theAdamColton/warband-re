// Reconstructed Party_window: a game window with inline overrides
// for full_screen/reactivate and a pointer member freed in the destructor.

#ifndef WBRE_PARTY_WINDOW_H
#define WBRE_PARTY_WINDOW_H

#include "game_window.h"
#include "mission.h"

class Party_window : public Game_window
{
  public:
    ~Party_window()
    {
        if (m_158)
            delete m_158;
    }

    void deactivate();

    bool full_screen()
    {
        return true;
    }

    void reactivate()
    {
        update_info_board();
        Mission::use_true_random_faces = 1;
    }

    void update_info_board();

  private:
    char pad_150[0x8]; // 0x150
    void *m_158;       // 0x158
};

#endif
