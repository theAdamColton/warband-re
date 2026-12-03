// Mission_object_kind: a kind descriptor for mission scene props. Inherits
// rglString. Owns a rglMeta_mesh*, a polymorphic object at 0xe0, and a
// growable array of 0xc0-byte elements at 0x108. 0x110 bytes.

#ifndef WBRE_MISSION_OBJECT_KIND_H
#define WBRE_MISSION_OBJECT_KIND_H

#include <cstddef>

#include "../src/rgl/rgl_entity.h"
#include "../src/rgl/rgl_string.h"

class Virtual_base
{
  public:
    virtual void f();
    virtual ~Virtual_base();
    char pad_8[8];
};

// WBRE_WIP _ZN19Mission_object_kindD1Ev: register allocation differs (r12 vs rbp frame) [demoted seed=0x811611b87d06bdc1: run #3 (float): stop mismatch: target=ret vs ours=calls]
// WBRE_WIP _ZN19Mission_object_kindD2Ev: same as D1 [demoted seed=0xd49df92e7f7b5917: run #33 (float): stop mismatch: target=ret vs ours=calls]
class Mission_object_kind : public rglString
{
  public:
    ~Mission_object_kind()
    {
        if (m_e0)
            m_e0->~Virtual_base();
        if (m_d0)
        {
            m_d0->~rglMeta_mesh();
            operator delete(m_d0);
        }
        if (m_108)
        {
            size_t count = *(size_t *)((char *)m_108 - 8);
            if (count > 0)
            {
                char *p = (char *)m_108 + (count - 1) * 0xc0;
                do
                {
                    void *f8 = *(void **)(p + 8);
                    if (f8)
                        operator delete[](f8);
                    ((rglString *)(p + 0x18))->~rglString();
                    if (p == m_108)
                        break;
                    p -= 0xc0;
                } while (true);
            }
            operator delete[]((char *)m_108 - 8);
        }
    }

  private:
    char pad_98[0xd0 - 0x98];  // 0x98
    rglMeta_mesh *m_d0;        // 0xd0
    char pad_d8[0xe0 - 0xd8];  // 0xd8
    Virtual_base *m_e0;        // 0xe0
    char pad_e8[0x108 - 0xe8]; // 0xe8
    char *m_108;               // 0x108
};

#endif
