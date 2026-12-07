// rglPhysicsManager: manages physics entities and collision detection.

#ifndef WBRE_RGL_PHYSICS_MANAGER_H
#define WBRE_RGL_PHYSICS_MANAGER_H

#include <cstddef>
#include <vector>

#include "../../include/ragdoll_world_data.h"
#include "../../include/rgl_math.h"
#include "rgl_havok_entity.h"

class rglBody_part;
struct hkVector4f;
class hkTransformf;
class hkpShape;
struct hkpRigidBodyCinfo;
class hkpRigidBody;
class hkpPhantom;
class hkpConstraintInstance;
class hkpPhysicsSystem;
class hkContainerHeapAllocator;
class hkpWorldCinfo;
class hkpCollisionFilter;

class hkpPhantom
{
};

class hkpShapePhantom : public hkpPhantom
{
  public:
    void setTransform(const hkTransformf &transform);
};

class hkpCharacterProxy
{
  public:
    hkpShapePhantom *getShapePhantom();
    void setPosition(const hkVector4f &pos);
};

class hkMemoryAllocator
{
  public:
    ~hkMemoryAllocator();
};

class hkBaseSystem
{
  public:
    static void quit();
};

class hkMemoryInitUtil
{
  public:
    // The target keeps the trailing call in end_havok as a call+ret rather than
    // a sibling jump; returns_twice reproduces that call site.
    static void quit() __attribute__((returns_twice));
};

class hkpGroupFilterUtil
{
  public:
    static void disableCollisionsBetweenConstraintBodies(hkpConstraintInstance const *const *constraints,
                                                         int numConstraints, int filter);
};

class hkpInertiaTensorComputer
{
  public:
    static void optimizeInertiasOfConstraintTree(hkpConstraintInstance *const *constraints,
                                                 int numConstraints, hkpRigidBody *rootBody,
                                                 float inertiaFactor);
    static void setShapeVolumeMassProperties(hkpShape const *shape, float mass, hkpRigidBodyCinfo &ci);
};

template <class T, class A> class hkArray
{
};

class hkpConstraintProjector
{
  public:
    enum Preset
    {
        preset_2 = 2,
    };

    void setPreset(Preset preset);
    void project(const hkArray<hkpConstraintInstance *, hkContainerHeapAllocator> &constraints,
                 hkpRigidBody *body, float bias) const;
    char pad_[72]; // 0x00
};

class hkMonitorStream
{
  public:
    void reset();
};

enum hkBool
{
    hk_false = 0,
    hk_true = 1,
};

enum hkpUpdateCollisionFilterOnWorldMode
{
    update_collision_filter_on_world_mode_0 = 0,
    update_collision_filter_on_world_mode_1 = 1,
};

enum hkpUpdateCollectionFilterMode
{
    update_collection_filter_mode_0 = 0,
    update_collection_filter_mode_1 = 1,
};

class hkpWorld
{
  public:
    hkpWorld(hkpWorldCinfo const &cinfo, unsigned int flags);
    void removeAll();
    void setCollisionFilter(hkpCollisionFilter *filter, hkBool flag,
                            hkpUpdateCollisionFilterOnWorldMode world_mode,
                            hkpUpdateCollectionFilterMode collection_mode);
    void stepDeltaTime(float delta_time);
    void removeEntity(hkpEntity *entity);
    void removePhysicsSystem(const hkpPhysicsSystem *system);
    void addPhysicsSystem(const hkpPhysicsSystem *system);
};

class rglPhysicsManager
{
  public:
    rglPhysicsManager();
    ~rglPhysicsManager();

    std::vector<RagDollWorldData> m_ragdolls; // 0x00
    int f_18;                                 // 0x18
    int f_1c;                                 // 0x1c
    void *f_20;                               // 0x20
    void *f_28;                               // 0x28
    void *f_30;                               // 0x30
    std::vector<hkpRigidBody *> m_vec38;      // 0x38
    void *f_50;                               // 0x50
    void *f_58;                               // 0x58
    std::vector<rglVec3> m_tree_vertices;     // 0x60 collision tree vertices
    std::vector<void *> m_vec78;              // 0x78
    std::vector<void *> m_vec90;              // 0x90
    std::vector<void *> m_vecA8;              // 0xa8
    std::vector<void *> m_vecC0;              // 0xc0

    hkpRigidBody *create_body_with_capsule(int index, float const &radius, float const &length,
                                           float const &mass, rglMatrix_frame &frame,
                                           rglMatrix_frame &shape_frame, bool add_to_list);
    static hkpShape *get_body_shape(rglBody_part *body_part, rglMatrix_frame const &frame);
    hkpEntity *add_entity(hkpEntity *entity, rglBody_part *body_part);
    static void get_havok_body_shapes(std::vector<hkpShape *> *shapes, rglBody_part const *body_part);
    void create_tree_collision();
    void tree_collision_add_face(int vertex_count, float const *vertices);
    void create_tree_collision_end();
    void start_havok();
    bool check_world_frozen(int index);
    void check_ragdoll(int index);
    void end_world(int index);
    void *find_entity_with_data(const rglBody_part *body_part);
    void remove_entity(hkpEntity *entity);
    void remove_phantom(hkpPhantom *phantom);
    void set_entity_filter_with_body_flags(void *entity, int flags);
    void set_collidable_filter(void *collidable, unsigned int collision_group);
    void set_character_position(hkpCharacterProxy *proxy, rglVec3 pos, bool b);
    void end_physics_world(bool b);
    void create_physics_world(rglVec3 const &v1, rglVec3 const &v2, float const &f);
    int create_new_world();
    void simulate_physics(float const &delta_time, bool const &b);
    void ragdoll_initialize_end(int index);
    void end_havok();

  private:
    void init();
};

extern rglPhysicsManager rgl_physics_manager;

#endif
