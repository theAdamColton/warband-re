// rglEntity out-of-line methods. See rgl_entity.h for the layout.

#include "rgl_entity.h"

#include "rgl_gl_common.h"

#include "rgl_render_context.h"

#include <cmath>

#include "../../include/rgl_skeleton_frames.h"

#include "../../include/basic_game.h"
#include "../../include/mission.h"
#include "../../include/mob_kind.h"

extern unsigned long rgl_cur_msec[5]; // per timer type

// Clears each lod mesh's material link (no refcount change), deletes the meshes
// the meta mesh owns and empties the lists.
// WBRE_EQUIV _ZN12rglMeta_mesh27clear_mesh_links_nomaterialEv: identical loops, guards, stores and
// deletes; the original keeps the element count in rax and the list start in rdx across the inner
// loop while GCC 5.4 swaps those registers and zeroes the index earlier (195 vs 196 bytes).
void rglMeta_mesh::clear_mesh_links_nomaterial()
{
    for (int i = 0; i < num_lods; i++)
    {
        std::vector<rglMesh *> &meshes = lods[i].meshes;
        for (size_t j = 0; j < meshes.size(); j++)
        {
            if (meshes[j])
            {
                meshes[j]->material = 0;
                if (!meshes[j]->is_shared)
                    delete meshes[j];
            }
            meshes[j] = 0;
        }
        meshes.clear();
    }
}

float rglMeta_mesh::get_current_deform_animation_frame()
{
    float result = 0.0f;
    if (num_lods > 0 && lods[0].meshes.size() > 0)
        result = lods[0].meshes[0]->deform_time_b;
    return result;
}

void rglMeta_mesh::start_deform_animation(int state, float a, float b, float period)
{
    if (period >= 0.0f)
    {
        m_deform_period = period;
        m_deform_state = state;
        m_deform_a = a > 0.0f ? a : 0.0f;
        m_deform_b = b > 0.0f ? b : 0.0f;
        m_deform_start = (float)(long long)rgl_cur_msec[2] / 100000.0f;
    }
}

// WBRE_EQUIV _ZN12rglMeta_mesh21tick_particle_systemsEP9rglEntityRKfRK15rglMatrix_frame: same deform-state machine, trigger dispatch and per-LOD loops; GCC uses an index induction variable for the mesh store loop where the original uses a pointer (628 vs 649 bytes)
void rglMeta_mesh::tick_particle_systems(rglEntity *entity, float const &dt, rglMatrix_frame const &frame)
{
    if (m_deform_state > 0)
    {
        float now = (float)(long long)rgl_cur_msec[2] / 100000.0f;
        float elapsed = now - m_deform_start;
        if (m_deform_state == 2)
        {
            while (elapsed >= m_deform_period)
            {
                m_deform_start += m_deform_period;
                if (entity->owner_no >= 0)
                {
                    Mission_object &mo = cur_mission->mission_objects[entity->owner_no];
                    basic_game.trigger_params[0] = mo.no;
                    mob_kinds[mo.sub_kind_no].triggers.tick(-76);
                }
                elapsed = now - m_deform_start;
            }
        }

        float value;
        if (elapsed == 0.0f)
            value = m_deform_a;
        else if (elapsed >= m_deform_period)
        {
            m_deform_state = 0;
            if (entity->owner_no >= 0)
            {
                Mission_object &mo = cur_mission->mission_objects[entity->owner_no];
                basic_game.trigger_params[0] = mo.no;
                mob_kinds[mo.sub_kind_no].triggers.tick(-76);
            }
            value = m_deform_b;
        }
        else
            value = (m_deform_period - elapsed) * m_deform_a / m_deform_period +
                    elapsed * m_deform_b / m_deform_period;

        for (int i = 0; i < num_lods; i++)
        {
            std::vector<rglMesh *> &meshes = lods[i].meshes;
            for (size_t j = 0; j < meshes.size(); j++)
                meshes[j]->deform_time_b = value;
        }
    }

    for (size_t i = 0; i < lods[cur_lod].meshes.size(); i++)
        lods[cur_lod].meshes[i]->tick_particle_systems(entity, dt, frame);
}

void rglMeta_mesh::render(rglRender_context *ctx, rglMatrix_frame const &frame)
{
    if ((ctx->m_at_0x244 & visibility_mask) != 0 && cur_lod < num_lods)
    {
        rglMatrix_frame transformed = frame.transform_to_parent(this->frame);
        lods[cur_lod].render(ctx, transformed);
    }
}

float rglMeta_mesh::get_current_deform_animation_progress()
{
    if (m_deform_state <= 0)
        return 1.0f;
    float elapsed = (float)(long long)rgl_cur_msec[2] / 100000.0f - m_deform_start;
    if (m_deform_state == 2)
    {
        while (elapsed >= m_deform_period)
            elapsed -= m_deform_period;
    }
    float result = elapsed / m_deform_period;
    if (result > 1.0f)
        result = 1.0f;
    return result;
}

// LOD quality of each fixed level of detail.
static const float lod_qualities[] = {
    1.0f, 0.010000000707805157f, 0.002500000176951289f, 0.0006250000442378223f, 0.00015625001105945557f,
    0.0f};

