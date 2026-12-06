// rglPhysicsManager out-of-line methods.

#include "rgl_physics_manager.h"
#include "rgl_havok_stub.h"

#include <cstdlib>
#include <cstring>
#include <new>

#include "rgl_body_part.h"
#include "rgl_io.h"
#include "rgl_resource_manager.h"

typedef float rgl_vec4f __attribute__((vector_size(16)));
typedef int rgl_ivec4 __attribute__((vector_size(16)));

// --- Havok allocator / reference-count helpers -----------------------------

static inline void *hk_alloc(size_t size)
{
    void *allocator = hkMemoryRouter::s_memoryRouter->allocator;
    void *(*allocate)(void *, size_t) = (void *(*)(void *, size_t))((*(void ***)allocator)[2]);
    return allocate(allocator, size);
}

static inline void hk_remove_reference(void *object)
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
            void **vtable = *(void ***)object;
            ((void (*)(void *))vtable[4])(object);
        }
    }
}

hkpShape *loadMOPP(std::vector<rglVec3> const &vertices, std::vector<int> const &indices, bool b);
extern float hkConvexShapeDefaultRadius;
extern char _ZTV23hkpConvexTranslateShape[];

// WBRE_WIP _ZN17rglPhysicsManager14get_body_shapeEP12rglBody_partRK15rglMatrix_frame: faithful reconstruction
// using Havok's TLS allocator (hkMemoryRouter::s_memoryRouter), but equiv.py cannot resolve TLS (GOTTPOFF)
// relocations, so the .o cannot be loaded by equiv.py (same as create_physics_world).
hkpShape *rglPhysicsManager::get_body_shape(rglBody_part *body_part, rglMatrix_frame const &frame)
{
    std::vector<hkpShape *> shapes;
    rglPhysicsManager::get_havok_body_shapes(&shapes, body_part);
    if (shapes.size() == 1)
        return shapes[0];

    std::vector<hkpShape *> other_shapes;
    std::vector<rglVec3> vertices;
    std::vector<int> indices;
    for (size_t i = 0; i < shapes.size(); i++)
    {
        hkpShape *shape = shapes[i];
        if (*(char *)((char *)shape + 0xc) == 2)
        {
            indices.push_back((int)vertices.size());
            rglVec3 v0 = *(rglVec3 *)((char *)shape + 0x20);
            vertices.push_back(v0);
            indices.push_back((int)vertices.size());
            rglVec3 v1 = *(rglVec3 *)((char *)shape + 0x30);
            vertices.push_back(v1);
            indices.push_back((int)vertices.size());
            rglVec3 v2 = *(rglVec3 *)((char *)shape + 0x40);
            vertices.push_back(v2);
            hk_remove_reference(shape);
        }
        else
        {
            other_shapes.push_back(shape);
        }
    }

    hkpShape *result = 0;
    if (vertices.empty())
    {
        result = 0;
    }
    else if (vertices.size() == 0x24 && *(int *)((char *)body_part + 0x58) == 6)
    {
        const rglVec3 &first = vertices[0];
        rglVec3 minv = first;
        rglVec3 maxv = first;
        for (size_t i = 1; i < vertices.size(); i++)
        {
            const rglVec3 &v = vertices[i];
            if (v.x < minv.x)
                minv.x = v.x;
            if (v.y < minv.y)
                minv.y = v.y;
            if (v.z < minv.z)
                minv.z = v.z;
            if (v.x > maxv.x)
                maxv.x = v.x;
            if (v.y > maxv.y)
                maxv.y = v.y;
            if (v.z > maxv.z)
                maxv.z = v.z;
        }
        rglVec3 half = (maxv - minv) * 0.5f;
        rglVec3 centre = minv + half;

        rglVec3 *bmin = body_part->box_min();
        rglVec3 *bmax = body_part->box_max();
        rglVec3 mid = (*bmin + *bmax) * 0.5f;
        rglVec3 local = frame.transform_to_local(mid);
        if (__builtin_fabsf(local.x - centre.x) >= 0.01f || __builtin_fabsf(local.y - centre.y) >= 0.01f ||
            __builtin_fabsf(local.z - centre.z) >= 0.01f)
        {
            result = loadMOPP(vertices, indices, (*(unsigned int *)((char *)body_part + 0xc) >> 0x13) & 1);
        }
        else
        {
            hkpBoxShape *box =
                new (hk_alloc(0x30)) hkpBoxShape(*(hkVector4f *)&half, hkConvexShapeDefaultRadius);
            void *translate = hk_alloc(0x50);
            new (translate)
                hkpConvexTransformShapeBase(hkcdShapeType::SHAPE_TYPE_BOX, *(float *)((char *)box + 0x18),
                                            box, hkpShapeContainer::REFERENCE_POLICY_INCREMENT);
            *(void **)translate = _ZTV23hkpConvexTranslateShape + 0x10;
            *(int *)((char *)translate + 0x30) = 0;
            *(rglVec3 *)((char *)translate + 0x40) = centre;
            result = (hkpShape *)translate;
        }
    }
    else
    {
        result = loadMOPP(vertices, indices, (*(unsigned int *)((char *)body_part + 0xc) >> 0x13) & 1);
    }

    if (!other_shapes.empty())
    {
        hkpListShape *list = new (hk_alloc(0x80)) hkpListShape(other_shapes.data(), (int)other_shapes.size(),
                                                               hkpShapeContainer::REFERENCE_POLICY_INCREMENT);
        if (result == 0)
        {
            result = list;
        }
        else
        {
            hkpShape *pair[2] = {result, list};
            hkpShape *combined =
                new (hk_alloc(0x80)) hkpListShape(pair, 2, hkpShapeContainer::REFERENCE_POLICY_INCREMENT);
            hk_remove_reference(list);
            hk_remove_reference(result);
            result = combined;
        }
    }
    return result;
}

