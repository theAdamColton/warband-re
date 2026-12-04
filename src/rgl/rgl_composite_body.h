// rglComposite_body: a composite physics body part.

#ifndef WBRE_RGL_COMPOSITE_BODY_H
#define WBRE_RGL_COMPOSITE_BODY_H

#include "rgl_body_part.h"

class rglIO_Stream;

class rglComposite_body : public rglBody_part
{
  public:
    virtual ~rglComposite_body()
    {
        for (int i = 0; i < part_count_; ++i)
        {
            if (parts_[i])
            {
                delete parts_[i];
            }
        }
        delete[] parts_;
    }
    virtual int body_type() const
    {
        return 3;
    }
    virtual char *type_name()
    {
        return "composite_body";
    }
    // WBRE_WIP _ZNK17rglComposite_body4copyEv: identical instructions; GCC schedule/register allocation (r13/r14 swap, loop increment placement) differs [demoted seed=0xd1e6fa1edd6b1f94: run #8 (rand): stop mismatch: target=noreturn:_Unwind_Resume vs ours=fault_fetch:0xcafe0000]
    virtual rglBody_part *copy() const
    {
        rglComposite_body *body = new rglComposite_body;
        body->part_count_ = part_count_;
        body->parts_ = new rglBody_part *[part_count_];
        for (int i = 0; i < body->part_count_; ++i)
        {
            body->parts_[i] = parts_[i]->copy();
        }
        body->field_8 = field_8;
        body->flags = flags;
        body->rglBody_part::refresh_min_max();
        return body;
    }
    virtual void display(rglRender_context *ctx)
    {
        for (int i = 0; i < part_count_; ++i)
        {
            parts_[i]->display(ctx);
        }
    }
    virtual void set_entity_id(int const &id)
    {
        for (int i = 0; i < part_count_; ++i)
        {
            parts_[i]->set_entity_id(id);
        }
    }
    virtual void set_frame(const rglMatrix_frame &frame)
    {
        for (int i = 0; i < part_count_; ++i)
        {
            parts_[i]->set_frame(frame);
        }
        refresh_min_max();
    }
    virtual void set_flags(int const &f, bool const &update)
    {
        flags = f;
        for (int i = 0; i < part_count_; ++i)
        {
            parts_[i]->set_flags(f, false);
        }
        if (!update || rgl_physics_manager.f_30 == 0 || !(f & 0x1b78112))
            return;
        void *e = rgl_physics_manager.find_entity_with_data(this);
        if (e == 0)
            return;
        rgl_physics_manager.set_entity_filter_with_body_flags(e, flags);
    }
    virtual void operator=(const rglComposite_body &other)
    {
        part_count_ = other.part_count_;
        parts_ = new rglBody_part *[part_count_];
        for (int i = 0; i < part_count_; ++i)
        {
            parts_[i] = other.parts_[i]->copy();
        }
        field_8 = other.field_8;
        flags = other.flags;
        refresh_min_max();
    }
    virtual void add_flags(int const &f, bool const &update)
    {
        flags |= f;
        for (int i = 0; i < part_count_; ++i)
        {
            parts_[i]->add_flags(f, false);
        }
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
        for (int i = 0; i < part_count_; ++i)
        {
            parts_[i]->clear_flags(f, false);
        }
        if (!update || rgl_physics_manager.f_30 == 0 || !(f & 0x1b78112))
            return;
        void *e = rgl_physics_manager.find_entity_with_data(this);
        if (e == 0)
            return;
        rgl_physics_manager.set_entity_filter_with_body_flags(e, flags);
    }

    virtual void scale_body(const rglVec3 &s)
    {
        if (s.x < 0.999999f || s.x > 1.000001f || s.y < 0.999999f || s.y > 1.000001f || s.z < 0.999999f ||
            s.z > 1.000001f)
        {
            for (int i = 0; i < part_count_; ++i)
            {
                parts_[i]->scale_body(s);
            }
        }
        refresh_min_max();
    }

    static void skip_reading(rglIO_Stream &stream);

  private:
    rglBody_part **parts_; // 0x050
    int part_count_;       // 0x058
};

#endif
