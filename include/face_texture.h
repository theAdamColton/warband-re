// Reconstructed Face_texture: holds an rglString and a pointer member
// deleted in the destructor.

#ifndef WBRE_FACE_TEXTURE_H
#define WBRE_FACE_TEXTURE_H

#include "../src/rgl/rgl_string.h"

class Face_texture
{
  public:
    ~Face_texture()
    {
        if (m_b0)
            delete m_b0;
    }

  private:
    rglString m_0;     // 0x00
    char pad_98[0x18]; // 0x98
    void *m_b0;        // 0xb0
};

#endif
