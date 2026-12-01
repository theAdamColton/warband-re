// Mission out-of-line (global) methods. See include/mission.h for the layout.

#include "../../include/mission.h"
#include "../../include/game_keys.h"
#include "../rgl/rgl_entity.h"
#include "../rgl/rgl_scene.h"

// An agent counts as an enemy of a missing one.
bool Mission::is_enemy(const int &a, const int &b) const
{
    if (a < 0 || b < 0)
        return true;
    return agents.chunks[(unsigned)a >> 4][a & 15].is_enemy(agents.chunks[(unsigned)b >> 4][b & 15]);
}

bool Mission::is_friend(const int &a, const int &b) const
{
    if (a < 0 || b < 0)
        return false;
    return agents.chunks[(unsigned)a >> 4][a & 15].is_friend(agents.chunks[(unsigned)b >> 4][b & 15]);
}

// WBRE_WIP _ZN7Mission20store_last_key_pressEv: block layout of the unrolled Game_keys::clicked differs (the flag is set late in the original)
void Mission::store_last_key_press()
{
    if (game_keys.clicked(0))
        last_key_press = 0;
    else if (game_keys.clicked(1))
        last_key_press = 1;
    else if (game_keys.clicked(2))
        last_key_press = 2;
    else if (game_keys.clicked(3))
        last_key_press = 3;
}

// Physics body of the battle scene's terrain/borders (set up by setup_battle_scene).
static void *battle_scene_body;

void Mission::clear_mission_physics()
{
    for (int i = agents.first(); i < agents.num; agents.next(i))
        agents[i].physics_entity = 0;
    if (scene)
    {
        for (std::vector<rglEntity *>::iterator it = scene->m_static_entities.begin();
             it < scene->m_static_entities.end(); ++it)
            if (*it && (*it)->physics_entity)
                (*it)->physics_entity = 0;
    }
    if (battle_scene_body)
        battle_scene_body = 0;
}
