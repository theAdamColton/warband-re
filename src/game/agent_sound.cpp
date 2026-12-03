// Agent sound helpers (eye height, sounds made by the agent).

#include "../../include/agent.h"
#include "../../include/mission.h"
#include "../../include/rgl_random.h"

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
