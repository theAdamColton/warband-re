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
    virtual ~rglBody_part() {}
    virtual void vf0() {}
    virtual void vf1() {}
    virtual void vf2() {}
    virtual void vf3() {}
    virtual void vf4() {}
    virtual void display(rglRender_context *ctx) {}
    virtual void vf5() {}
    virtual void vf6() {}
    virtual void set_entity_id(int const &id)
    {
        entity_id = id;
    }
    virtual void vf7() {}
    virtual void vf8() {}
    virtual rglVec3 get_box_min_value() const;
    virtual rglVec3 get_box_max_value() const;
    virtual rglVec3 *box_min()
    {
        return &box_min_;
    }
    virtual rglVec3 *box_max()
    {
        return &box_max_;
    }
    virtual void refresh_min_max()
    {
        box_min_ = get_box_min_value();
        box_max_ = get_box_max_value();
    }

    void clear_flags(int const &f, bool const &update)
    {
        flags &= ~f;
        if (!update || rgl_physics_manager.f_30 == 0 || !(f & 0x1b78112))
            return;
        void *e = rgl_physics_manager.find_entity_with_data(this);
        if (e == 0)
            return;
        rgl_physics_manager.set_entity_filter_with_body_flags(e, flags);
    }

    void set_flags(int const &f, bool const &update)
    {
        flags = f;
        if (!update || rgl_physics_manager.f_30 == 0 || !(f & 0x1b78112))
            return;
        void *e = rgl_physics_manager.find_entity_with_data(this);
        if (e == 0)
            return;
        rgl_physics_manager.set_entity_filter_with_body_flags(e, flags);
    }

    void add_flags(int const &f, bool const &update)
    {
        flags |= f;
        if (!update || rgl_physics_manager.f_30 == 0 || !(f & 0x1b78112))
            return;
        void *e = rgl_physics_manager.find_entity_with_data(this);
        if (e == 0)
            return;
        rgl_physics_manager.set_entity_filter_with_body_flags(e, flags);
    }

    rglBody_part *copy() const
    {
        return 0;
    }
    void scale_body(const rglVec3 &s) {}
    void set_frame(const rglMatrix_frame &frame) {}

    char pad_8[4]; // 0x008
    int flags;     // 0x00c
    int entity_id; // 0x010
    char pad_14[0x30 - 0x14];
    rglVec3 box_min_; // 0x030
    rglVec3 box_max_; // 0x040
};

#endif
