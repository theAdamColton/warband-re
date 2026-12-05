// Inline definition of Game::get_terrain_material. It lives in its own header
// so that the WBRE_NO_INLINE_GET_DEFAULT_MATERIAL guard is set before game.h
// parses rglResource_manager: the target's Game TU keeps the
// get_default_material call out of line, while TUs that include
// rgl_resource_manager.h first (where the guard would arrive too late) never
// compile this definition.

#ifndef WBRE_GAME_TERRAIN_MATERIAL_H
#define WBRE_GAME_TERRAIN_MATERIAL_H

#define WBRE_NO_INLINE_GET_DEFAULT_MATERIAL

#include "game.h"

// The terrain material of the given kind; each kind looks its material up
// once and caches the pointer. Unknown kinds get the default material.
inline rglMaterial *Game::get_terrain_material(int type)
{
    if (type == 0)
    {
        static rglMaterial *m = 0;
        if (!m)
            m = rgl_rm.get_material(rglString("map_ocean"));
        return m;
    }
    if (type == 1)
    {
        static rglMaterial *m = 0;
        if (!m)
            m = rgl_rm.get_material(rglString("map_mountain"));
        return m;
    }
    if (type == 3)
    {
        static rglMaterial *m = 0;
        if (!m)
            m = rgl_rm.get_material(rglString("map_plain"));
        return m;
    }
    if (type == 2)
    {
        static rglMaterial *m = 0;
        if (!m)
            m = rgl_rm.get_material(rglString("map_steppe"));
        return m;
    }
    if (type == 4)
    {
        static rglMaterial *m = 0;
        if (!m)
            m = rgl_rm.get_material(rglString("map_snow"));
        return m;
    }
    if (type == 5)
    {
        static rglMaterial *m = 0;
        if (!m)
            m = rgl_rm.get_material(rglString("map_desert"));
        return m;
    }
    if (type == 8)
    {
        static rglMaterial *m = 0;
        if (!m)
            m = rgl_rm.get_material(rglString("map_river"));
        return m;
    }
    if (type == 9)
    {
        static rglMaterial *m = 0;
        if (!m)
            m = rgl_rm.get_material(rglString("map_mountain_forest"));
        return m;
    }
    if (type == 7)
    {
        static rglMaterial *m = 0;
        if (!m)
            m = rgl_rm.get_material(rglString("map_bridge"));
        return m;
    }
    if (type == 0x15)
    {
        static rglMaterial *m = 0;
        if (!m)
            m = rgl_rm.get_material(rglString("map_shore"));
        return m;
    }
    if (type == 0x16)
    {
        static rglMaterial *m = 0;
        if (!m)
            m = rgl_rm.get_material(rglString("map_foam"));
        return m;
    }
    if (type == 0x17)
    {
        static rglMaterial *m = 0;
        if (!m)
            m = rgl_rm.get_material(rglString("map_reverse_foam"));
        return m;
    }
    return rgl_rm.get_default_material();
}

#endif // WBRE_GAME_TERRAIN_MATERIAL_H
