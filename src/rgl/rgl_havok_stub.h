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
    char pad_94[0xa8 - 0x94];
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

extern __thread char *hk_thread_memory;

#endif
