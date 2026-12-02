// Reconstructed Game_window: the polymorphic base for game windows.
// Virtual methods are empty / constant in the base; derived classes
// hide them with non-virtual same-name methods.

#ifndef WBRE_GAME_WINDOW_H
#define WBRE_GAME_WINDOW_H

class rglTab_widget;
class rglIO_Stream;

class Game_window
{
  public:
    virtual void deactivate() {}
    virtual void activate() {}
    virtual void activate(rglTab_widget *tab) {}
    virtual void reactivate() {}
    virtual void check(float dt) {}
    virtual void reset() {}
    virtual void save_state(rglIO_Stream &stream) const {}
    virtual void load_state(rglIO_Stream &stream) {}
    virtual bool mouse_visible()
    {
        return true;
    }
    virtual bool full_screen()
    {
        return false;
    }
};

#endif
