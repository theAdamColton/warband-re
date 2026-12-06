// Agent sound helpers (eye height, sounds made by the agent).

#include "../../include/agent.h"
#include "../../include/basic_game.h"
#include "../../include/game_sounds.h"
#include "../../include/item.h"
#include "../../include/face_generator.h"
#include "../../include/mission.h"
#include "../../include/mission_template.h"
#include "../../include/rgl_random.h"

// The multiplayer player slots Agent::play_sound broadcasts to: the pool of
// 0x103c8-byte records the game keeps at a fixed address (the same layout
// include/network_player.h describes, kept local here so this file's MPL_event
// stays the one mission.h declares).
class Network_player
{
  public:
    int status;                      // 0x0000 2: active
    char pad_4[0xf384 - 0x4];        // 0x0004
    int agent_no;                    // 0xf384 agent assigned to the player (-1 none)
    char pad_f388[0xf398 - 0xf388];  // 0xf388
    int agent_created;               // 0xf398 1: the agent has been created
    char pad_f39c[0xf4e8 - 0xf39c];  // 0xf39c
    rglVec3 last_position;           // 0xf4e8 last position the player reported
    char pad_f4f8[0x103c8 - 0xf4f8]; // 0xf4f8

    void add_event_to_send(MPL_event const &event);
};

// Eye height: 1.5 m scaled; a riding human adds most of the mount's height.
float Agent::get_eye_height() const
{
    if (type == 0)
    {
        if (cur_mission->agents.is_valid(horse_agent_no))
            return height_scale * 1.5f + cur_mission->agents[horse_agent_no].height_scale * 0.9f;
        return height_scale * 1.5f;
    }
    return height_scale * 1.5f;
}

// Plays sound at our mouth, with the pitch randomly varied by up to
// pitch_variation (up or down).
// WBRE_EQUIV _ZN5Agent10make_soundERKbRKiS3_RKf: xmm register choice for the pitch variation/1.0 and placement of the cold pitch-down block after __stack_chk_fail differ; 366 vs 372 bytes
void Agent::make_sound(const bool &flag, const int &sound, const int &priority, const float &pitch_variation)
{
    if (input)
    {
        float pitch = 1.0f;
        if (pitch_variation > 0.001f)
        {
            float r = ((float)(vc_rand() % 15817) / 15817.0f - 0.5f) * 2.0f * pitch_variation;
            if (r > 0.001f)
                pitch = 1.0f + r;
            else if (r < -0.001f)
                pitch = 1.0f / (1.0f - r);
        }
        rglVec3 pos = input->frame.o;
        pos.z += get_eye_height() - 0.3f;
        bool positional = true;
        play_sound(flag, 0, positional, sound, priority, pos, pitch);
    }
}

// Splash when wading: shallower water gives a higher pitch, plus up to 0.1
// of random variation.
void Agent::make_splash_sound(float depth)
{
    float f = (1.2f - depth) * 0.3f;
    float pitch;
    if (f < 0.0f)
        pitch = 0.95f;
    else if (f >= 0.5f)
        pitch = 1.45f;
    else
        pitch = f + 0.95f;
    rglSound_properties props(input->frame.o);
    props.m_20 = (float)(vc_rand() % 15817) / 15817.0f * 0.1f + pitch;
    int id = 0;
    game_sounds.play_sound_code(17, &props, id);
}

