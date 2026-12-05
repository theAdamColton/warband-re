// Map_event campaign-map methods. See include/game.h for the class layout and
// include/map_event.h for the inline RGL object hook.

#include "../../include/game.h"
#include "../../include/basic_game.h"
#include "../../include/map_scene.h"
#include "../../include/rgl_sound_manager.h"

// Campaign-map quad lookup behind Game::get_quad_at_point; the original helper
// lives in this translation unit but is reconstructed separately.
rglQuad *find_quad_at_point(const rglVec2 &pos);
// Diagnostics.
void rgl_warning(const char *fmt, ...);

// The strategic entity rendered for an event. Its last virtual (slot 0xd8)
// sets the packed colour on every mesh of the entity.
class Map_event_entity : public rglEntity
{
  public:
    virtual void set_factor_for_all_meshes(unsigned int const &factor);
};

void Map_event::start_up()
{
    start_quad = find_quad_at_point(*(const rglVec2 *)&f_b0);
    f_c8 = start_quad->world_vertices[0].z -
           ((f_b0 - start_quad->world_vertices[0].x) * start_quad->vertices[4].x +
            (f_b4 - start_quad->world_vertices[0].y) * start_quad->vertices[4].y) /
               start_quad->vertices[4].z;
    f_100 = rgl_cur_msec[f_f8];
    f_108 = 0.1f;
    f_d0 = -10000.0f;
    f_10c = 0;
    f_128 = -1;
    if (f14 == 2)
    {
        unsigned int type = basic_game.map_scene->mesh->faces[start_quad->field_8].terrain_type;
        if ((type & 7) != 0 && type != 7)
            rgl_warning("Ship position not in water");
        quad = cur_game->get_quad_at_point(pos, start_quad);
        type = basic_game.map_scene->mesh->faces[quad->field_8].terrain_type;
        if (((type & 7) - 2) > 4 && type != 7)
            rgl_warning("Ship land position not on land");
    }
}

// WBRE_EQUIV _ZN9Map_event4tickEf: logic and branches match; GCC materialises the default packed colour and the alpha clamp through different registers/stack slots (16 bytes longer).
void Map_event::tick(float)
{
    if (f_f0 == cur_game->main_party || f_f4 == cur_game->main_party)
    {
        f_e8->f_170 = 0;
        return;
    }
    if (f14 == 1)
    {
        if (f_d0 > 0.5f && !cur_game->field_755)
        {
            float elapsed = (float)(long)(rgl_cur_msec[f_118] - f_120) / 100000.0f;
            if (elapsed > 10.5f)
            {
                rglSound_properties props(*(rglVec3 *)((char *)f_e8 + 0x98));
                props.m_0 = &f_128;
                game_sounds.play_sound_code(99, &props, 0);
                f_120 = rgl_cur_msec[f_118];
            }
        }
        if (f_d0 < 0.05f && f_128 != -1 && (float)(long)(rgl_cur_msec[f_118] - f_120) / 100000.0f < 10.0f)
            rgl_sound_manager.stop_sound(f_128);
        if ((float)(long)(rgl_cur_msec[f_f8] - f_100) / 100000.0f > f_108)
        {
            unsigned long now = rgl_cur_msec[f_f8];
            f_100 = now;
            f_108 = (float)(vc_rand() % 15817) / 15817.0f * 0.36f + 0.36f;
            simulate_battle();
        }
    }
    if (f_e8)
    {
        unsigned int color;
        unsigned int alpha = (unsigned int)(f_d0 * 256.0f);
        if (alpha > 0xfe)
            color = 0xffffffff;
        else
            color = (alpha << 24) | 0xffffff;
        f_e8->f_170 = f_d0 > 0.01f;
        f_e8->set_factor_for_all_meshes(color);
    }
}
