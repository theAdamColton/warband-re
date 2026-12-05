// Mission_object_kind: a kind descriptor for mission scene props. Inherits
// rglString. Owns a rglMeta_mesh*, a polymorphic object at 0xe0, and a
// growable array of 0xc0-byte elements at 0x108. 0x110 bytes.

#ifndef WBRE_MISSION_OBJECT_KIND_H
#define WBRE_MISSION_OBJECT_KIND_H

#include <cmath>
#include <cstddef>
#include <cstdio>

#include "../src/rgl/rgl_body.h"
#include "../src/rgl/rgl_entity.h"
#include "../src/rgl/rgl_resource_manager.h"
#include "../src/rgl/rgl_string.h"
#include "mob_kind.h"

class Virtual_base
{
  public:
    virtual void f();
    virtual ~Virtual_base();
    char pad_8[8];
};

// WBRE_WIP _ZN19Mission_object_kindD1Ev: register allocation differs (r12 vs rbp frame) [demoted seed=0x811611b87d06bdc1: run #3 (float): stop mismatch: target=ret vs ours=calls]
// WBRE_WIP _ZN19Mission_object_kindD2Ev: same as D1 [demoted seed=0xd49df92e7f7b5917: run #33 (float): target=ret vs ours=calls]
class Mission_object_kind : public rglString
{
  public:
    // WBRE_EQUIV _ZN19Mission_object_kind4readER12rglIO_Stream: the target calls
    // rglBody::create_entity_body_instance out of line; GCC inlines its (identical)
    // full body here because the definition is visible, only affecting codegen.
    void read(rglIO_Stream &stream)
    {
        stream >> *this;
        stream >> m_98;
        stream >> m_a0;
        if (m_a0 == 0)
            m_a0 = 100;

        rglString mesh_name;
        rglString body_name;

        float min_x = -10000.0f;
        float min_y = -10000.0f;
        float min_z = -10000.0f;
        float max_x = 10000.0f;
        float max_y = 10000.0f;
        float max_z = 10000.0f;

        stream >> mesh_name;
        if (mesh_name.length > 1 && mesh_name != "none")
        {
            m_d0 = rgl_rm.create_meta_mesh_copy(mesh_name, true);
            min_x = m_d0->bounds.a.x;
            min_y = m_d0->bounds.a.y;
            min_z = m_d0->bounds.a.z;
            max_x = m_d0->bounds.b.x;
            max_y = m_d0->bounds.b.y;
            max_z = m_d0->bounds.b.z;

            m_e8 = (min_x + max_x) * 0.5f;
            m_ec = (min_y + max_y) * 0.5f;
            m_f0 = (min_z + max_z) * 0.5f;
            float dx = max_x - m_e8;
            float dy = max_y - m_ec;
            float dz = max_z - m_f0;
            m_f8 = sqrtf(dx * dx + dy * dy + dz * dz);
        }

        stream >> body_name;
        if (body_name.length > 1)
        {
            m_d8 = (rglBody *)rgl_rm.get_body(body_name);
            if (m_d8)
            {
                m_body = m_d8->create_entity_body_instance();
                rglMatrix_frame frame;
                frame.identity();
                m_body->set_frame(frame);

                rglVec3 *box_max = m_body->box_max();
                if (max_x < box_max->x)
                    max_x = box_max->x;
                if (max_y < box_max->y)
                    max_y = box_max->y;
                if (max_z < box_max->z)
                    max_z = box_max->z;

                rglVec3 *box_min = m_body->box_min();
                if (box_min->x < min_x)
                    min_x = box_min->x;
                if (box_min->y < min_y)
                    min_y = box_min->y;
                if (box_min->z < min_z)
                    min_z = box_min->z;

                m_e8 = (min_x + max_x) * 0.5f;
                m_ec = (min_y + max_y) * 0.5f;
                m_f0 = (min_z + max_z) * 0.5f;
                float dx = max_x - m_e8;
                float dy = max_y - m_ec;
                float dz = max_z - m_f0;
                m_f8 = sqrtf(dx * dx + dy * dy + dz * dz);
            }
        }

        char buf[512];
        snprintf(buf, 512, "Mission object %s", char_p());
        m_triggers.read(stream, buf, 0);

        int count = m_triggers.num_triggers;
        for (int i = 0; i < count; i++)
        {
            m_triggers.triggers[i].timer.type = 2;
            m_triggers.triggers[i].timer.start_msec = rgl_cur_msec[2];
        }
    }

    ~Mission_object_kind()
    {
        if (m_e0)
            m_e0->~Virtual_base();
        if (m_d0)
        {
            m_d0->~rglMeta_mesh();
            operator delete(m_d0);
        }
        if (m_triggers.triggers)
        {
            size_t count = *(size_t *)((char *)m_triggers.triggers - 8);
            if (count > 0)
            {
                char *p = (char *)m_triggers.triggers + (count - 1) * 0xc0;
                do
                {
                    void *f8 = *(void **)(p + 8);
                    if (f8)
                        operator delete[](f8);
                    ((rglString *)(p + 0x18))->~rglString();
                    if (p == (char *)m_triggers.triggers)
                        break;
                    p -= 0xc0;
                } while (true);
            }
            operator delete[]((char *)m_triggers.triggers - 8);
        }
    }

  private:
    unsigned long long m_98;  // 0x98
    int m_a0;                 // 0xa0 preset 100 when zero after reading
    char pad_a4[0xd0 - 0xa4]; // 0xa4
    rglMeta_mesh *m_d0;       // 0xd0
    rglBody *m_d8;            // 0xd8
    union
    {
        Virtual_base *m_e0;   // 0xe0 polymorphic body instance
        rglBody_part *m_body; // 0xe0
    };
    float m_e8;                     // 0xe8 bounding-sphere centre x
    float m_ec;                     // 0xec bounding-sphere centre y
    float m_f0;                     // 0xf0 bounding-sphere centre z
    char pad_f4[0xf8 - 0xf4];       // 0xf4
    float m_f8;                     // 0xf8 bounding-sphere radius
    char pad_fc[0x100 - 0xfc];      // 0xfc
    Simple_trigger_list m_triggers; // 0x100
};

#endif
