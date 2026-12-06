// rglSound_manager: FMOD-backed sound manager.

// The target's error helper calls the engine's out-of-line rgl_snprintf
// symbol directly; reference it the same way here instead of pulling in the
// header's inline copy (which would emit a weak definition in this TU).
#define WBRE_RGL_SNPRINTF_H
int rgl_snprintf(char *buf, unsigned long size, const char *fmt, ...);

#include <cstring>
#include <ctime>
#include <new>
#include <pthread.h>
#include <utility>
#include <vector>

#include "rgl_fmod.h"
#include "rgl_music_track.h"
#include "rgl_string.h"

#include "../../include/game_sounds.h"
#include "../../include/language_manager.h"
#include "../../include/rgl_math.h"

class rglIO_Stream;

extern unsigned long rgl_cur_msec[5];
void rgl_warning(const char *fmt, ...);

extern "C"
{
    int SDL_AtomicSet(int *a, int v);
}

class rglConfig
{
  public:
    char pad_0[0x10];
    float m_at_0x10;
    float m_at_0x14;
    char pad_18[0xdc - 0x18];
    int m_at_0xdc; // 0xdc
    char pad_e0[4];
    int m_at_0xe4; // 0xe4
    int m_at_0xe8; // 0xe8
    char pad_ec[0x148 - 0xec];
    int m_at_0x148; // 0x148
};
extern rglConfig rgl_config;

class rglCritical_section
{
  public:
    inline ~rglCritical_section()
    {
        pthread_mutex_destroy(&m_mutex);
    }
    inline void initialize()
    {
        SDL_AtomicSet(&m_atomic, -1);
        pthread_mutexattr_init(&m_mutexattr);
        pthread_mutexattr_settype(&m_mutexattr, 1);
        pthread_mutex_init(&m_mutex, &m_mutexattr);
    }
    void enter(bool nested);
    void leave(bool nested);

  private:
    int m_atomic;                    // 0x00
    char pad_[4];                    // 0x04
    pthread_mutex_t m_mutex;         // 0x08
    pthread_mutexattr_t m_mutexattr; // 0x30
};

class rglSound
{
  public:
    rglSound();
    float get_volume() const;
    float get_frequency() const;
    float get_priority() const;
    int get_num_sample_points() const;

    int id;                // 0x00
    int flags;             // 0x04
    float duration;        // 0x08
    char pad_c[4];         // 0x0c
    rglString name;        // 0x10
    float frequency;       // 0xa8
    int num_sample_points; // 0xac
};

extern unsigned int vc_rand_seed;

class rglSound_manager
{
  public:
    rglSound_manager();
    ~rglSound_manager();
    bool init_audio_device(unsigned int);
    void set_mood(int mood);
    void tick();
    void check_music();
    void close();
    void reset();
    void initialize();
    void stop_sound(int id);
    void stop_all_sounds(bool stop_every);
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
    void play_sound(rglString const &name, rglSound_properties const &props);
    void check_streams();
    void read_track(rglIO_Stream &stream, rglString const &name);
    void read_sound(rglIO_Stream &stream, rglString const &name, int const &id);
    int load_sound(rglString const &name, bool stream);
    static FMOD_RESULT channel_callback(FMOD_CHANNEL *channel, FMOD_CHANNEL_CALLBACKTYPE type, void *userdata,
                                        void *userdata2);

  private:
    void set_channel_properties_and_play(FMOD::Channel *channel, rglSound_properties const &props);
    static void set_listener_frame_impl(rglSound_manager *sm, rglMatrix_frame const &frame);

