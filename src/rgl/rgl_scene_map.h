// rglScene_map: the uniform spatial grid used by rglScene for body parts and
// entities. The layout is pinned by the disassembly: the grid dimensions at
// 0x08/0x0c, the row array at 0x28 and the cell stride 0x50.

#ifndef WBRE_RGL_SCENE_MAP_H
#define WBRE_RGL_SCENE_MAP_H

#include <list>
#include <vector>

#include "rgl_vec.h"

class rglBody_part;

class rglScene_map
{
  public:
    // One grid cell: body parts in the sorted vector, plus the entity bucket.
    struct Cell
    {
        std::vector<rglBody_part *> m_body_parts; // 0x00
        std::list<rglBody_part *> m_bodies;       // 0x18
        std::vector<rglBody_part *> m_at_0x30;    // 0x30
        void *m_at_0x48;                          // 0x48
    };

    // Chunk pool shared with rglList: page arrays plus the free-list head.
    struct Pool
    {
        std::list<void *> pages; // 0x00
        int page_size;           // 0x18
        void *free;              // 0x20

        void clear()
        {
            for (std::list<void *>::iterator it = pages.begin(); it != pages.end(); ++it)
            {
                delete[] static_cast<char *>(*it);
            }
            pages.clear();
            free = 0;
        }

        ~Pool()
        {
            for (std::list<void *>::iterator it = pages.begin(); it != pages.end(); ++it)
            {
                delete[] static_cast<char *>(*it);
            }
            pages.clear();
        }
    };

    ~rglScene_map()
    {
        for (int i = 0; i < m_grid_width; ++i)
        {
            delete[] m_rows[i];
        }
        delete[] m_rows;

        m_pool30.clear();
        m_pool58.clear();
        if (m_at_0x80 != 0)
        {
            delete static_cast<char *>(m_at_0x80);
        }
    }

  private:
    int m_width;         // 0x00
    int m_height;        // 0x04
    int m_grid_width;    // 0x08
    int m_grid_height;   // 0x0c
    rglVec2 m_min;       // 0x10
    rglVec2 m_max;       // 0x18
    rglVec2 m_cell_size; // 0x20
    Cell **m_rows;       // 0x28
    Pool m_pool30;       // 0x30
    Pool m_pool58;       // 0x58
    void *m_at_0x80;     // 0x80
};

#endif