rglPhysicsManager::rglPhysicsManager()
{
    f_20 = 0;
    init();
}

rglPhysicsManager::~rglPhysicsManager() {}

void rglPhysicsManager::create_tree_collision()
{
    m_tree_vertices.clear();
}

void rglPhysicsManager::create_tree_collision_end() {}

// WBRE_EQUIV _ZN17rglPhysicsManager18check_world_frozenEi: register allocation and loop structure differ (target uses counter+reload pattern, ours uses pointer-chasing optimization)
bool rglPhysicsManager::check_world_frozen(int index)
{
    void *ragdoll = (char *)m_ragdolls.data() + index * sizeof(RagDollWorldData);
    void *system = *(void **)((char *)ragdoll + 8);
    *(int *)((char *)ragdoll + 4) = 2;
    int count = *(int *)((char *)system + 0x18);
    if (count <= 0)
        return true;
    int i = 0;
    for (;;)
    {
        hkpEntity **entities = *(hkpEntity ***)((char *)system + 0x10);
        if (entities[i]->isActive())
        {
            *(int *)((char *)m_ragdolls.data() + index * sizeof(RagDollWorldData) + 4) = 1;
            return false;
        }
        i++;
        if (i >= count)
            break;
    }
    return *(int *)((char *)m_ragdolls.data() + index * sizeof(RagDollWorldData) + 4) == 2;
}

// Sum of the squares of the x/y/z components of a 3-float vector (the 4th
// lane is ignored), computed with SSE lane shuffles.
static float squared_speed(const float *v)
{
    rgl_vec4f sq = *(const rgl_vec4f *)v * *(const rgl_vec4f *)v;
    rgl_vec4f s = __builtin_shuffle(sq, (rgl_ivec4){0, 0, 0, 0}) +
                  __builtin_shuffle(sq, (rgl_ivec4){1, 1, 1, 1}) +
                  __builtin_shuffle(sq, (rgl_ivec4){2, 2, 2, 2});
    return s[0];
}

