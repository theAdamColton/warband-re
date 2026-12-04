// Map_event campaign-map methods. See include/game.h for the class layout and
// include/map_event.h for the inline RGL object hook.

#include "../../include/game.h"
#include "../../include/basic_game.h"
#include "../../include/map_scene.h"

// Campaign-map quad lookup behind Game::get_quad_at_point; the original helper
// lives in this translation unit but is reconstructed separately.
rglQuad *find_quad_at_point(const rglVec2 &pos);
// Diagnostics.
void rgl_warning(const char *fmt, ...);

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
