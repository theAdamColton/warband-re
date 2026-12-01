// rglSound_manager: FMOD-backed sound manager.

#include <vector>

#include "rgl_fmod.h"

#include "../../include/rgl_math.h"

class rglIO_Stream;
class rglString;
struct rglSound_properties;

class rglSound_manager
{
  public:
    rglSound_manager();
    ~rglSound_manager();
    void set_mood(int mood);
    void close();
    void reset();
    void initialize();
    void stop_sound(int id);
    void stop_current_track(int id);
    void stop_all_music();
    FMOD::Sound *get_sound(int const &id);
    rglMatrix_frame *get_listener_frame();
    void set_listener_frame(rglMatrix_frame const &frame);
    void sound_set_defaults(int const &id, float channels, float spacing, float min_dist, int loop);
    void sound_get_defaults(int const &id, float *channels, float *spacing, float *min_dist, int *loop);
    unsigned int sound_get_length(int const &id);
    FMOD::Channel *get_channel_with_index(int const &id);
    int get_number_of_active_channels();
    void set_channel_position(int const &id, rglVec3 const &pos);
    void start_track(int mood, int const &track_id);
    void play_sound(int id, rglSound_properties const &props);
    void read_track(rglIO_Stream &stream, rglString const &name);
    void load_sound(rglString const &name, bool stream);
    static FMOD_RESULT channel_callback(FMOD_CHANNEL *channel, FMOD_CHANNEL_CALLBACKTYPE type, void *userdata,
                                        void *userdata2);

  private:
    char pad_0[0x50];                  // 0x0000
    std::vector<FMOD::Sound *> sounds; // 0x0050
    int mood_;                         // 0x0068
    char pad_6c[0x1018 - 0x6c];        // 0x006c
    FMOD::System *system;              // 0x1018
    std::vector<FMOD::Sound *> tracks; // 0x1020
    char pad_1038[0x1358 - 0x1038];    // 0x1038
    FMOD::Sound *channels[2];          // 0x1358
    FMOD::Channel *ptrs[2];            // 0x1368
    rglMatrix_frame listener_frame;    // 0x1378
    bool flags[2];                     // 0x13b8
};

void rglSound_manager::set_mood(int mood)
{
    mood_ = mood;
}

void rglSound_manager::close()
{
    system->close();
}

FMOD::Sound *rglSound_manager::get_sound(int const &id)
{
    return sounds[id];
}

rglMatrix_frame *rglSound_manager::get_listener_frame()
{
    return &listener_frame;
}

void rglSound_manager::sound_set_defaults(int const &id, float channels, float spacing, float min_dist,
                                          int loop)
{
    tracks[id]->setDefaults(channels, spacing, min_dist, loop);
}

void rglSound_manager::sound_get_defaults(int const &id, float *channels, float *spacing, float *min_dist,
                                          int *loop)
{
    tracks[id]->getDefaults(channels, spacing, min_dist, loop);
}

unsigned int rglSound_manager::sound_get_length(int const &id)
{
    unsigned int length;
    tracks[id]->getLength(&length, 2);
    return length;
}

void rglSound_manager::stop_sound(int id)
{
    FMOD::Channel *channel;
    system->getChannel(id, &channel);
    channel->stop();
}

void rglSound_manager::stop_current_track(int id)
{
    channels[id]->release();
    channels[id] = 0;
    flags[id] = false;
    ptrs[id] = 0;
}

void rglSound_manager::stop_all_music()
{
    if (channels[0])
    {
        channels[0]->release();
        channels[0] = 0;
        flags[0] = false;
        ptrs[0] = 0;
    }
    if (channels[1])
    {
        channels[1]->release();
        channels[1] = 0;
        flags[1] = false;
        ptrs[1] = 0;
    }
}

FMOD::Channel *rglSound_manager::get_channel_with_index(int const &id)
{
    FMOD::Channel *channel;
    system->getChannel(id, &channel);
    return channel;
}

int rglSound_manager::get_number_of_active_channels()
{
    int count;
    system->getChannelsPlaying(&count);
    return count;
}

void rglSound_manager::set_channel_position(int const &id, rglVec3 const &pos)
{
    FMOD_VECTOR v = {pos.x, pos.y, pos.z};
    FMOD::Channel *channel;
    system->getChannel(id, &channel);
    channel->set3DAttributes(&v, 0);
}