// WBRE_EQUIV _ZN17rglPhysicsManager13check_ragdollEi: only codegen differs (bodies in rsi vs target rdi, projector block placed inline vs target cold block after the epilogue; 260 vs 262 bytes from jump encodings)
void rglPhysicsManager::check_ragdoll(int index)
{
    char *ragdoll = (char *)m_ragdolls.data() + (long)index * sizeof(RagDollWorldData);
    char *system = *(char **)(ragdoll + 8);
    if (!system)
        return;
    char **bodies = (char **)*(char **)(ragdoll + 0x10);
    char **end = (char **)*(char **)(ragdoll + 0x18);
    long count = ((char *)end - (char *)bodies) >> 3;
    if (!count)
        return;
    long i = 0;
    do
    {
        char *body = bodies[i];
        if (body)
        {
            if (squared_speed((const float *)(body + 0x230)) > 900.0f ||
                squared_speed((const float *)(body + 0x240)) > 81.0f)
            {
                hkpConstraintProjector projector;
                projector.setPreset(hkpConstraintProjector::preset_2);
                projector.project(
                    *(const hkArray<hkpConstraintInstance *, hkContainerHeapAllocator> *)(system + 0x20), 0,
                    0.0f);
                break;
            }
        }
        i++;
    } while (i != count);
}

typedef unsigned short rgl_u16;
typedef unsigned int rgl_u32;

// WBRE_EQUIV _ZN17rglPhysicsManager9end_worldEi: same logic; codegen differs (GCC 5 sinks the refcount CAS block
// out of line and inverts the flag branch, uses r12 vs target rbp for the ragdoll offset, an extra cmp for the
// __sync_val_compare_and_swap result, and __sync retry flags vs the target's direct cmpxchg ZF use)
void rglPhysicsManager::end_world(int index)
{
    if (!m_ragdolls[index].system)
        return;
    ((hkpWorld *)f_30)->removePhysicsSystem((const hkpPhysicsSystem *)m_ragdolls[index].system);
    char *system = (char *)m_ragdolls[index].system;
    // Release the reference the ragdoll holds on its physics system: the low
    // 16-bit count atomically, only while the high half is set; the releasing
    // vcall runs when the count hits zero.
    if (*(rgl_u16 *)(system + 0xa))
    {
        rgl_u32 *count = (rgl_u32 *)(system + 8);
        rgl_u32 cur;
        rgl_u32 next;
        do
        {
            cur = *count;
            next = (cur & 0xffff0000u) | ((cur - 1) & 0xffffu);
        } while (__sync_val_compare_and_swap(count, cur, next) != cur);
        if (((cur - 1) & 0xffffu) == 0)
        {
            typedef void (*release_fn)(void *);
            (*(release_fn **)system)[4](system);
        }
    }
    m_ragdolls[index].system = 0;
    for (size_t i = 0; i < m_ragdolls[index].bodies.size(); i++)
    {
        if (f_30)
            ((hkpWorld *)f_30)->removeEntity(m_ragdolls[index].bodies[i]);
        m_ragdolls[index].bodies[i] = 0;
    }
    m_ragdolls[index].bodies.clear();
    m_ragdolls[index].state = 0;
    m_ragdolls[index].constraints.clear();
    f_18 -= 1;
}

// WBRE_EQUIV _ZN17rglPhysicsManager21find_entity_with_dataEPK12rglBody_part: fails fuzz --runs 1500 --seed 0x3c6ef372fe94f82a (run #556): stop mismatch: target=steps vs ours=pages; was EQUIV: identical logic; codegen differs (target cmp rdx,rcx/jb with tail-jump loop rotation, ours cmp rcx,rdx/jbe with do-while; same load order end-for-end)
void *rglPhysicsManager::find_entity_with_data(const rglBody_part *body_part)
{
    void **cur = m_vec78.data();
    void **end = cur + m_vec78.size();
    if (cur >= end)
        return 0;
    do
    {
        if (*(const rglBody_part **)((*(char **)cur) + 0x18) == body_part)
            return *cur;
        cur++;
    } while (cur < end);
    return 0;
}

// vtable pointer installed before destroying the havok lifo allocator (Havok-internal symbol).
extern char _ZTV15hkLifoAllocator[];

