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
