// rglQuad: a ground/navigation quad. Only the members read by the
// reconstructed code are laid out.

#ifndef WBRE_RGL_QUAD_H
#define WBRE_RGL_QUAD_H

class rglQuad
{
  public:
    virtual ~rglQuad() = default;
    virtual int body_type() const
    {
        return 2;
    }
    virtual char *type_name()
    {
        return "face";
    }

    int id;        // 0x08
    char pad_c[4]; // 0x0c
    int entity_no; // 0x10 index of the scene entity the quad belongs to (-1: terrain)
};

#endif