// WBRE_EQUIV _ZN17rglPhysicsManager9end_havokEv: same world refcount release, allocator teardown and
// havok quit order; GCC 5 materialises the 16-bit CAS halves in the opposite registers (ecx/edx vs
// edx/ecx), reloads f_30 for the releasing vcall, and sibling-calls hkMemoryInitUtil::quit instead
// of call+pop+ret.
void rglPhysicsManager::end_havok()
{
    if (f_30 && *(rgl_u16 *)((char *)f_30 + 0xa))
    {
        rgl_u32 *count = (rgl_u32 *)((char *)f_30 + 8);
        rgl_u32 cur;
        rgl_u32 next;
        do
        {
            cur = *count;
            next = ((cur - 1) & 0xffffu) | (cur & 0xffff0000u);
        } while (!__sync_bool_compare_and_swap(count, cur, next));
        if (((cur - 1) & 0xffffu) == 0)
        {
            typedef void (*release_fn)(void *);
            (*(release_fn **)f_30)[4](f_30);
        }
    }
    hkMemoryAllocator *alloc = (hkMemoryAllocator *)f_20;
    if (alloc)
    {
        *(void **)alloc = _ZTV15hkLifoAllocator + 0x10;
        alloc->~hkMemoryAllocator();
        f_20 = 0;
    }
    hkBaseSystem::quit();
    hkMemoryInitUtil::quit();
}

// WBRE_EQUIV _ZN17rglPhysicsManager17end_physics_worldEb: identical logic (same
// end_world sweep, ragdoll-vector destroy loop, world teardown order); codegen
// differs in register allocation/scheduling and in the refcount CAS retry form
// (cmp+branch vs the target's direct cmpxchg flag use), as in end_world.
void rglPhysicsManager::end_physics_world(bool b)
{
    f_50 = 0;
    f_58 = 0;
    m_vec38.resize(0);
    for (size_t i = 0; i < m_ragdolls.size(); i++)
        end_world((int)i);
    m_ragdolls.clear();
    if (f_30)
    {
        m_vec78.clear();
        m_vec90.clear();
        m_vecA8.clear();
        m_vecC0.clear();
        ((hkpWorld *)f_30)->removeAll();
        char *world = (char *)f_30;
        if (*(rgl_u16 *)(world + 0xa))
        {
            rgl_u32 *count = (rgl_u32 *)(world + 8);
            rgl_u32 cur;
            rgl_u32 next;
            do
            {
                cur = *count;
                next = ((cur - 1) & 0xffffu) | (cur & 0xffff0000u);
            } while (__sync_val_compare_and_swap(count, cur, next) != cur);
            if (((cur - 1) & 0xffffu) == 0)
            {
                typedef void (*release_fn)(void *);
                (*(release_fn **)world)[4](world);
            }
        }
        f_30 = 0;
    }
}

// The monitor stream the physics thread records into: the target's exported
// thread-local hkMonitorStream::m_instance, reached through its GOT TP-offset.
extern __thread hkMonitorStream *hkMonitorStream__m_instance;

// WBRE_WIP _ZN17rglPhysicsManager16simulate_physicsERKfRKb: the equivalence checker cannot model the TLS
// (GOTTPOFF) access to hkMonitorStream::m_instance, but it must be the real exported slot at runtime. Previously EQUIV: same accumulate/clamp-to-0.1,
// step selection and sub-step loop (store f_1c, sweep ragdolls, step the world, reset the
// monitor stream); only codegen differs -- the target duplicates the <0.1 / step branches
// (skipping the pre-loop f_1c = 0 when the accumulator is clamped and b is set, which the
// loop overwrites anyway) and reaches the monitor stream through an indirect TLS offset.
// Appends the face's vertices to the collision tree's vertex list; a quad is
// split into the two triangles of a fan around its first vertex.
void rglPhysicsManager::tree_collision_add_face(int vertex_count, float const *vertices)
{
    if (vertex_count == 3)
    {
        m_tree_vertices.emplace_back(rglVec3{vertices[0], vertices[1], vertices[2], 1.0f});
        m_tree_vertices.emplace_back(rglVec3{vertices[3], vertices[4], vertices[5], 1.0f});
        m_tree_vertices.emplace_back(rglVec3{vertices[6], vertices[7], vertices[8], 1.0f});
    }
    else if (vertex_count == 4)
    {
        m_tree_vertices.emplace_back(rglVec3{vertices[0], vertices[1], vertices[2], 1.0f});
        m_tree_vertices.emplace_back(rglVec3{vertices[3], vertices[4], vertices[5], 1.0f});
        m_tree_vertices.emplace_back(rglVec3{vertices[6], vertices[7], vertices[8], 1.0f});
        m_tree_vertices.emplace_back(rglVec3{vertices[0], vertices[1], vertices[2], 1.0f});
        m_tree_vertices.emplace_back(rglVec3{vertices[6], vertices[7], vertices[8], 1.0f});
        m_tree_vertices.emplace_back(rglVec3{vertices[9], vertices[10], vertices[11], 1.0f});
    }
}

