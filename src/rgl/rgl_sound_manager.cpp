// rglSound_manager: FMOD-backed sound manager.

#include <cstring>
#include <ctime>
#include <new>
#include <pthread.h>
#include <vector>

#include "rgl_fmod.h"
#include "rgl_string.h"

#include "../../include/game_sounds.h"
#include "../../include/rgl_math.h"

class rglIO_Stream;

extern long long rgl_cur_msec[];

class rglCritical_section
{
  public:
    ~rglCritical_section()
    {
        pthread_mutex_destroy(reinterpret_cast<pthread_mutex_t *>(pad_ + 8));
    }
    void enter(bool nested);
    void leave(bool nested);
    char pad_[0x38];
};

struct rglConfig
{
    char pad_[0xe8];
    int m_at_0xe8;
};
extern rglConfig rgl_config;
void rgl_warning(const char *fmt, ...);

class rglMusic_track
{
  public:
    void read(rglIO_Stream &stream, rglString const &name);

    char pad_0[0x10];
    rglString name; // 0x10
    char pad_a8[8]; // 0xa8
};

class rglSound_manager
{
  public:
    rglSound_manager();
    ~rglSound_manager();
    bool init_audio_device(unsigned int);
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
    void set_channel_properties_and_play(FMOD::Channel *channel, rglSound_properties const &props);

    struct track_defaults
    {
        void *m_0;      // 0x00
        int m_8;        // 0x08
        int m_c;        // 0x0c
        int m_10;       // 0x10
        int m_14;       // 0x14
        int m_18;       // 0x18
        char pad_1c[4]; // 0x1c
        float m_20;     // 0x20
        int m_24;       // 0x24
    };

    rglCritical_section cs;                     // 0x0000
    std::vector<rglMusic_track *> music_tracks; // 0x0038
    std::vector<FMOD::Sound *> sounds;          // 0x0050
    int mood_;                                  // 0x0068
    int m_6c;                                   // 0x006c
    int m_70;                                   // 0x0070
    int m_74;                                   // 0x0074
    track_defaults track_elements[100];         // 0x0078, ends at 0x1018
    FMOD::System *system;                       // 0x1018
    std::vector<FMOD::Sound *> tracks;          // 0x1020
    void *m_1038[100];                          // 0x1038, ends at 0x1358
    FMOD::Sound *channels[2];                   // 0x1358
    FMOD::Channel *ptrs[2];                     // 0x1368
    rglMatrix_frame listener_frame;             // 0x1378
    bool flags[2];                              // 0x13b8
    char pad_13ba[0x13d0 - 0x13ba];
    int sound_ids[2];     // 0x13d0
    bool track_flags2[2]; // 0x13d8
    char pad_13da[0x13dc - 0x13da];
    int m_13dc; // 0x13dc
    char pad_13e0[0x1400 - 0x13e0];
    bool m_1400; // 0x1400
};

void rglSound_manager::initialize()
{
    if (rgl_config.m_at_0xe8)
        return;
    if (!init_audio_device(0))
    {
        struct timespec ts;
        ts.tv_sec = 0;
        ts.tv_nsec = 100000000;
        nanosleep(&ts, nullptr);
        ts.tv_sec = 0;
        ts.tv_nsec = 100000000;
        nanosleep(&ts, nullptr);
        if (!init_audio_device(0))
        {
            ts.tv_sec = 0;
            ts.tv_nsec = 1000000000;
            nanosleep(&ts, nullptr);
            rgl_warning("Audio system was not initialized correctly. Error Code: %d", 0);
            ts.tv_sec = 0;
            ts.tv_nsec = 10000000;
            nanosleep(&ts, nullptr);
            init_audio_device(0);
        }
    }
    system->set3DSettings(1.0f, 1.0f, 1.0f);
}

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

void rglSound_manager::play_sound(int id, rglSound_properties const &props)
{
    FMOD::Channel *channel;
    system->playSound(-1, tracks[id], true, &channel);
    int index = -1;
    if (channel == 0)
    {
        if (props.m_0)
            *props.m_0 = -1;
    }
    else
    {
        channel->getIndex(&index);
        if (props.m_0)
            *props.m_0 = index;
        set_channel_properties_and_play(channel, props);
    }
}

void rglSound_manager::reset()
{
    channels[0] = 0;
    flags[0] = false;
    ptrs[0] = 0;
    sound_ids[0] = -1;
    track_flags2[0] = false;
    channels[1] = 0;
    flags[1] = false;
    ptrs[1] = 0;
    sound_ids[1] = -1;
    track_flags2[1] = false;
    mood_ = 0;
    m_13dc = 0;
    m_1400 = false;
    m_6c = -1;
    m_70 = 0;
    m_74 = -1;
    cs.enter(true);
    for (int i = 0; i < 100; i++)
    {
        track_elements[i].m_0 = 0;
        track_elements[i].m_8 = -1;
        track_elements[i].m_c = 0;
        track_elements[i].m_10 = 0;
        track_elements[i].m_14 = 0;
        track_elements[i].m_18 = 0;
        track_elements[i].m_20 = 1.0f;
        track_elements[i].m_24 = 0;
        m_1038[i] = 0;
    }
    cs.leave(true);
}