// Step/landing sound sample of the given kind (0-1 steps, 2 jump, 3 land,
// 4 horse snort...) for the agent's footing; humans in water splash, horses
// pick a sound by gait. Played non-positional with a random pitch of 0.8-1.2.
// WBRE_EQUIV _ZN5Agent18setup_sound_sampleERKiRKb: scheduling and register choice (rax/rdx) for the input->frame.o and &pitch call arguments differ
void Agent::setup_sound_sample(const int &kind, const bool &flag)
{
    if (cur_mission->no_agent_sounds)
        return;
    int sound = -1;
    if (type == 0)
    {
        switch (kind)
        {
        case 0:
        case 1:
            if (position.z < cur_mission->water_level)
                sound = 17;
            else
                sound = (cur_game->sites[cur_mission->scene_no].flags & 1) == 0 ? 15 : 16;
            break;
        case 3:
            sound = 14;
            break;
        }
    }
    else if (kind == 4)
        sound = 97;
    else if (position.z > cur_mission->water_level)
    {
        if ((gait_flags & 5) == 0)
        {
            if (kind == 0 || kind == 2)
                sound = 103;
        }
        else if ((gait_flags & 7) == 3)
        {
            if (kind == 0 || kind == 2)
                sound = 104;
        }
        else if ((gait_flags & 7) == 4)
        {
            if (kind == 0)
                sound = 105;
        }
        else if ((gait_flags & 7) == 5)
        {
            if (kind == 0)
                sound = 106;
        }
    }
    else if (kind == 2 || kind == 3)
        sound = 17;
    if (sound != -1 && (item.item_id < 0 || !(item_kinds[item.item_id].properties & 0x40000000000000ULL)))
    {
        bool positional = false;
        float pitch = (float)(vc_rand() % 15817) / 15817.0f * 0.4f + 0.8f;
        play_sound(flag, 0, positional, sound, sound, input->frame.o, pitch);
    }
}

// Voice sound on channel 1 (or 2 for alt_channel), cutting off whatever that
// voice channel was playing. Male humans other than the local player get a
// fixed per-agent pitch of up to +-15%.
// WBRE_EQUIV _ZN5Agent16make_voice_soundERKbRKib: block layout of the non-alt male-human check differs (skin_no test placed out of line); 524 vs 515 bytes
void Agent::make_voice_sound(const bool &flag, const int &sound, bool alt_channel)
{
    if (sound == -1 || !input)
        return;
    if (!alt_channel)
    {
        if (voice_channel_a >= 0)
            voice_channel_a = -1;
    }
    else
    {
        if (voice_channel_b >= 0)
            voice_channel_b = -1;
    }
    float pitch = 1.0f;
    if (type == 0 && skin_no == 0)
    {
        if (basic_game.mode != 0 || no != cur_mission->player_agent_no)
        {
            int seed = (no * 3 + 87 + troop_no * 17 + field_978 * 83) * 1791 % 6977 * 1311 % 871;
            float r = ((float)seed / 871.0f - 0.5f) * 0.3f;
            if (r > 0.001f)
                pitch = r + 1.0f;
            else if (r < -0.001f)
                pitch = 1.0f / (1.0f - r);
        }
    }
    bool positional = true;
    play_sound(flag, alt_channel ? 2 : 1, positional, sound, sound, input->frame.o, pitch);
}

// Switch to ai_state 12 (cheering) when the template allows it, the battle has
// started, and some hostile team has a positive count in team_counts.
void Agent::check_cheer()
{
    if ((mission_templates[cur_mission->mission_template_no].flags & 2) && cur_mission->battle_started)
    {
        for (int i = 0; i < 8; i++)
        {
            if (cur_mission->team_relations[team][i] == -1 &&
                (cur_mission->team_counts[i].count_1 > 0 || cur_mission->team_counts[i].count_0 > 0))
            {
                ai_state = 12;
                ai_substate = 0;
                return;
            }
        }
    }
}

// Play the agent's skin-specific sound for the given voice type, if any.
void Agent::make_voice(const bool &flag, const int &voice)
{
    if (skin_no < face_gen.num_skins)
    {
        int sound = face_gen.skins[skin_no].voices[voice];
        if (sound >= 0)
            make_voice_sound(flag, sound, false);
    }
}

// FMOD channel callback for agent voices (the channel's user data is the
// agent number): forgets the channel when its sound ends.
// WBRE_EQUIV _ZN5Agent14voice_callbackEP12FMOD_CHANNEL25FMOD_CHANNEL_CALLBACKTYPEPvS3_: register allocation differs
FMOD_RESULT Agent::voice_callback(FMOD_CHANNEL *channel, FMOD_CHANNEL_CALLBACKTYPE type, void *ud1, void *ud2)
{
    void *user_data;
    ((FMOD::Channel *)channel)->getUserData(&user_data);
    int agent_no = (int)(long)user_data;
    if (cur_mission && agent_no >= 0 && agent_no < cur_mission->agents.num_allocated)
    {
        Agent &agent = cur_mission->agents[agent_no];
        if (agent.valid)
        {
            int index;
            ((FMOD::Channel *)channel)->getIndex(&index);
            if (agent.voice_channel_a == index && type == 0)
                agent.voice_channel_a = -1;
            if (agent.voice_channel_b == index && type == 0)
                agent.voice_channel_b = -1;
        }
    }
    return 0;
}

