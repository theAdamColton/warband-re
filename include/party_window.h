// Reconstructed Party_window: a game window with inline overrides
// for full_screen/reactivate and a pointer member freed in the destructor.

#ifndef WBRE_PARTY_WINDOW_H
#define WBRE_PARTY_WINDOW_H

#include "game_window.h"
#include "mission.h"
#include "rgl_window_manager.h"

extern void *cur_presentation_container;

class Party_window : public Game_window
{
  public:
    ~Party_window()
    {
        if (m_158)
            delete m_158;
    }

    void deactivate()
    {
        for (size_t i = 0; i < (size_t)(m_160 - m_158); i++)
        {
            void *e = m_158[i];
            cur_presentation_container = 0;
            *(void **)((char *)e + 8) = *(void **)e;
            e = m_158[i];
            if (e)
            {
                void *inner = *(void **)e;
                *(void **)((char *)e + 8) = inner;
                if (inner)
                    ::operator delete(inner);
                ::operator delete(e);
            }
        }
        m_160 = m_158;
        cur_presentation_container = 0;
        rgl_window_manager.clear_all();
        Mission::use_true_random_faces = 0;
    }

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
    void **m_158;      // 0x158
    void **m_160;      // 0x160
};

#endif
