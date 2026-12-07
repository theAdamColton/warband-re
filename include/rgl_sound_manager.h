// Minimal rglSound_manager declaration for window headers that call set_mood.
#ifndef WBRE_RGL_SOUND_MANAGER_H
#define WBRE_RGL_SOUND_MANAGER_H

class rglVec3;
class rglIO_Stream;
class rglString;

class rglSound_manager
{
  public:
    void set_mood(int mood);
    void read_track(rglIO_Stream &stream, rglString const &name);
    void stop_sound(int id);
    void stop_all_sounds(bool stop_every);
    void set_channel_position(int const &id, rglVec3 const &pos);
};

extern rglSound_manager rgl_sound_manager;

#endif
