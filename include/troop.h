// Troop: a troop definition with name, id, and associated text entries.
// The rglString at offset 0x08 is destroyed via tail call in the destructor.

#ifndef WBRE_TROOP_H
#define WBRE_TROOP_H

#include "../src/rgl/rgl_string.h"

class Troop
{
  public:
    ~Troop()
    {
        if (f_1058)
            ::operator delete(f_1058);
    }

    const rglString *get_plural_name() const;

  private:
    char pad_0[8];
    rglString f_08;
    rglString f_a0;
    rglString f_138;
    rglString f_1d0;
    char pad_268[0x680 - 0x268];
    rglString f_680[16];
    char pad_1000[0x1058 - 0x1000];
    void *f_1058;
};

#endif
