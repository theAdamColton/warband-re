#include "rgl_io.h"
#include "rgl_sphere.h"

void rglSphere::skip_reading(rglIO_Stream &stream)
{
    stream.seek_forward(20);
}
