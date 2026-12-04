// Campaign-map terrain data: one face per map quad, carrying its terrain
// type (7 water, 10..13 forest).

#ifndef WBRE_MAP_SCENE_H
#define WBRE_MAP_SCENE_H

struct Map_face
{
    char pad_0[0x24];
    int terrain_type; // 0x24
    char pad_28[0x90 - 0x28];
};
struct Map_mesh
{
    char pad_0[0x18];
    Map_face *faces; // 0x18
};
struct Map_scene
{
    char pad_0[0x130];
    Map_mesh *mesh; // 0x130
};

#endif // WBRE_MAP_SCENE_H
