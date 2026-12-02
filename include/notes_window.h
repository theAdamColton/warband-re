// Reconstructed Notes_window: a full-screen game window that clears all
// windows on deactivate.

#ifndef WBRE_NOTES_WINDOW_H
#define WBRE_NOTES_WINDOW_H

#include "game_window.h"
#include "rgl_window_manager.h"

extern void *cur_game;

class Notes_window : public Game_window
{
  public:
    ~Notes_window()
    {
        if (ptr_b != 0)
            delete ptr_b;
        if (ptr_a != 0)
            delete ptr_a;
    }

    void activate()
    {
        void *a = ptr_a;
        int_238 = -1;
        int_23c = -1;
        float_240 = -1.0f;
        ptr_200 = a;
        ptr_218 = ptr_b;
        create_window(*(int *)((char *)cur_game + 0x1447c), *(int *)((char *)cur_game + 0x14480));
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
    void create_window(int x, int y);

    char pad_150[0x1f8 - 0x150]; // 0x150
    void *ptr_a;                 // 0x1f8
    void *ptr_200;               // 0x200
    char pad_208[0x210 - 0x208]; // 0x208
    void *ptr_b;                 // 0x210
    void *ptr_218;               // 0x218
    char pad_220[0x238 - 0x220]; // 0x220
    int int_238;                 // 0x238
    int int_23c;                 // 0x23c
    float float_240;             // 0x240
};

#endif
