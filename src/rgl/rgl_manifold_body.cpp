#include "rgl_manifold_body.h"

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
