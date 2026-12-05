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
    // WBRE_WIP _ZN7rglBody27create_entity_body_instanceEv: fails gate --seed 0x1374d192a3ffc823 (run #3): return (i64) differs: target=0xcafe0000 vs ours=0x0; was EQUIV: identical dispatch, per-type copies,
    // manifold->composite conversion (bm_face fields/indices), identity set_frame and entity-id
    // propagation; only callee-saved register assignment (this/body/source) and cold-block
    // ordering differ.
    rglBody_part *create_entity_body_instance()
    {
        if (m_body->body_type() == 0)
        {
            return new rglSphere(*static_cast<rglSphere *>(m_body));
        }
        else if (m_body->body_type() == 1)
        {
            return new rglCapsule(*static_cast<rglCapsule *>(m_body));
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
            return body;
        }
        else if (m_body->body_type() == 3)
        {
            rglComposite_body *body = new rglComposite_body;
            *body = *static_cast<rglComposite_body *>(m_body);
            return body;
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
            return body;
        }
        return 0;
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
