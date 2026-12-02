// rglComposite_body: a composite physics body part.

#ifndef WBRE_RGL_COMPOSITE_BODY_H
#define WBRE_RGL_COMPOSITE_BODY_H

#include "rgl_body_part.h"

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

  private:
    rglBody_part **parts_; // 0x050
    int part_count_;       // 0x058
};

#endif
