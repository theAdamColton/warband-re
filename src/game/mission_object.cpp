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

// Mission_object::start_up(bool const&) (1094B) resolves the prop's ground height and
// re-frames/scales its scene entity. The tail is a speculative devirtualisation of
// rglEntity::change_frame_and_scale() (now inline in rgl_entity.h), and the entity
// lookup is rglScene::get_entity_with_index().
// WBRE_EQUIV _ZN14Mission_object8start_upERKb: identical size clamp, ground-height
// probe, entity lookup and re-frame/scale; the target inlines change_frame_and_scale()
// and get_entity_with_index() into the body while GCC 5.4 keeps change_frame_and_scale()
// as an out-of-line call (the only codegen difference; same stores, calls and branches).
void Mission_object::start_up(bool const &flag)
{
    m_274 = m_270 > 0.0f ? m_270 : 100.0f;
    if (!flag)
        return;
    rglEntity *ent = entity;
    if (!ent)
        return;

    rglVec3 pos;
    pos.x = ent->initial_frame.o.x;
    pos.y = ent->initial_frame.o.y;
    pos.z = ent->initial_frame.o.z + 1.0f;
    float height;
    rglQuad *quad = 0;
    cur_mission->scene->get_ground_height_at(pos, height, quad);
    if (!quad)
        return;
    int index = quad->entity_id;
    if (index < 0)
        return;

    rglEntity *found = cur_mission->scene->get_entity_with_index(index);
    if (found->body_parts.size() && (found->body_parts[0]->flags & 0x40000))
        ent->m_move_on = found;

    m_1c.o.z = 0.1f + height;
    ent->change_frame_and_scale(m_1c, (rglVec3 const &)m_15c);
}
