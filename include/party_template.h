// Reconstructed Party_template: an rglString (base class, 0x98 bytes) with a
// second rglString at 0x98 and a pointer at 0x1b0, freed in the destructor.

#ifndef WBRE_PARTY_TEMPLATE_H
#define WBRE_PARTY_TEMPLATE_H

#include "../src/rgl/rgl_string.h"

class Party_template : public rglString
{
  public:
    ~Party_template()
    {
        if (ptr_1b0)
            delete ptr_1b0;
    }

  private:
    rglString string_98;         // 0x98
    char pad_130[0x1b0 - 0x130]; // 0x130
    void *ptr_1b0;               // 0x1b0
};

#endif
