// Minimal FMOD (libfmodex64) declarations: just the types and methods the
// reconstructed rglSound_manager code references. Plain declarations, not Havok.

#ifndef WBRE_RGL_FMOD_H
#define WBRE_RGL_FMOD_H

#include "rgl_string.h"

typedef unsigned int FMOD_RESULT;
typedef int FMOD_CHANNELINDEX;

struct FMOD_CHANNEL;

enum FMOD_CHANNEL_CALLBACKTYPE
{
    FMOD_CHANNEL_CALLBACKTYPE_SETPOSITION = 0,
    FMOD_CHANNEL_CALLBACKTYPE_SECVOLUME = 1,
    FMOD_CHANNEL_CALLBACKTYPE_SECATTRIBUTES = 2,
    FMOD_CHANNEL_CALLBACKTYPE_VIRTUALVOICE = 3
};

enum FMOD_OUTPUTTYPE
{
    FMOD_OUTPUTTYPE_AUTOMATIC = 0
};
enum FMOD_SPEAKERMODE
{
    FMOD_SPEAKERMODE_DEFAULT = 0
};
enum FMOD_SOUND_FORMAT
{
    FMOD_SOUND_FORMAT_NONE = 0
};
enum FMOD_DSP_RESAMPLER
{
    FMOD_DSP_RESAMPLER_DEFAULT = 0
};
enum FMOD_OPENSTATE
{
    FMOD_OPENSTATE_READY = 0
};

struct FMOD_VECTOR
{
    float x;
    float y;
    float z;
};

struct FMOD_GUID
{
    unsigned int Data1;
    unsigned short Data2;
    unsigned short Data3;
    unsigned char Data4[8];
};

// The target mangles the exinfo parameter as the bare global name
// FMOD_CREATESOUNDEXINFO (see PLT _ZN4FMOD6System11createSound...P22FMOD_...).
struct FMOD_CREATESOUNDEXINFO;
namespace FMOD
{
class System;
}

extern "C" FMOD_RESULT FMOD_System_Create(FMOD::System **system);

namespace FMOD
{
class Channel;
class Sound;

class Sound
{
  public:
    char pad_0[0x10]; // 0x00
    FMOD_RESULT setDefaults(float num_channels, float channel_spacing, float min_distance, int loop_count);
    FMOD_RESULT getDefaults(float *num_channels, float *channel_spacing, float *min_distance,
                            int *loop_count);
    FMOD_RESULT getLength(unsigned int *length, unsigned int flags);
    FMOD_RESULT set3DMinMaxDistance(float min, float max);
    FMOD_RESULT getOpenState(FMOD_OPENSTATE *state, unsigned int *percent, bool *queue, bool *disk);
    FMOD_RESULT release();
};

class System
{
  public:
    FMOD_RESULT close();
    FMOD_RESULT init(int max_channels, unsigned int flags, void *extra_driver_data);
    FMOD_RESULT update();
    FMOD_RESULT setOutput(FMOD_OUTPUTTYPE type);
    FMOD_RESULT setSpeakerMode(FMOD_SPEAKERMODE mode);
    FMOD_RESULT setSoftwareFormat(int sample_rate, FMOD_SOUND_FORMAT format, int num_speakers, int reserved,
                                  FMOD_DSP_RESAMPLER resampler);
    FMOD_RESULT set3DSettings(float min_distance, float max_distance, float rel_gain);
    FMOD_RESULT set3DListenerAttributes(int listener_num, FMOD_VECTOR const *listener_pos,
                                        FMOD_VECTOR const *listener_vel, FMOD_VECTOR const *listener_forward,
                                        FMOD_VECTOR const *listener_up);
    FMOD_RESULT setDSPBufferSize(unsigned int buffer_length, int num_buffers);
    FMOD_RESULT setHardwareChannels(int num_channels);
    FMOD_RESULT getNumDrivers(int *num);
    FMOD_RESULT getDriverInfo(int id, char *name, int length, FMOD_GUID *guid);
    FMOD_RESULT getDriverCaps(int id, unsigned int *flags, int *unused, FMOD_SPEAKERMODE *sourcetype);
    FMOD_RESULT createSound(char const *filename, unsigned int length, FMOD_CREATESOUNDEXINFO *exinfo,
                            Sound **sound);
    FMOD_RESULT createStream(char const *filename, unsigned int length, FMOD_CREATESOUNDEXINFO *exinfo,
                             Sound **sound);
    FMOD_RESULT playSound(FMOD_CHANNELINDEX channel_id, Sound *sound, bool paused, Channel **channel);
    FMOD_RESULT getChannel(int channel_id, Channel **channel);
    FMOD_RESULT getChannelsPlaying(int *num_channels);
};

class Channel
{
  public:
    FMOD_RESULT setCallback(FMOD_RESULT (*callback)(FMOD_CHANNEL *, FMOD_CHANNEL_CALLBACKTYPE, void *,
                                                    void *));
    FMOD_RESULT setPaused(bool paused);
    FMOD_RESULT stop();
    FMOD_RESULT setVolume(float volume);
    FMOD_RESULT getVolume(float *volume);
    FMOD_RESULT setFrequency(float frequency);
    FMOD_RESULT setPosition(unsigned int pc, unsigned int voicecap);
    FMOD_RESULT getPosition(unsigned int *pc, unsigned int voicecap);
    FMOD_RESULT setMode(unsigned int mode);
    FMOD_RESULT getMode(unsigned int *mode);
    FMOD_RESULT setPriority(int priority);
    FMOD_RESULT set3DAttributes(FMOD_VECTOR const *pos, FMOD_VECTOR const *vel);
    FMOD_RESULT setUserData(void *userdata);
    FMOD_RESULT getUserData(void **userdata);
    FMOD_RESULT isPlaying(bool *is_playing);
    FMOD_RESULT getIndex(int *index);
};
} // namespace FMOD

#endif
