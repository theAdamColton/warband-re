// Free functions: postFX selection helpers.

#include "../rgl/rgl_postfx_params.h"
#include "../rgl/rgl_renderer.h"
#include "../rgl/rgl_string.h"

extern int num_game_postfx_params;
extern rglPostFX_params *game_postfx_params;
extern int rgl_auto_reset_postfx;
extern rglRenderer rgl_renderer;

rglString get_final_node_name(bool first, int n, bool last)
{
    rglString name("postFX_final_");
    name.append(first ? '1' : '0');
    name.append('_');
    name.append((char)(n + 0x30));
    name.append('_');
    char c;
    if (n != 0 && last)
        c = '1';
    else
        c = '0';
    name.append(c);
    return name;
}

void change_selected_postfx(const rglPostFX_params *params);

bool change_selected_postfx(const rglString &name)
{
    rglPostFX_params *selected = 0;
    int i = 0;
    while (i < num_game_postfx_params && !selected)
    {
        if (game_postfx_params[i].m_name.same_as(name))
            selected = &game_postfx_params[i];
        ++i;
    }
    if (!selected)
        selected = game_postfx_params;
    change_selected_postfx(selected);
    if (rgl_auto_reset_postfx)
        rgl_renderer.reset_postfx_editor_vector(true);
    return true;
}