// Advances the simulation by the accumulated frame time in fixed sub-steps,
// checking every ragdoll for runaway velocities after each one.
void rglPhysicsManager::simulate_physics(float const &delta_time, bool const &b)
{
    float accum = delta_time + rgl_rm.m_physics_accum;
    if (accum < 0.0f)
    {
        rgl_rm.m_physics_accum = 0.0f;
        f_1c = 0;
        return;
    }
    if (accum >= 0.1f)
        accum = 0.1f;
    rgl_rm.m_physics_accum = accum;
    float step = b ? 0.005f : 0.025f;
    f_1c = 0;
    int steps = 0;
    if (accum > step)
    {
        do
        {
            steps++;
            accum -= step;
            f_1c = steps;
            rgl_rm.m_physics_accum = accum;
            for (size_t i = 0; i < m_ragdolls.size(); i++)
                check_ragdoll((int)i);
            ((hkpWorld *)f_30)->stepDeltaTime(step);
            hkMonitorStream__m_instance->reset();
        } while (rgl_rm.m_physics_accum > step);
    }
}

// Reuses a free ragdoll slot (state 0 -> 1) when one exists; otherwise it
// default-constructs a RagDollWorldData (only state/system are written, the
// float at 0x00 and the int at 0x40 stay uninitialised, as in the target) and
// push_back()s it onto m_ragdolls. Returns the index of the used slot.
// WBRE_EQUIV _ZN17rglPhysicsManager16create_new_worldEv: identical slot-reuse/push_back logic (same state sweep returning the index, default-constructed local with zeroed vectors and uninitialised 0x00/0x40 fields copied by push_back, same f_18 increment); codegen differs -- the target peels iteration 0 of the scan and returns the index from ebx while ours tests the bound at the bottom and returns size()-1 after push_back, with different registers and a 0x58 vs 0x50 frame.
int rglPhysicsManager::create_new_world()
{
    size_t count = m_ragdolls.size();
    size_t i = 0;
    for (; i < count; i++)
    {
        if (m_ragdolls[i].state == 0)
        {
            m_ragdolls[i].state = 1;
            f_18 += 1;
            return (int)i;
        }
    }
    RagDollWorldData data;
    data.state = 1;
    data.system = 0;
    m_ragdolls.push_back(data);
    f_18 += 1;
    return (int)i;
}