    struct track_defaults
    {
        int *m_0 = 0;
        int m_8 = -1;
        int m_c = 0;
        int m_10 = 0;
        int m_14 = 0;
        int m_18 = 0;
        char pad_1c[4];
        float m_20 = 1.0f;
        int m_24 = 0;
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
    char pad_13ba[2];
    int m_13bc;     // 0x13bc
    int m_13c0 = 0; // 0x13c0
    int pad_13c4;
    long long m_13c8 = rgl_cur_msec[0]; // 0x13c8
    int sound_ids[2];                   // 0x13d0
    bool track_flags2[2];               // 0x13d8
    char pad_13da[2];
    int m_13dc;     // 0x13dc
    int m_13e0 = 0; // 0x13e0
    char pad_13e4[4];
    long long m_13e8 = rgl_cur_msec[0]; // 0x13e8
    int m_13f0 = 0;                     // 0x13f0
    char pad_13f4[4];
    long long m_13f8 = rgl_cur_msec[0]; // 0x13f8
    bool m_1400;                        // 0x1400
};

rglSound_manager::rglSound_manager()
{
    cs.initialize();
    system = nullptr;
    reset();
}

// WBRE_EQUIV _ZN16rglSound_managerD1Ev: byte-identical except the second loop's back-edge test (GCC flips the cmp operand order/branch polarity: `cmp i,count; jb` vs target `cmp count,i; ja`); same delete+nullify loops, same clear() stores, same member-vector frees
// WBRE_EQUIV _ZN16rglSound_managerD2Ev: same function as D1Ev (alias), same reason
rglSound_manager::~rglSound_manager()
{
    for (size_t i = 0; i < sounds.size(); i++)
    {
        if (sounds[i])
        {
            delete (rglSound *)sounds[i];
            sounds[i] = 0;
        }
    }
    for (size_t i = 0; i < music_tracks.size(); i++)
    {
        if (music_tracks[i])
        {
            delete music_tracks[i];
            music_tracks[i] = 0;
        }
    }
    sounds.clear();
    music_tracks.clear();
}

// WBRE_WIP _ZN16rglSound_manager17init_audio_deviceEj: identical call order/args, loop bounds and return value
// (the Unicorn call traces agree on every trial); only codegen differs: GCC 5.4 devirtualises and inlines
// `rgl_log << output_type` (sprintf/append/flush body, 6 flush copies) where the target keeps the vtable call
// (slot 6), so the two garbage-vtable faults land on different addresses. Needed by initialize() in this TU.
bool rglSound_manager::init_audio_device(unsigned int)
{
    FMOD_System_Create(&system);
    system->setHardwareChannels(0);
    int num_drivers;
    system->getNumDrivers(&num_drivers);
    if (num_drivers != 0)
    {
        FMOD_SPEAKERMODE source_speakers;
        unsigned int driver_flags;
        system->getDriverCaps(0, &driver_flags, 0, &source_speakers);
        system->setSpeakerMode(source_speakers);
        if (driver_flags & 2)
            system->setDSPBufferSize(0x400, 10);
        char driver_name[512];
        system->getDriverInfo(0, driver_name, 0x100, 0);
        if (strstr(driver_name, "SigmaTel") != 0)
            system->setSoftwareFormat(48000, (FMOD_SOUND_FORMAT)5, 0, 0, (FMOD_DSP_RESAMPLER)1);
    }
    if (rgl_config.m_at_0x148)
        system->setOutput((FMOD_OUTPUTTYPE)7);
    FMOD_RESULT result = system->init(100, 2, 0);
    if (result == 0x38)
    {
        system->setSpeakerMode((FMOD_SPEAKERMODE)2);
        result = system->init(100, 2, 0);
    }
    if (result != 0)
    {
        rgl_log.write("WARNING: Audio System initialize error: Auto-detecting new audio output type\n");
        system->setOutput(FMOD_OUTPUTTYPE_AUTOMATIC);
        result = system->init(100, 2, 0);
        if (result != 0)
        {
            rgl_config.m_at_0x148 = 1;
            rgl_log.write("WARNING: Audio System initialize error: WINMM output is set\n");
            int output_type = 6;
            do
            {
                rgl_log.write("Trying sound output(100):");
                rgl_log << output_type << "\n";
                system->setOutput((FMOD_OUTPUTTYPE)output_type);
                result = system->init(100, 2, 0);
                output_type = output_type + 1;
            } while (output_type <= 27 && result != 0);
            if (result != 0)
            {
                output_type = 6;
                do
                {
                    rgl_log.write("Trying sound output(30):");
                    rgl_log << output_type << "\n";
                    system->setOutput((FMOD_OUTPUTTYPE)output_type);
                    result = system->init(32, 0, 0);
                    output_type = output_type + 1;
                } while (output_type <= 27 && result != 0);
            }
        }
    }
    return true;
}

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

// WBRE_EQUIV _ZN16rglSound_manager4tickEv: same logic; GCC places the mood_=0 branch and the shared setVolume tail differently (block reordering / branch polarity)
void rglSound_manager::tick()
{
    if (rgl_config.m_at_0xe8)
        return;

    if ((float)(long long)(rgl_cur_msec[m_13c0] - m_13c8) / 100000.0f > 0.5f)
    {
        if (!rgl_config.m_at_0xe4)
            check_music();
        check_streams();
        m_13c8 = rgl_cur_msec[m_13c0];
    }

    if (!rgl_config.m_at_0xe4)
    {
        float volume = rgl_config.m_at_0x10;
        if (track_flags2[0])
        {
            float t = (float)(long long)(rgl_cur_msec[m_13e0] - m_13e8) / 100000.0f;
            if (t > 5.0f)
            {
                channels[0]->release();
                channels[0] = 0;
                flags[0] = false;
                ptrs[0] = 0;
                track_flags2[0] = false;
                volume = 0.0f;
            }
            else
            {
                t /= 5.0f;
                float fade;
                if (t < 0.0f)
                    fade = 1.0f;
                else if (t < 1.0f)
                    fade = 1.0f - t;
                else
                    fade = 0.0f;
                volume = fade * rgl_config.m_at_0x10;
            }
        }

        if (flags[1])
            ptrs[1]->setVolume(rgl_config.m_at_0x10);

        if (ptrs[0])
        {
            float current;
            ptrs[0]->getVolume(&current);
            if (volume != current || flags[1])
            {
                if (flags[1])
                {
                    float t = (float)(long long)(rgl_cur_msec[m_13f0] - m_13f8) / 100000.0f;
                    if (t > 5.0f)
                        mood_ = 0;
                    else
                    {
                        t /= 5.0f;
                        float fade;
                        if (t < 0.0f)
                            fade = 1.0f;
                        else if (t >= 1.0f)
                            fade = 0.0f;
                        else
                            fade = 1.0f - t;
                        volume *= fade;
                    }
                }
                ptrs[0]->setVolume(volume);
            }
        }
    }

    system->update();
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

void rglSound_manager::set_listener_frame_impl(rglSound_manager *sm, rglMatrix_frame const &frame)
{
    sm->listener_frame = frame;
    FMOD_VECTOR pos = {sm->listener_frame.o.x, sm->listener_frame.o.y, sm->listener_frame.o.z};
    FMOD_VECTOR forward = {-sm->listener_frame.rot_u.x, -sm->listener_frame.rot_u.y,
                           -sm->listener_frame.rot_u.z};
    FMOD_VECTOR up = {sm->listener_frame.rot_f.x, sm->listener_frame.rot_f.y, sm->listener_frame.rot_f.z};
    sm->system->set3DListenerAttributes(0, &pos, nullptr, &forward, &up);
}

void rglSound_manager::set_listener_frame(rglMatrix_frame const &frame)
{
    if (rgl_config.m_at_0xe8)
        return;
    set_listener_frame_impl(this, frame);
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

// WBRE_EQUIV _ZN16rglSound_manager15stop_all_soundsEb: same channel scan (getIndex guard, getChannel,
// isPlaying/getMode loop-flag, stop_sound on loop or param), same identity-frame listener reset;
// only frame layout, register allocation and basic-block placement differ (422 vs 419 bytes)
void rglSound_manager::stop_all_sounds(bool stop_every)
{
    if (rgl_config.m_at_0xe8 != 0)
        return;
    for (int i = 0; i < 100; i++)
    {
        bool looping = false;
        bool skip = false;
        for (int j = 0; j < 2; j++)
        {
            int index;
            ptrs[j]->getIndex(&index);
            if (index == i)
            {
                skip = true;
                break;
            }
            FMOD::Channel *channel;
            system->getChannel(i, &channel);
            bool playing = false;
            channel->isPlaying(&playing);
            if (playing)
            {
                unsigned int mode = 0;
                channel->getMode(&mode);
                if (mode & 6)
                    looping = true;
            }
        }
        if (skip)
            continue;
        if (looping || stop_every)
            stop_sound(i);
    }
    rglMatrix_frame frame;
    frame.identity();
    set_listener_frame(frame);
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

void rglSound_manager::play_sound(rglString const &name, rglSound_properties const &props)
{
    cs.enter(true);
    struct guard
    {
        rglCritical_section &cs;
        ~guard()
        {
            cs.leave(true);
        }
    } g = {cs};
    for (int i = 0; i < 100; i++)
    {
        if (m_1038[i] == 0)
        {
            track_elements[i] = *(track_defaults const *)&props;
            FMOD::Sound *sound;
            system->createStream(name.char_p(), 0x10080, 0, &sound);
            m_1038[i] = sound;
            float channels;
            float spacing;
            float min_dist;
            int loop;
            sound->getDefaults(&channels, &spacing, &min_dist, &loop);
            sound->setDefaults(channels, spacing, min_dist, 0xff);
            if (props.m_0)
                *props.m_0 = -1;
            break;
        }
    }
}

void rglSound_manager::start_track(int mood, int const &track_id)
{
    sound_ids[track_id] = mood;
    rglMusic_track *track = music_tracks[sound_ids[track_id]];
    if (track->flags & 0x40)
    {
        system->createSound(track->name.char_p(), 0x10082, 0, &channels[track_id]);
    }
    else
    {
        system->createSound(track->name.char_p(), 0x10080, 0, &channels[track_id]);
    }
    flags[track_id] = true;
    ptrs[track_id] = 0;
    track_flags2[track_id] = false;
    music_tracks[sound_ids[track_id]]->m_a8 = (float)(long long)rgl_cur_msec[0] / 100000.0f;
}

void rglSound_manager::read_track(rglIO_Stream &stream, rglString const &name)
{
    music_tracks.push_back(new rglMusic_track());
    music_tracks[music_tracks.size() - 1]->read(stream, name);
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

void rglSound_manager::set_channel_properties_and_play(FMOD::Channel *channel,
                                                       rglSound_properties const &props)
{
    unsigned int mode = (props.m_c & 1) ? 8 : 16;
    mode |= (props.m_c & 2) ? 2 : 1;
    channel->setMode(mode);
    if (!(props.m_c & 1))
    {
        FMOD_VECTOR pos = {*(float *)&props.m_10, *(float *)&props.m_14, *(float *)&props.m_18};
        channel->set3DAttributes(&pos, 0);
    }
    float volume = rgl_config.m_at_0x14;
    channel->setVolume(((rglSound *)sounds[props.m_8])->get_volume() * volume);
    if (props.m_c & 4)
    {
        int num = ((rglSound *)sounds[props.m_8])->get_num_sample_points();
        int position = 0;
        if (num > 1)
        {
            vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
            int r = (vc_rand_seed >> 16) & 0x7fff;
            position = r % num;
        }
        channel->setPosition(position, 2);
    }
    float freq = props.m_20;
    if (freq != 1.0f && !rgl_config.m_at_0xdc && !(props.m_c & 8))
        channel->setFrequency(((rglSound *)sounds[props.m_8])->get_frequency() * freq);
    channel->setPriority(props.m_24);
    channel->setUserData(props.m_0);
    channel->setCallback(channel_callback);
    channel->setPaused(false);
}

void rglSound_manager::check_streams()
{
    for (int i = 0; i < 100; i++)
    {
        if (m_1038[i] == 0)
            continue;
        FMOD_OPENSTATE state;
        ((FMOD::Sound *)m_1038[i])->getOpenState(&state, 0, 0, 0);
        if (state != FMOD_OPENSTATE_READY)
            continue;
        FMOD::Channel *channel = 0;
        if (system->playSound(-1, (FMOD::Sound *)m_1038[i], true, &channel) != 0 || channel == 0)
        {
            if (track_elements[i].m_0)
                *track_elements[i].m_0 = -1;
            ((FMOD::Sound *)m_1038[i])->release();
        }
        else
        {
            if (track_elements[i].m_0)
            {
                int index;
                channel->getIndex(&index);
                *track_elements[i].m_0 = index;
            }
            unsigned int length;
            ((FMOD::Sound *)m_1038[i])->getLength(&length, 1);
            int sound_id = track_elements[i].m_8;
            float spacing;
            float min_dist;
            int loop;
            ((FMOD::Sound *)m_1038[i])
                ->getDefaults(&((rglSound *)sounds[sound_id])->frequency, &spacing, &min_dist, &loop);
            ((FMOD::Sound *)m_1038[i])
                ->setDefaults(((rglSound *)sounds[sound_id])->frequency, spacing, min_dist,
                              (int)(((rglSound *)sounds[sound_id])->get_priority() * 250.0f));
            unsigned int num_samples;
            ((FMOD::Sound *)m_1038[i])->getLength(&num_samples, 2);
            ((rglSound *)sounds[sound_id])->num_sample_points = num_samples;
            ((rglSound *)sounds[sound_id])->duration =
                (float)num_samples / ((rglSound *)sounds[sound_id])->frequency;
            set_channel_properties_and_play(channel, *(rglSound_properties const *)&track_elements[i]);
        }
        m_1038[i] = 0;
        track_elements[i].m_0 = 0;
        track_elements[i].m_8 = -1;
        track_elements[i].m_c = 0;
        track_elements[i].m_10 = 0;
        track_elements[i].m_14 = 0;
        track_elements[i].m_18 = 0;
        track_elements[i].m_20 = 1.0f;
        track_elements[i].m_24 = 0;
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

rglSound_manager rgl_sound_manager;

// WBRE_EQUIV _ZN16rglSound_manager16channel_callbackEP12FMOD_CHANNEL25FMOD_CHANNEL_CALLBACKTYPEPvS3_: identical behaviour (critical-section enter, getUserData only for type 0, store -1 through the user data, leave, return 0); GCC keeps the cold type==0 block out of line after the stack-canary check (129 vs 143 bytes) while the target lays it out inline
// FMOD channel callback: on a set-position request the channel's user data is
// marked as dead (-1) so the owning track stops using it.
FMOD_RESULT rglSound_manager::channel_callback(FMOD_CHANNEL *channel, FMOD_CHANNEL_CALLBACKTYPE type,
                                               void *userdata, void *userdata2)
{
    (void)userdata;
    (void)userdata2;
    rgl_sound_manager.cs.enter(true);
    if (type == FMOD_CHANNEL_CALLBACKTYPE_SETPOSITION)
    {
        void *data;
        ((FMOD::Channel *)channel)->getUserData(&data);
        if (data)
            *(int *)data = -1;
    }
    rgl_sound_manager.cs.leave(true);
    return 0;
}

static int sound_file_not_found(rglString const &name)
{
    char buf[512];
    rgl_snprintf(buf, sizeof buf, "Sound file could not be found: %s", name.char_p());
    rgl_log.write(buf);
    return -1;
}

// WBRE_EQUIV _ZN16rglSound_manager10load_soundERK9rglStringb: identical logic (mode = stream ? 0x110 : 0x108 via sbb/and/add, createSound, error helper, set3DMinMaxDistance(2,80), push_back fast/grow paths, return (int)size-1); GCC allocates `this` to rbp instead of rbx (mask to ebx instead of ebp) and lays out the error/3D/grow cold blocks with different alignment padding (269 vs 287 bytes)
int rglSound_manager::load_sound(rglString const &name, bool stream)
{
    FMOD::Sound *sound = 0;
    FMOD_RESULT result = system->createSound(name.char_p(), stream ? 0x110 : 0x108, 0, &sound);
    if (result == 0 && sound != 0)
    {
        if (stream)
            sound->set3DMinMaxDistance(2.0f, 80.0f);
        tracks.push_back(sound);
        return (int)tracks.size() - 1;
    }
    return sound_file_not_found(name);
}

// WBRE_EQUIV _ZN16rglSound_manager10read_soundER12rglIO_StreamRK9rglStringRKi: same probe order (module languages path, module path, base languages path, base path), same four fcaseopen/fclose pairs, same load_sound/flags handling and the same FMOD getDefaults/setDefaults/getLength tail; GCC 5.4 keeps `this` in rbp instead of r13 and lays out the cold blocks differently (973B vs 1081B)
// Reads one sound entry: probes the module and the base-game sound directories
// for the file (plain first, then the language sub-directory) and loads
// whichever variant exists. The `id` parameter is unused by the original.
void rglSound_manager::read_sound(rglIO_Stream &stream, rglString const &name, int const &id)
{
    (void)id;
    rglSound *sound = new rglSound();
    sounds.push_back((FMOD::Sound *)sound);
    stream >> sound->name >> sound->flags;
    if (!rgl_config.m_at_0xe8)
    {
        char path[0x200];
        _IO_FILE *file;
        {
            rglString language(language_manager.m_3ecf0);
            rgl_snprintf(path, sizeof path, "%sSounds/languages/%s/%s", name.char_p(), language.char_p(),
                         sound->name.char_p());
        }
        if ((file = fcaseopen(path, "r")))
            fclose(file);
        else
            rgl_snprintf(path, sizeof path, "%sSounds/%s", name.char_p(), sound->name.char_p());
        if ((file = fcaseopen(path, "r")))
            fclose(file);
        else
        {
            rglString language(language_manager.m_3ecf0);
            rgl_snprintf(path, sizeof path, "%sSounds/languages/%s/%s", get_base_path(), language.char_p(),
                         sound->name.char_p());
        }
        if ((file = fcaseopen(path, "r")))
            fclose(file);
        else
            rgl_snprintf(path, sizeof path, "%sSounds/%s", get_base_path(), sound->name.char_p());
        if ((file = fcaseopen(path, "r")))
        {
            fclose(file);
            if (sound->flags & 8)
                sound->name = path;
            else
                sound->id = rgl_sound_manager.load_sound(rglString(path), !(sound->flags & 1));
        }
        else
        {
            sound->name.clear();
        }
    }
    else
    {
        sound->name.clear();
    }
    if (sound->id >= 0)
    {
        float spacing;
        float min_distance;
        int loop;
        unsigned int length;
        rgl_sound_manager.tracks[sound->id]->getDefaults(&sound->frequency, &spacing, &min_distance, &loop);
        rgl_sound_manager.tracks[sound->id]->setDefaults(sound->frequency, spacing, min_distance,
                                                         (int)(sound->get_priority() * 250.0f));
        rgl_sound_manager.tracks[sound->id]->getLength(&length, 2);
        sound->num_sample_points = length;
        sound->duration = (float)length / sound->frequency;
    }
}
