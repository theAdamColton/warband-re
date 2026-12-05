// Mission_object methods (scene-prop instances; see include/mission.h).
#define WBRE_NO_MISSION_DELETE_OBJECT_DEF
#include "../../include/mission.h"
#include "../../include/module_ini_options.h"

extern Module_ini_options module_ini_options;

extern unsigned long rgl_cur_msec[5]; // per timer type

// Schedule the object for removal secs seconds from now.
void Mission_object::prune_after_secs(const float &secs)
{
    prune = true;
    prune_msec = rgl_cur_msec[prune_timer_type] - (int)(-secs * 100000.0f);
}

// Multiplayer event for a make-sound request (see src/game/network_manager.cpp).
struct MPL_event
{
    MPL_event();
    char pad_0[0x228];
};

struct Network_manager
{
    void get_make_mission_object_sound_event(MPL_event &e, int const &a, int const &b, int const &c);
};
extern Network_manager network_manager;

// The server half of the network manager, embedded at +0xf0 (see src/game/server_network.cpp).
struct Server_network
{
    void broadcast_event_to_players_on_map(MPL_event const &event);
};

// Plays the sound at the object's entity position; on a hosting game with sound
// events enabled the request is broadcast to the other players on the map.
void Mission_object::make_sound(bool flag, int sound, int priority)
{
    if (sound >= 0 && entity)
        m_2b0 = -1;
    rglSound_properties props;
    int id = 0;
    props.m_c = priority;
    *(rglVec3 *)&props.m_10 = entity->initial_frame.o;
    props.m_0 = &m_2b0;
    game_sounds.play_sound_no(sound, &props, id);
    if (flag && module_ini_options.m_1b8 && (unsigned)(basic_game.mode - 2) < 2)
    {
        MPL_event e;
        network_manager.get_make_mission_object_sound_event(e, m_00c, sound, priority);
        ((Server_network *)((char *)&network_manager + 0xf0))->broadcast_event_to_players_on_map(e);
    }
}

// Mission_object::start_up(bool const&) (1094B) is not reconstructed: its tail is a
// speculative devirtualisation of rglEntity::change_frame_and_scale(), whose body is
// still declaration-only here (rgl_entity.h), so the call cannot be inlined and the
// function compiles 447B against the target's 1094B.
