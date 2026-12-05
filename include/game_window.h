// Reconstructed Game_window: the polymorphic base for game windows.
// Has two rglString members and two int fields initialized in the constructor.

#ifndef WBRE_GAME_WINDOW_H
#define WBRE_GAME_WINDOW_H

#include "../src/rgl/rgl_string.h"

class rglTab_widget;
class rglIO_Stream;

class Game_window
{
  public:
    Game_window()
    {
        m_8 = 0;
        m_c = 99;
    }

    virtual ~Game_window() {}

    virtual void deactivate();
    virtual void activate() {}
    virtual void activate(rglTab_widget *tab) {}
    virtual void reactivate() {}
    virtual void check(float dt) {}
    virtual void reset() {}
    virtual void save_state(rglIO_Stream &stream) const {}
    virtual void load_state(rglIO_Stream &stream) {}
    virtual bool full_screen() = 0;
    virtual bool mouse_visible()
    {
        return true;
    }

  protected:
    int m_8;        // 0x08
    int m_c;        // 0x0c
    char pad_10[4]; // 0x10
    int m_14;       // 0x14 party id selected in the party window
    int m_18;       // 0x18
    int m_1c;       // 0x1c
    rglString m_20; // 0x20
    rglString m_b8; // 0xb8
};

#endif
