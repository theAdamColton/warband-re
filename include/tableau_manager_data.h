// Reconstructed tableau record array: Tableau_manager holds a pointer to an
// array of fixed-size records, each describing one tableau entry's image rect.

#ifndef WBRE_TABLEAU_MANAGER_DATA_H
#define WBRE_TABLEAU_MANAGER_DATA_H

#include "../src/rgl/rgl_vec.h"

class Tableau_manager_data
{
  public:
    char pad_0[0xb0];          // 0x00
    rglVec2 mesh_a;            // 0xb0
    rglVec2 mesh_b;            // 0xb8
    char pad_c0[0x188 - 0xc0]; // 0xc0
};

class Tableau_manager_data_root
{
  public:
    Tableau_manager_data *data; // 0x00
};

extern Tableau_manager_data_root tableau_manager;

#endif
