// Minimal rglSound_manager declaration for window headers that call set_mood.
#ifndef WBRE_RGL_SOUND_MANAGER_H
#define WBRE_RGL_SOUND_MANAGER_H

class rglSound_manager
{
  public:
    void set_mood(int mood);
    void stop_sound(int id);
};

extern rglSound_manager rgl_sound_manager;

#endif
