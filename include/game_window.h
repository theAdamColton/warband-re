// Reconstructed Game_window: the small override methods that are pure
// no-ops / constant in the target (the window's base-class interface). They
// are defined inline in the class body (weak in the target). The class is
// polymorphic in the original (vtable at offset 0, set by the constructor),
// but the methods reconstructed here never touch the vtable or any member, so
// a plain class body reproduces their bytes exactly. The constructor is left
// undefined (it stores the vtable pointer, which cannot be matched without
// reproducing the whole vtable).

#ifndef WBRE_GAME_WINDOW_H
#define WBRE_GAME_WINDOW_H

class rglTab_widget;
class rglIO_Stream;

class Game_window
{
  public:
    void deactivate() {}
    void activate() {}
    void activate(rglTab_widget *tab) {}
    void reactivate() {}
    void check(float dt) {}
    void reset() {}
    void save_state(rglIO_Stream &stream) const {}
    void load_state(rglIO_Stream &stream) {}

    bool mouse_visible()
    {
        return true;
    }
};

#endif
