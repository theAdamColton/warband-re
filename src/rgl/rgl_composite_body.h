// rglComposite_body: a composite physics body part.

#ifndef WBRE_RGL_COMPOSITE_BODY_H
#define WBRE_RGL_COMPOSITE_BODY_H

#include <cstdio>

#include "rgl_body_part.h"
#include "rgl_io.h"
#include "rgl_string.h"

class rglIO_Stream;
class rglScene_map;

class rglComposite_body : public rglBody_part
{
    friend class rglScene_map;
    friend class rglBody;
    friend class rglScene;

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
    virtual void read(rglIO_Stream &stream);
    // WBRE_WIP _ZNK17rglComposite_body4copyEv: identical instructions; GCC schedule/register allocation (r13/r14 swap, loop increment placement) differs [demoted seed=0xd1e6fa1edd6b1f94: run #8 (rand): stop mismatch: target=noreturn:_Unwind_Resume vs ours=fault_fetch:0xcafe0000]
    // WBRE_EQUIV _ZNK17rglComposite_body5writeER12rglIO_Stream: target speculatively devirtualizes stream<<int for text_stream (vtable[6] guard + inline sprintf path); our GCC emits a plain virtual call
    virtual void write(rglIO_Stream &stream) const
    {
        stream << part_count_;
        for (int i = 0; i < part_count_; ++i)
        {
            if (parts_[i]->body_type() == 0)
                stream << "sphere";
            else if (parts_[i]->body_type() == 1)
                stream << "capsule";
            else if (parts_[i]->body_type() == 2)
                stream << "face";
            else if (parts_[i]->body_type() == 4)
                stream << "manifold";
            else
                rgl_error("unrecognized body \n");
            parts_[i]->write(stream);
        }
    }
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
    // WBRE_EQUIV _ZN17rglComposite_body8box_min_Ev: target spills the 3 float accumulators to stack across the virtual call (loop bottom-tested); GCC 5.4 keeps them in xmm registers here
    virtual rglVec3 box_min_()
    {
        rglVec3 result;
        result.x = 1000000.0f;
        result.y = 1000000.0f;
        result.z = 1000000.0f;
        for (int i = 0; i < part_count_; ++i)
        {
            rglVec3 *b = parts_[i]->box_min();
            if (b->x < result.x)
                result.x = b->x;
            if (b->y < result.y)
                result.y = b->y;
            if (b->z < result.z)
                result.z = b->z;
        }
        return result;
    }
    // WBRE_EQUIV _ZN17rglComposite_body8box_max_Ev: target spills the 3 float accumulators to stack across the virtual call (loop bottom-tested); GCC 5.4 keeps them in xmm registers here
    virtual rglVec3 box_max_()
    {
        rglVec3 result;
        result.x = -1000000.0f;
        result.y = -1000000.0f;
        result.z = -1000000.0f;
        for (int i = 0; i < part_count_; ++i)
        {
            rglVec3 *b = parts_[i]->box_max();
            if (b->x > result.x)
                result.x = b->x;
            if (b->y > result.y)
                result.y = b->y;
            if (b->z > result.z)
                result.z = b->z;
        }
        return result;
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
