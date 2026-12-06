#include "rgl_manifold_body.h"

// Defined inline to keep the weak binding, but out of line so the gate compiles
// it without -fkeep-inline-functions (which would inline the vector assignments).
inline void rglManifold_body::operator=(const rglManifold_body &other)
{
    faces = other.faces;
    bm_faces = other.bm_faces;
    flags = other.flags;
    refresh_min_max();
}

void rglManifold_body::skip_reading(rglIO_Stream &stream)
{
    int n;
    stream >> n;
    stream.seek_forward(n * 12);
    int m;
    stream >> m;
    int i = 0;
    while (i < m)
    {
        i++;
        stream.seek_forward(8);
        int index_count;
        stream >> index_count;
        stream.seek_forward(index_count * 4);
    }
}
