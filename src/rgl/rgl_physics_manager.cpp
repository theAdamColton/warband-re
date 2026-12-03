// rglPhysicsManager out-of-line methods.

#include "rgl_physics_manager.h"

#include "rgl_body_part.h"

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
