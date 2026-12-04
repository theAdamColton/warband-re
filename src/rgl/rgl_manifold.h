// rglManifold: a polygon mesh used for path-finding and collision.

#ifndef WBRE_RGL_MANIFOLD_H
#define WBRE_RGL_MANIFOLD_H

#include <vector>

struct rglManifold_vertex
{
    float x;
    float y;
    float z;
};

struct rglManifold_face
{
    char pad_0x00[0x48];
    int f_48;
    int f_4c;
    int f_50;
    char pad_0x54[0x90 - 0x54];
};

class rglManifold
{
  public:
    bool regions_are_same(const int &i1, const int &i2, const bool &b);

    std::vector<rglManifold_vertex> vertices;
    std::vector<rglManifold_face> faces;
};

#endif
