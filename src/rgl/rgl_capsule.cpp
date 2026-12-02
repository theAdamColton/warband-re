#include "rgl_io.h"
#include "rgl_capsule.h"

void rglCapsule::skip_reading(rglIO_Stream &stream)
{
    stream.seek_forward(32);
}