// Plays a sound at pos: the local sound first (by code, or by id on the sound
// channels), then, in a hosted multiplayer session, one event per active
// player whose own agent is usable, filtered by how far the sound carries.
// WBRE_EQUIV _ZN5Agent10play_soundERKbiS1_RKiS3_RK7rglVec3RKf: same guards, sound calls, per-player loop, distance tiering and event dispatch; the target keeps the properties/event in one stack slot addressed as ev+8/ev+0x10 in the writer calls while ours passes the event itself, and GCC differs in register allocation, block order and the props/event slot reuse (codegen + that one address form)
void Agent::play_sound(const bool &flag, int channel, const bool &positional, const int &sound,
                       const int &priority, const rglVec3 &pos, const float &pitch)
{
    // The local player's own sounds go out as voice events carrying the
    // priority instead of the sound code.
    int id = sound;
    bool by_priority = false;
    if (positional && no == cur_mission->player_agent_no)
    {
        id = priority;
        by_priority = true;
    }
    if (id >= 0)
    {
        rglSound_properties props;
        props.m_8 = -1;
        props.m_c = by_priority ? 1 : 0;
        *reinterpret_cast<rglVec3 *>(&props.m_10) = pos;
        props.m_20 = pitch;
        props.m_24 = 0;
        if (channel > 0)
        {
            props.m_0 = channel == 1 ? &voice_channel_a : &voice_channel_b;
            int faction = 0;
            if (troop_no >= 0 && troop_no < cur_game->field_141b0)
                faction = cur_game->troop_kinds[troop_no].f_284;
            game_sounds.play_sound_no(id, &props, faction);
        }
        else
        {
            props.m_0 = 0;
            int zero = 0;
            game_sounds.play_sound_code(id, &props, zero);
        }
    }
    if (!flag || (unsigned)(basic_game.mode - 2) >= 2u)
        return;

    // How far the sound carries: the per-sound radius, defaulting to 30 m.
    float radius = 30.0f;
    if (sound <= 0x81)
        radius = game_sounds.m_floats[sound];
    int code = id;
    if (channel <= 0)
        code = game_sounds.sound_array[code];
    // Entries flagged to reach everyone are sent regardless of distance.
    bool to_everyone = (game_sounds.m_8[code].m_98 >> 20) & 1;

    Network_player *end = (Network_player *)0x40f30c8;
    for (Network_player *p = (Network_player *)0x3128340; p != end; ++p)
    {
        if (p->status != 2 || p->agent_created != 1)
            continue;
        // The player's own agent, when it is alive; its position is where the
        // player hears from, otherwise the last position the player reported.
        int owner = -1;
        rglVec3 from;
        if (!cur_mission->agents.is_valid(p->agent_no) || cur_mission->agents[p->agent_no].status != 1)
            from = p->last_position;
        else
        {
            owner = p->agent_no;
            from = cur_mission->agents[p->agent_no].position;
        }
        float dx = pos.x - from.x;
        float dy = pos.y - from.y;
        float dz = pos.z - from.z;
        float dist_sq = dz * dz + (dy * dy + dx * dx);
        if (to_everyone || radius * radius >= dist_sq)
        {
            // A player's own agent's sounds go out by priority.
            by_priority = false;
            if (positional && owner == no)
            {
                by_priority = true;
                id = priority;
            }
            else
                id = sound;
            if (id < 0)
                continue;
            MPL_event event;
            // How loud the sound reaches this player: full, quartered, or none.
            int level;
            if (to_everyone)
                level = 0;
            else if (by_priority || radius * radius * 0.25f > dist_sq)
                level = 2;
            else
                level = 4;
            int priority_flag = by_priority;
            if (channel == 1)
                network_manager.get_make_voice_event(event, no, id, priority_flag, pos, pitch, level);
            else if (channel == 2)
                network_manager.get_make_module_sound_event(event, no, id, priority_flag, pos, pitch, level);
            else
                network_manager.get_make_sound_event(event, id, priority_flag, pos, pitch, level);
            p->add_event_to_send(event);
        }
    }
}
