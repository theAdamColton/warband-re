// Reconstructed Vertex_map_rec_group: holds an rglString and a pointer member
// deleted in the destructor.

#ifndef WBRE_VERTEX_MAP_REC_GROUP_H
#define WBRE_VERTEX_MAP_REC_GROUP_H

#include "../src/rgl/rgl_string.h"

class Vertex_map_rec_group
{
  public:
    ~Vertex_map_rec_group()
    {
        if (m_98)
            delete m_98;
    }

  private:
    rglString m_0; // 0x00
    void *m_98;    // 0x98
};

#endif
