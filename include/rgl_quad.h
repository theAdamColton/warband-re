// rglQuad: a ground/navigation quad (physics body part). The vtable layout is
// pinned by the disassembly: D1 at slot 2, D0 at slot 3, write at slot 7, and
// the virtual calls in skip_reading hit slots 17 and 28.

#ifndef WBRE_RGL_QUAD_H
#define WBRE_RGL_QUAD_H

#include "../src/rgl/rgl_io.h"
#include "rgl_math.h"

class rglQuad
{
  public:
    virtual void vf_0();
    virtual void vf_1();
    virtual ~rglQuad() {}
    virtual int body_type() const
    {
        return 2;
    }
    virtual char *type_name()
    {
        return "face";
    }
    virtual void vf_6();
    virtual void write(rglIO_Stream &stream) const
    {
        stream << vertex_count;
        for (int i = 0; i < vertex_count; i++)
            stream << vertices[i];
        stream << flags;
    }
    virtual void vf_8();
    virtual void vf_9();
    virtual void vf_10();
    virtual void vf_11();
    virtual void vf_12();
    virtual void vf_13();
    virtual void vf_14();
    virtual void vf_15();
    virtual void vf_16();
    virtual void vf_17(int &x);
    virtual void vf_18();
    virtual void vf_19();
    virtual void vf_20();
    virtual void vf_21();
    virtual void vf_22();
    virtual void vf_23();
    virtual void vf_24();
    virtual void vf_25();
    virtual void vf_26();
    virtual void vf_27();
    virtual void vf_28(int n);
    virtual void read(rglIO_Stream &stream);

    void skip_reading(rglIO_Stream &stream);

    int id;        // 0x08
    int flags;     // 0x0c
    int entity_no; // 0x10 index of the scene entity the quad belongs to (-1: terrain)
    char pad_14[0x90 - 0x14];
    rglVec3 vertices[9]; // 0x90
    int vertex_count;    // 0x120
};

#endif