// Builds the battle physics world: fills an hkpWorldCinfo (the two input
// vectors become the world bounds at 0x30/0x40 with w=1), constructs the
// world out of the per-thread Havok allocator, registers all agents, then
// installs a group filter carrying the game's collision-group matrix. The
// filter reference and the cinfo's owned pointers are dropped at the end.
// WBRE_WIP _ZN17rglPhysicsManager20create_physics_worldERK7rglVec3S2_RKf: faithful reconstruction (same
// cinfo setup, TLS-allocator world/filter construction, group-filter matrix, setCollisionFilter and
// reference drops), but the target reaches its allocator through a TLS pointer (fs: read via a GOT
// slot) and the gate's comparator cannot resolve TLS relocations, so the .o never loads.
void rglPhysicsManager::create_physics_world(rglVec3 const &v1, rglVec3 const &v2, float const &f)
{
    hkpWorldCinfo info;
    info.m_ed = 1;
    info.m_29 = 3;
    // The target shuffles the field's own lanes 1/3 through unpckhps/shufps
    // and zeroes lanes 0/2; mirror the read-modify-write.
    rgl_vec4f g = *(rgl_vec4f *)&info.m_10;
    *(rgl_vec4f *)&info.m_10 = (rgl_vec4f){0.0f, g[1], 0.0f, g[3]};
    *(rgl_vec4f *)&info.m_30 = (rgl_vec4f){v1.x, v1.y, v1.z, 1.0f};
    *(rgl_vec4f *)&info.m_40 = (rgl_vec4f){v2.x, v2.y, v2.z, 1.0f};
    info.setupSolverInfo(hkpWorldCinfo::solver_type_5);

    void *allocator = hkMemoryRouter::s_memoryRouter->allocator;
    void *(*allocate)(void *, size_t) = (void *(*)(void *, size_t))((*(void ***)allocator)[2]);
    hkpWorld *world = new (allocate(allocator, 0x440)) hkpWorld(info, 0x13350a8u);
    f_30 = world;
    *(unsigned char *)((char *)world + 0x145) = 1;
    hkpAgentRegisterUtil::registerAllAgents(*(hkpCollisionDispatcher **)((char *)world + 0xc8));

    hkpGroupFilter *filter = new (allocate(allocator, 0x110)) hkpGroupFilter();
    filter->disableCollisionsUsingBitfield(0xfffffffe, 0xfffffffe);
    filter->enableCollisionsUsingBitfield(4, 0x18050);
    filter->enableCollisionsUsingBitfield(0x800, 0x18050);
    filter->enableCollisionsUsingBitfield(8, 0x280d0);
    filter->enableCollisionsUsingBitfield(0x1000, 0x280d0);
    filter->enableCollisionsUsingBitfield(0x10, 0x183c);
    filter->enableCollisionsUsingBitfield(0x20, 0x181c);
    filter->enableCollisionsUsingBitfield(0x100, 0x183c);
    filter->enableCollisionsUsingBitfield(0x200, 0x4030);
    filter->enableCollisionsUsingBitfield(0x4000, 0x200);
    filter->enableCollisionsUsingBitfield(0x2000, 0xb87c);
    filter->disableCollisionsUsingBitfield(0x400, 0x3bffc);
    filter->disableCollisionsUsingBitfield(0x30, 0x400);
    filter->disableCollisionsUsingBitfield(0xc, 0x400);
    filter->disableCollisionsUsingBitfield(0x1800, 0x400);
    world->setCollisionFilter(filter, hk_true, update_collision_filter_on_world_mode_0,
                              update_collection_filter_mode_1);
    hk_remove_reference(filter);
}

void rglPhysicsManager::ragdoll_initialize_end(int index)
{
    hkpPhysicsSystem *system = (hkpPhysicsSystem *)m_ragdolls[index].system;
    hkpGroupFilterUtil::disableCollisionsBetweenConstraintBodies(
        *(hkpConstraintInstance *const *const *)((char *)system + 0x20), *(int *)((char *)system + 0x28), 9);
    hkpInertiaTensorComputer::optimizeInertiasOfConstraintTree(
        *(hkpConstraintInstance *const *const *)((char *)system + 0x20), *(int *)((char *)system + 0x28),
        *(hkpRigidBody **)*(void **)((char *)system + 0x10), 1.5f);
    ((hkpWorld *)f_30)->addPhysicsSystem(system);
}

// WBRE_EQUIV _ZN17rglPhysicsManager4initEv: identical end/clear/zero sequence; only the vector
// clear loop's bound comparison operand order differs (cmp rbx,rbp vs cmp rbp,rbx).
void rglPhysicsManager::init()
{
    if (f_30)
        end_physics_world(true);
    m_ragdolls.clear();
    f_18 = 0;
    f_1c = 0;
}
