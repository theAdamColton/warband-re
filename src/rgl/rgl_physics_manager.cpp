// rglPhysicsManager out-of-line methods.

#include "rgl_physics_manager.h"

#include <cstring>

#include "rgl_body_part.h"
#include "rgl_io.h"

rglPhysicsManager::rglPhysicsManager()
{
    f_20 = 0;
    init();
}

void rglPhysicsManager::create_tree_collision()
{
    m_vec60.clear();
}

void rglPhysicsManager::create_tree_collision_end() {}

// WBRE_EQUIV _ZN17rglPhysicsManager18check_world_frozenEi: register allocation and loop structure differ (target uses counter+reload pattern, ours uses pointer-chasing optimization)
bool rglPhysicsManager::check_world_frozen(int index)
{
    void *ragdoll = (char *)m_ragdolls.data() + index * sizeof(rglPhysicsRagdoll);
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
            *(int *)((char *)m_ragdolls.data() + index * sizeof(rglPhysicsRagdoll) + 4) = 1;
            return false;
        }
        i++;
        if (i >= count)
            break;
    }
    return *(int *)((char *)m_ragdolls.data() + index * sizeof(rglPhysicsRagdoll) + 4) == 2;
}

typedef float rgl_vec4f __attribute__((vector_size(16)));
typedef int rgl_ivec4 __attribute__((vector_size(16)));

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

// WBRE_WIP _ZN17rglPhysicsManager13check_ragdollEi: only codegen differs (bodies in rsi vs target rdi, projector block placed inline vs target cold block after the epilogue; 260 vs 262 bytes from jump encodings) [demoted seed=0x39589d33bfa27b5: run #40 (ptr): stop mismatch: target=pages vs ours=steps]
void rglPhysicsManager::check_ragdoll(int index)
{
    char *ragdoll = (char *)m_ragdolls.data() + (long)index * sizeof(rglPhysicsRagdoll);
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
            ((release_fn *)system)[4](system);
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

// WBRE_EQUIV _ZN17rglPhysicsManager21find_entity_with_dataEPK12rglBody_part: identical logic; codegen differs (target cmp rdx,rcx/jb with tail-jump loop rotation, ours cmp rcx,rdx/jbe with do-while; same load order end-for-end)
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
