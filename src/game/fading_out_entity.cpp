// Fading_out_entity out-of-line (global) methods.

#include "../rgl/rgl_scene.h"
#include "../rgl/rgl_strategic_entity.h"

#include "../../include/mission.h"
#include "fading_out_entity.h"

template rglStable_vector<Fading_out_entity>::~rglStable_vector();

void Fading_out_entity::remove_from_scene()
{
    cur_mission->scene->do_remove(entity->m_index);
    entity = 0;
}

void Fading_out_entity::set_entity(rglStrategic_entity *e, bool clear_owner)
{
    entity = e;
    if (clear_owner)
        e->owner_type = 0;
    e->set_shadow(0);
}
// WBRE_EQUIV _ZN16rglStable_vectorI17Fading_out_entityE7add_newEv: identical state changes; our GCC keeps std::vector<Fading_out_entity*>::_M_emplace_back_aux out of line (the target inlines that block) and guards the chunk element stores with null checks once the chunk pointer is spilled
template int rglStable_vector<Fading_out_entity>::add_new();