void rglEntity::calculate_current_lod_quality(const rglVec3 &camera)
{
    if (meta_meshes.size() != 0)
    {
        float q;
        if (rgl_config.edit_mode && edit_mode_lod_quality >= 0)
            q = lod_qualities[edit_mode_lod_quality] - 5e-06f;
        else
        {
            int lod = ((flags & 0xf0) >> 4) - 1;
            if (lod == -1)
            {
                float dy = initial_frame.o.y - camera.y;
                float dx = initial_frame.o.x - camera.x;
                float dz = initial_frame.o.z - camera.z;
                float d2 = dx * dx + dy * dy + dz * dz;
                d2 = d2 > 1.0f ? d2 : 1.0f;
                q = m_scene->lod_quality_scale / d2;
            }
            else
                q = lod_qualities[lod] - 5e-06f;
        }
        // Frozen by the editor: keep the current quality.
        if (!(rgl_config.edit_mode && edit_mode_lod_quality == -2))
            set_lod_quality(q);
    }
}

// rglEntity ends at 0x318; the type-9 skeleton pointer at 0x338 sits in
// rglStrategic_entity's tail, but these two rglEntity methods read it through
// the same offset (as the binary does).
static inline rglEntity_body *entity_type_9_body(rglEntity const *entity)
{
    return *(rglEntity_body *const *)((char const *)entity + 0x338);
}

// WBRE_EQUIV _ZNK9rglEntity20has_animated_textureEv: loop compare operands are swapped in the first mesh loop and the type-9 body loops get aligned (original: unaligned)
bool rglEntity::has_animated_texture() const
{
    if (::has_animated_texture(meshes, meta_meshes))
        return true;
    rglEntity_body *body = entity_type_9_body(this);
    if (entity_type() == 9 && body)
        return ::has_animated_texture(body->meshes, body->meta_meshes);
    return false;
}

// Key the renderer sorts meshes by, computed once: material render order and
// blending first, then the mesh's own render order, its vertex and face data,
// the shader and the material.
// WBRE_EQUIV _ZN7rglMesh18update_sorting_keyEv: transparency test keeps blend != 0x700 as a bool and the face-id address in a register in the original (297 vs 299 bytes)
void rglMesh::update_sorting_key()
{
    if (sorting_key_valid)
        return;
    rglMaterial *m = material;
    sorting_key_valid = true;
    unsigned int flags = m->flags;
    if (flags & 0x10000)
    {
        sorting_key = 0;
        return;
    }
    unsigned int order = ((flags >> 24) + 8) & 0xf;
    unsigned int blend = flags & 0x700;
    int key = order << 24;
    if ((blend != 0 && blend != 0x700) || (blend == 0x700 && (color & 0xff000000) != 0xff000000))
        key = (order << 24) + 0x4000000;
    key += render_order << 22;
    int vertices = has_own_vertices ? vertex_data_id : base_mesh->vertex_data_id;
    const int *faces = has_own_faces ? &face_data_id : &base_mesh->face_data_id;
    sorting_key = (long long)(vertices << 20) + (((long long)(*faces << 19) | (unsigned int)key) +
                                                 (m->index + (long long)(m->shader->index << 10)));
}

// The heavy entity-drawing body render() delegates to: a large static in the
// original, reconstructed separately. Left undefined here so render() keeps its
// real tail-call site.
extern void wbre_entity_render_body(rglEntity *entity, rglRender_context *ctx,
                                    rglRender_prerequisites &prereqs);

void rglEntity::render(rglRender_context *ctx, rglRender_prerequisites &prereqs)
{
    if (__builtin_expect(f_170, 1))
    {
        wbre_entity_render_body(this, ctx, prereqs);
        return;
    }
}

// WBRE_EQUIV _ZNK9rglEntity31pre_process_entity_for_texturesERK7rglVec3: same four texture walks, the same use_ondemand_textures gate per mesh and the discarded sqrt; the four inlined copies of the walk land in a different order and the epilogue is shared, so the function is 928 bytes against the original's 899
// rglEntity::pre_process_entity_for_textures walks the entity's meshes (and,
// for a body entity, those of its body) and queues every texture that is only
// loaded on demand. The distance to f_f4 is computed but, as in the original,
// its square root is discarded.
int rglEntity::pre_process_entity_for_textures(const rglVec3 &pos) const
{
    if (!rgl_config.use_ondemand_textures())
        return 0;

    rglVec3 delta = pos - f_f4;
    float d2 = delta.x * delta.x + delta.y * delta.y + delta.z * delta.z;
    if (d2 < 0.0f)
        sqrtf(d2);

    // One mesh's five material texture slots, when they are on-demand textures.
    auto queue_mesh = [](rglMesh *mesh)
    {
        if (!rgl_config.use_ondemand_textures())
            return;
        for (int i = 0; i < 5; i++)
        {
            rglTexture *t = mesh->material->textures[i];
            if (t && (t->m_flags & 0x10000000) && t->m_type == 0)
                t->add_to_load_queue();
        }
    };
    // The current LOD's meshes of one meta mesh.
    auto queue_meta = [&](rglMeta_mesh *meta)
    {
        std::vector<rglMesh *> &meshes = meta->lods[meta->cur_lod].meshes;
        for (size_t i = 0; i < meshes.size(); i++)
            queue_mesh(meshes[i]);
    };

    for (size_t i = 0; i < meshes.size(); i++)
        queue_mesh(meshes[i]);

    for (size_t i = 0; i < meta_meshes.size(); i++)
        queue_meta(meta_meshes[i]);

    rglEntity_body *body = entity_type_9_body(this);
    if (entity_type() == 9 && body)
    {
        for (size_t i = 0; i < body->meshes.size(); i++)
            queue_mesh(body->meshes[i]);
        for (size_t i = 0; i < body->meta_meshes.size(); i++)
            queue_meta(body->meta_meshes[i]);
    }
    return 0;
}
