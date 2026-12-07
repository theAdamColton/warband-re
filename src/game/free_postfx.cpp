// Free functions: postFX selection helpers.

#include <math.h>
#include <string.h>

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

// Compares two parameter sets: the "close enough" floats use a tolerance, three
// floats and the name must be bitwise identical. Kept out of line so the
// caller's call site matches the target (which calls the static original).
bool postfx_params_differ(const rglPostFX_params *a, const rglPostFX_params *b)
    __attribute__((noinline, noclone));

bool postfx_params_differ(const rglPostFX_params *a, const rglPostFX_params *b)
{
    if (fabsf(a->m_a0 - b->m_a0) < 0.01f && fabsf(a->m_a4 - b->m_a4) < 0.01f &&
        fabsf(a->m_a8 - b->m_a8) < 0.01f && fabsf(a->m_b0 - b->m_b0) < 0.01f &&
        fabsf(a->m_b4 - b->m_b4) < 0.01f && fabsf(a->m_b8 - b->m_b8) < 0.01f &&
        fabsf(a->m_c0 - b->m_c0) < 0.01f && fabsf(a->m_c4 - b->m_c4) < 0.01f &&
        fabsf(a->m_c8 - b->m_c8) < 0.01f && a->m_ac == b->m_ac && a->m_bc == b->m_bc && a->m_cc == b->m_cc)
        return !a->m_name.same_as(b->m_name);
    return true;
}

// The 12 floats at 0xa0 are copied as three 4-float groups.
struct postfx_floats4
{
    float v[4];
};

bool change_selected_postfx(const rglPostFX_params *params)
{
    if (rgl_selected_postfx_params.m_98 == params->m_98)
    {
        if (rgl_selected_postfx_params.m_9c == params->m_9c)
        {
            if (!postfx_params_differ(&rgl_selected_postfx_params, params))
                return false;
        }
    }

    rgl_selected_postfx_params.m_name = params->m_name;
    rgl_selected_postfx_params.m_98 = params->m_98;
    rgl_selected_postfx_params.m_9c = params->m_9c;
    postfx_floats4 *dst = (postfx_floats4 *)&rgl_selected_postfx_params.m_a0;
    const postfx_floats4 *src = (const postfx_floats4 *)&params->m_a0;
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    rgl_renderer.restore_hardcoded_fxs();
    return true;
}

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