// rglBody_part: base class for physics body parts (sphere, quad, capsule, etc.).
// Layout pinned by disassembly: entity_id at 0x10, box_min at 0x30, box_max at 0x40.

#ifndef WBRE_RGL_BODY_PART_H
#define WBRE_RGL_BODY_PART_H

#include "../../include/rgl_math.h"
#include "rgl_physics_manager.h"

class rglRender_context;

class rglBody_part
{
  public:
    rglBody_part()
        : field_8(-1), flags(8), entity_id(-1), field_14(100000000), field_18(100000000),
          field_1c(-100000000), field_20(-100000000)
    {
        m_box_min.x = 0.0f;
        m_box_min.y = 0.0f;
        m_box_min.z = 0.0f;
        m_box_max.x = 0.0f;
        m_box_max.y = 0.0f;
        m_box_max.z = 0.0f;
        field_28 = 0;
    }
    virtual ~rglBody_part() {}
    virtual void vf0() {}
    virtual void vf1() {}
    virtual void vf2() {}
    virtual void vf3() {}
    virtual rglBody_part *copy() const
    {
        return 0;
    }
    virtual void display(rglRender_context *ctx) {}
    virtual void scale_body(const rglVec3 &s) {}
    virtual void set_frame(const rglMatrix_frame &frame) {}
    virtual void set_entity_id(int const &id)
    {
        entity_id = id;
    }
    virtual rglVec3 *box_min()
    {
        return &m_box_min;
    }
    virtual rglVec3 *box_max()
    {
        return &m_box_max;
    }
    virtual rglVec3 box_min_();
    virtual rglVec3 box_max_();
    virtual void refresh_min_max()
    {
        m_box_min = box_min_();
        m_box_max = box_max_();
    }
    virtual void set_flags(int const &f, bool const &update)
    {
        flags = f;
        if (!update || rgl_physics_manager.f_30 == 0 || !(f & 0x1b78112))
            return;
        void *e = rgl_physics_manager.find_entity_with_data(this);
        if (e == 0)
            return;
        rgl_physics_manager.set_entity_filter_with_body_flags(e, flags);
    }
    virtual void add_flags(int const &f, bool const &update)
    {
        flags |= f;
        if (!update || rgl_physics_manager.f_30 == 0 || !(f & 0x1b78112))
            return;
        void *e = rgl_physics_manager.find_entity_with_data(this);
        if (e == 0)
            return;
        rgl_physics_manager.set_entity_filter_with_body_flags(e, flags);
    }
    virtual void clear_flags(int const &f, bool const &update)
    {
        flags &= ~f;
        if (!update || rgl_physics_manager.f_30 == 0 || !(f & 0x1b78112))
            return;
        void *e = rgl_physics_manager.find_entity_with_data(this);
        if (e == 0)
            return;
        rgl_physics_manager.set_entity_filter_with_body_flags(e, flags);
    }

    int field_8;       // 0x008
    int flags;         // 0x00c
    int entity_id;     // 0x010
    int field_14;      // 0x014
    int field_18;      // 0x018
    int field_1c;      // 0x01c
    int field_20;      // 0x020
    char pad_24[4];    // 0x024
    void *field_28;    // 0x028
    rglVec3 m_box_min; // 0x030
    rglVec3 m_box_max; // 0x040
};

#endif
