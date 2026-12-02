// Reconstructed Ground_paint_layer: holds an rglString and a char* member
// freed with delete[] in the destructor.

#ifndef WBRE_GROUND_PAINT_LAYER_H
#define WBRE_GROUND_PAINT_LAYER_H

#include "../src/rgl/rgl_string.h"

class Ground_paint_layer
{
  public:
    ~Ground_paint_layer()
    {
        delete[] m_a0;
    }

  private:
    rglString m_0;  // 0x00
    char pad_98[8]; // 0x98
    char *m_a0;     // 0xa0
};

#endif
