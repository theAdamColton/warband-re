// Reconstructed rglTexture: a GPU texture resource. It inherits the vtable
// slot and the resource name (m_name at 0x08) from rglResource; the rest of
// the layout is pinned to the disassembly. The destructor runs _delete_Imp()
// and then destroys the inherited name.

#ifndef WBRE_RGL_TEXTURE_H
#define WBRE_RGL_TEXTURE_H

#include "rgl_resource.h"

class rglTexture : public rglResource
{
    friend class rglShadowmap;
    friend class rglResource_manager;
    friend class Tableau_manager;
    friend class rglRenderer;
    friend class rglEntity;
    friend class rglRender_context;
    friend struct rglRender_postFX_Node;

  public:
    virtual ~rglTexture()
    {
        _delete_Imp();
    }
    virtual int resource_type()
    {
        return 2;
    }

    unsigned int get_cube_handle();
    unsigned int get_depth_stencil_handle();
    unsigned int get_top_surface();
    unsigned int get_cur_handle0();
    unsigned int get_cur_handle(float t);
    void add_to_load_queue();
    int init(int type, rglString const &name);
    int init_Imp(int type, rglString const &name);
    int restore();
    void restore_Imp();
    void is_ondemand_texture_calc();
    void delete_full();
    int _delete();
    int _delete_Imp();
    void update(rglTexture const *other, int type, rglString const &name);

    // Any of the animation flag bits (0x0f000000) is set.
    bool is_animated() const
    {
        return (m_flags & 0xf000000) != 0;
    }

  private:
    unsigned char m_loaded;       // 0xac
    char pad2_[0x03];             // 0xad
    int m_at_0xb0;                // 0xb0
    unsigned int m_level;         // 0xb4
    unsigned int m_flags;         // 0xb8
    int m_num_handles;            // 0xbc
    int m_at_0xc0;                // 0xc0
    int m_at_0xc4;                // 0xc4
    int m_at_0xc8;                // 0xc8
    int m_at_0xcc;                // 0xcc
    int m_at_0xd0;                // 0xd0
    int m_at_0xd4;                // 0xd4
    int *m_handles;               // 0xd8
    unsigned int m_depth_stencil; // 0xe0
    unsigned int m_surface;       // 0xe4
    unsigned int m_cube;          // 0xe8
    int m_at_0xec;                // 0xec
    char m_at_0xf0;               // 0xf0
    unsigned int m_type;          // 0xf4
    unsigned int m_cur_handle;    // 0xf8
    char pad5_[0x04];             // 0xfc
    unsigned long m_0x100;        // 0x100
    unsigned int m_at_0x108;      // 0x108 depth/stencil renderbuffer
    int m_0x10c;                  // 0x10c
    int m_at_0x110;               // 0x110
};

#endif
