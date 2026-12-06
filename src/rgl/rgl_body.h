// rglBody: base class for physics bodies.
#ifndef WBRE_RGL_BODY_H
#define WBRE_RGL_BODY_H

#include "rgl_resource.h"
#include "rgl_capsule.h"
#include "rgl_composite_body.h"
#include "rgl_manifold_body.h"
#include "rgl_sphere.h"
#include "../../include/rgl_quad.h"

class rglBody_part;

class rglPhysics_object
{
  public:
    virtual ~rglPhysics_object();
};

class rglBody : public rglResource
{
  public:
    // WBRE_EQUIV _ZN7rglBody27create_entity_body_instanceEv: same dispatch (body_type() re-read per
    // comparison), same per-type copies (sphere/capsule/quad/composite), the same identity frame and
    // entity-id propagation, and the target's uninitialised fall-through result (unreachable: every
    // body part reports 0..4); only GCC's block ordering and register allocation differ
    __attribute__((noinline)) rglBody_part *create_entity_body_instance()
    {
        rglBody_part *result;
        if (m_body->body_type() == 0)
        {
            result = new rglSphere(*static_cast<rglSphere *>(m_body));
        }
        else if (m_body->body_type() == 1)
        {
            result = new rglCapsule(*static_cast<rglCapsule *>(m_body));
        }
        else if (m_body->body_type() == 2)
        {
            rglQuad *src = static_cast<rglQuad *>(m_body);
            rglQuad *body = new rglQuad;
            body->flags = src->flags;
            body->vertex_count = src->vertex_count;
            for (int i = 0; i < body->vertex_count; ++i)
                body->vertices[i] = src->vertices[i];
            body->field_124 = -1;
            body->refresh_edge_normals();
            body->refresh_min_max();
            result = body;
        }
        else if (m_body->body_type() == 3)
        {
            rglComposite_body *body = new rglComposite_body;
            *body = *static_cast<rglComposite_body *>(m_body);
            result = body;
        }
        else if (m_body->body_type() == 4)
        {
            rglManifold_body *src = static_cast<rglManifold_body *>(m_body);
            rglComposite_body *body = new rglComposite_body;
            int count = (int)src->bm_faces.size();
            body->part_count_ = count;
            body->parts_ = new rglBody_part *[count];
            for (int i = 0; i < count; ++i)
            {
                rglQuad *quad = new rglQuad;
                body->parts_[i] = quad;
                quad->field_28 = body;
                const rglBm_face &face = src->bm_faces[i];
                quad->field_8 = face.indices[4];
                quad->flags = face.flags;
                quad->vertex_count = face.index_count;
                for (int j = 0; j < quad->vertex_count; ++j)
                    quad->vertices[j] = src->faces[face.indices[j]];
            }
            rglMatrix_frame frame;
            frame.identity();
            body->set_frame(frame);
            body->set_entity_id(src->entity_id);
            body->flags = src->flags;
            result = body;
        }
        return result;
    }
    virtual ~rglBody()
    {
        if (m_body)
        {
            delete m_body;
            m_body = 0;
        }
    }
    virtual int resource_type()
    {
        return 6;
    }

  private:
    char pad_ac[0xb0 - 0xac];
    rglBody_part *m_body; // 0xb0
};

#endif
