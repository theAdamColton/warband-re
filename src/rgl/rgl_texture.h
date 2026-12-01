// Reconstructed rglTexture: a GPU texture resource. The leading qword is the
// (polymorphic) vtable slot and the second member is the resource name. Only the
// non-destructor member functions are reconstructed, so the vtable slot is kept
// as a pad and the member layout is pinned to the disassembly.

#ifndef WBRE_RGL_TEXTURE_H
#define WBRE_RGL_TEXTURE_H

#include "rgl_string.h"

class rglTexture
{
  public:
    int resource_type()
    {
        return 2;
    }

    unsigned int get_cube_handle();
    unsigned int get_depth_stencil_handle();
    unsigned int get_top_surface();
    unsigned int get_cur_handle0();
    void is_ondemand_texture_calc();
    void delete_full();

  private:
    char pad0_[0x08];             // 0x00 vtable slot
    rglString m_name;             // 0x08
    char pad1_[0x74];             // 0x38
    unsigned char m_loaded;       // 0xac
    char pad2_[0x07];             // 0xad
    unsigned int m_level;         // 0xb4
    unsigned int m_flags;         // 0xb8
    int m_num_handles;            // 0xbc
    char pad3_[0x18];             // 0xc0
    int *m_handles;               // 0xd8
    unsigned int m_depth_stencil; // 0xe0
    unsigned int m_surface;       // 0xe4
    unsigned int m_cube;          // 0xe8
    char pad4_[0x08];             // 0xec
    int m_type;                   // 0xf4
    unsigned int m_cur_handle;    // 0xf8
};

#endif
