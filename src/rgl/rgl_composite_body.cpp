#include "rgl_composite_body.h"

#include "rgl_io.h"
#include "rgl_manifold_body.h"
#include "rgl_string.h"

void rglComposite_body::skip_reading(rglIO_Stream &stream)
{
    rglString type;
    int count;
    stream >> count;
    for (int i = 0; i < count; ++i)
    {
        stream >> type;
        if (type == "sphere")
        {
            stream.seek_forward(20);
        }
        else if (type == "capsule")
        {
            stream.seek_forward(32);
        }
        else if (type == "face")
        {
            int n;
            stream >> n;
            stream.seek_forward(n * 12 + 4);
        }
        else if (type == "manifold")
        {
            rglManifold_body::skip_reading(stream);
        }
        else
        {
            rgl_error("unrecognized body  %s \n", type.char_p());
        }
    }
}
