#include "rgl_composite_body.h"

#include "rgl_io.h"
#include "rgl_capsule.h"
#include "rgl_manifold_body.h"
#include "../../include/rgl_quad.h"
#include "rgl_sphere.h"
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

void rglComposite_body::read(rglIO_Stream &stream)
{
    rglString type;
    stream >> part_count_;
    parts_ = new rglBody_part *[part_count_];
    for (int i = 0; i < part_count_; ++i)
    {
        stream >> type;
        if (type == "sphere")
            parts_[i] = new rglSphere;
        else if (type == "capsule")
            parts_[i] = new rglCapsule;
        else if (type == "face")
            parts_[i] = new rglQuad;
        else if (type == "manifold")
            parts_[i] = new rglManifold_body;
        else
            rgl_error("unrecognized body  %s \n", type.char_p());
        parts_[i]->read(stream);
        parts_[i]->field_28 = this;
    }
    refresh_min_max();
}
