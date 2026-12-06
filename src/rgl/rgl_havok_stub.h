// Minimal Havok type declarations used by rglPhysicsManager.
// The real Havok headers are not available; only the layouts and entry points
// that the reconstructed code touches are declared here.

#ifndef WBRE_RGL_HAVOK_STUB_H
#define WBRE_RGL_HAVOK_STUB_H

#include <cstddef>

#include "rgl_havok_entity.h"

struct hkVector4f
{
    float x;
    float y;
    float z;
    float w;
};

class hkTransformf
{
  public:
    void set4x4ColumnMajor(float const *m);

    float m[16];
};

class hkpShapeContainer
{
  public:
    enum ReferencePolicy
    {
        REFERENCE_POLICY_IGNORE = 0,
        REFERENCE_POLICY_INCREMENT = 1,
    };
};

class hkcdShapeType
{
  public:
    enum ShapeTypeEnum
    {
        SHAPE_TYPE_BOX = 10,
    };
};

class hkpShape
{
};

class hkpConvexShape : public hkpShape
{
};

class hkpCapsuleShape : public hkpShape
{
  public:
    hkpCapsuleShape(hkVector4f const &a, hkVector4f const &b, float radius);
    char pad_[0x40];
};

class hkpBoxShape : public hkpConvexShape
{
  public:
    hkpBoxShape(hkVector4f const &half_extents, float radius);
    char pad_[0x30];
};

class hkpListShape : public hkpShape
{
  public:
    hkpListShape(hkpShape const *const *shapes, int count, hkpShapeContainer::ReferencePolicy policy);
    char pad_[0x80];
};

class hkpConvexTransformShapeBase : public hkpConvexShape
{
  public:
    hkpConvexTransformShapeBase(hkcdShapeType::ShapeTypeEnum type, float radius, hkpConvexShape const *shape,
                                hkpShapeContainer::ReferencePolicy policy);
    char pad_[0x50];
};

class hkpConvexTranslateShape : public hkpConvexTransformShapeBase
{
  public:
    hkpConvexTranslateShape(hkcdShapeType::ShapeTypeEnum type, float radius, hkpConvexShape const *shape,
                            hkpShapeContainer::ReferencePolicy policy);
    char pad_[0x50];
};

class hkpRigidBody;

struct hkpRigidBodyCinfo
{
    hkpRigidBodyCinfo();

    char pad_00[0x08];
    hkpShape *m_shape;     // 0x08
    hkVector4f m_position; // 0x10
    float m_rotation[4];   // 0x20
    char pad_30[0x90 - 0x30];
    float m_mass; // 0x90
    char pad_94[0xa0 - 0x94];
    float m_at_0xa0; // 0xa0 (default 0.5f; the terrain generator sets 2.0f)
    char pad_a4[0xa8 - 0xa4];
    float m_friction; // 0xa8
    char pad_ac[0xb4 - 0xac];
    unsigned char m_motion_type; // 0xb4
    char pad_b5[0xcc - 0xb5];
    unsigned char m_quality_type; // 0xcc
    char pad_cd[0xe0 - 0xcd];
};

class hkpRigidBody : public hkpEntity
{
  public:
    hkpRigidBody(hkpRigidBodyCinfo const &ci);
    char pad_[0x2d0];
};

class hkpCollisionDispatcher
{
};

class hkpCollisionFilter
{
};

class hkpAgentRegisterUtil
{
  public:
    static void registerAllAgents(hkpCollisionDispatcher *dispatcher);
};

class hkpGroupFilter : public hkpCollisionFilter
{
  public:
    hkpGroupFilter();
    void enableCollisionsUsingBitfield(unsigned int group, unsigned int bitfield);
    void disableCollisionsUsingBitfield(unsigned int group, unsigned int bitfield);
};

extern char _ZTV13hkpWorldCinfo[];

// Drops one reference on a Havok reference-counted object: the low 16-bit
// count is atomically decremented while the high half is set; when the low
// half hits zero the releasing vcall (vtable slot 4) runs.
inline void hk_drop_reference(void *object)
{
    if (*(unsigned short *)((char *)object + 0xa))
    {
        unsigned int *count = (unsigned int *)((char *)object + 8);
        unsigned int cur;
        unsigned int next;
        do
        {
            cur = *count;
            next = (cur & 0xffff0000u) | ((cur - 1) & 0xffffu);
        } while (__sync_val_compare_and_swap(count, cur, next) != cur);
        if (((cur - 1) & 0xffffu) == 0)
        {
            ((void (**)(void *))(*(void ***)object))[4](object);
        }
    }
}

class hkpWorldCinfo
{
  public:
    enum SolverType
    {
        solver_type_5 = 5,
    };

    hkpWorldCinfo();
    void setupSolverInfo(SolverType solver_type);
    ~hkpWorldCinfo()
    {
        // The target's weak destructor restores its own vtable and then drops
        // one reference on each owned pointer (0x78, 0x60, 0x58, in order).
        *(void **)this = _ZTV13hkpWorldCinfo + 0x10;
        hk_drop_reference(field_78);
        hk_drop_reference(field_60);
        hk_drop_reference(field_58);
    }

    char pad_00[0x10];
    float m_10[4]; // 0x10
    char pad_14[0x29 - 0x14];
    unsigned char m_29; // 0x29
    char pad_2a[0x30 - 0x2a];
    float m_30[4]; // 0x30
    float m_40[4]; // 0x40
    char pad_50[0x58 - 0x50];
    void *field_58; // 0x58
    void *field_60; // 0x60
    char pad_68[0x78 - 0x68];
    void *field_78; // 0x78
    char pad_7c[0xed - 0x7c];
    unsigned char m_ed; // 0xed
    char pad_ee[0x100 - 0xee];
};

// The target reaches its per-thread Havok memory router through a TLS
// pointer; the allocator servicing world/filter allocations sits at 0x58.
// Per-thread router; the pointer is the target's exported TLS slot.
struct hkMemoryRouter
{
    char pad_00[0x58];
    void *allocator; // 0x58
    static __thread hkMemoryRouter *s_memoryRouter;
};

#endif
