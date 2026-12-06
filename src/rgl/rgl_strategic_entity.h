// rglStrategic_entity: a scene entity with particle systems and body parts.
// Only the layout needed by reconstructed callers is declared here.

#ifndef WBRE_RGL_STRATEGIC_ENTITY_H
#define WBRE_RGL_STRATEGIC_ENTITY_H

#include "../../include/agent.h"
#include "rgl_body_part.h"
#include "rgl_composite_body.h"
#include "rgl_entity.h"
#include "rgl_light.h"
#include "rgl_particle_system.h"
#include "rgl_resource_manager.h"

// Defined in the terrain generator: disables the moveable-flag optimisation
// that lets composite collision shapes skip the per-tick frame update.
extern int rgl_disable_moveable_flag_optimization;

class rglBody_part;

class rglStrategic_entity : public rglEntity
{
  public:
    virtual ~rglStrategic_entity();

    std::vector<rglParticle_system *> m_particle_systems; // 0x318 the entity's own particle systems
    int f_330;                                            // 0x330 cleared at the end of tick
    char pad_334[4];
    rglEntity_body *body; // 0x338 the skeleton (type 9 only)
    virtual int entity_type() const
    {
        return 9;
    }
    virtual rglString entity_type_name() const
    {
        return rglString("strategic_entity");
    }
    virtual void read(rglIO_Stream &stream)
    {
        rglEntity::read(stream);
    }
    virtual int re_plot_body() const
    {
        return 1;
    }
    virtual void set_factor_for_all_meshes(const unsigned int &factor)
    {
        for (std::vector<rglMesh *>::iterator it = meshes.begin(); it < meshes.end(); ++it)
        {
            rglMesh *mesh = *it;
            mesh->color = factor;
            if ((mesh->material->flags & 0x700) == 0x700)
                mesh->sorting_key_valid = false;
        }
        for (std::vector<rglMeta_mesh *>::iterator it = meta_meshes.begin(); it < meta_meshes.end(); ++it)
        {
            rglMeta_mesh *meta = *it;
            for (int i = 0; i < meta->num_lods; i++)
            {
                std::vector<rglMesh *> &lod_meshes = meta->lods[i].meshes;
                for (std::vector<rglMesh *>::iterator mit = lod_meshes.begin(); mit < lod_meshes.end(); ++mit)
                {
                    rglMesh *mesh = *mit;
                    mesh->color = factor;
                    if ((mesh->material->flags & 0x700) == 0x700)
                        mesh->sorting_key_valid = false;
                }
            }
        }
        rglSkeleton *skeleton = (rglSkeleton *)body;
        if (skeleton)
        {
            for (std::vector<rglMesh *>::iterator it = skeleton->meshes.begin(); it < skeleton->meshes.end();
                 ++it)
            {
                rglMesh *mesh = *it;
                mesh->color = factor;
                if ((mesh->material->flags & 0x700) == 0x700)
                    mesh->sorting_key_valid = false;
            }
            for (std::vector<rglMeta_mesh *>::iterator it = skeleton->meta_meshes.begin();
                 it < skeleton->meta_meshes.end(); ++it)
            {
                rglMeta_mesh *meta = *it;
                for (int i = 0; i < meta->num_lods; i++)
                {
                    std::vector<rglMesh *> &lod_meshes = meta->lods[i].meshes;
                    for (std::vector<rglMesh *>::iterator mit = lod_meshes.begin(); mit < lod_meshes.end();
                         ++mit)
                    {
                        rglMesh *mesh = *mit;
                        mesh->color = factor;
                        if ((mesh->material->flags & 0x700) == 0x700)
                            mesh->sorting_key_valid = false;
                    }
                }
            }
            for (int i = 0; i < skeleton->num_bones; i++)
            {
                unsigned int f = factor;
                rglBone *bone = &skeleton->bones[i];
                for (std::vector<rglMesh *>::iterator it = bone->meshes_1f0.begin();
                     it < bone->meshes_1f0.end(); ++it)
                {
                    rglMesh *mesh = *it;
                    mesh->color = f;
                    if ((mesh->material->flags & 0x700) == 0x700)
                        mesh->sorting_key_valid = false;
                }
                for (std::vector<rglMeta_mesh *>::iterator it = bone->meta_meshes.begin();
                     it < bone->meta_meshes.end(); ++it)
                {
                    rglMeta_mesh *meta = *it;
                    for (int j = 0; j < meta->num_lods; j++)
                    {
                        std::vector<rglMesh *> &lod_meshes = meta->lods[j].meshes;
                        for (std::vector<rglMesh *>::iterator mit = lod_meshes.begin();
                             mit < lod_meshes.end(); ++mit)
                        {
                            rglMesh *mesh = *mit;
                            mesh->color = f;
                            if ((mesh->material->flags & 0x700) == 0x700)
                                mesh->sorting_key_valid = false;
                        }
                    }
                }
            }
        }
    }
    // WBRE_EQUIV _ZN19rglStrategic_entity31set_factor_alpha_for_all_meshesERKj: final loop test emits cmp operands swapped (semantically identical)
    virtual void set_factor_alpha_for_all_meshes(const unsigned int &factor)
    {
        for (std::vector<rglMesh *>::iterator it = meshes.begin(); it < meshes.end(); ++it)
        {
            rglMesh *mesh = *it;
            mesh->color &= 0xffffff;
            mesh->color |= factor;
            if ((mesh->material->flags & 0x700) == 0x700)
                mesh->sorting_key_valid = false;
        }
        for (std::vector<rglMeta_mesh *>::iterator it = meta_meshes.begin(); it < meta_meshes.end(); ++it)
        {
            rglMeta_mesh *meta = *it;
            for (int i = 0; i < meta->num_lods; i++)
            {
                std::vector<rglMesh *> &lod_meshes = meta->lods[i].meshes;
                for (std::vector<rglMesh *>::iterator mit = lod_meshes.begin(); mit < lod_meshes.end(); ++mit)
                {
                    rglMesh *mesh = *mit;
                    mesh->color &= 0xffffff;
                    mesh->color |= factor;
                    if ((mesh->material->flags & 0x700) == 0x700)
                        mesh->sorting_key_valid = false;
                }
            }
        }
        rglSkeleton *skeleton = (rglSkeleton *)body;
        if (skeleton)
        {
            for (std::vector<rglMesh *>::iterator it = skeleton->meshes.begin(); it < skeleton->meshes.end();
                 ++it)
            {
                rglMesh *mesh = *it;
                mesh->color &= 0xffffff;
                mesh->color |= factor;
                if ((mesh->material->flags & 0x700) == 0x700)
                    mesh->sorting_key_valid = false;
            }
            for (std::vector<rglMeta_mesh *>::iterator it = skeleton->meta_meshes.begin();
                 it < skeleton->meta_meshes.end(); ++it)
            {
                rglMeta_mesh *meta = *it;
                for (int i = 0; i < meta->num_lods; i++)
                {
                    std::vector<rglMesh *> &lod_meshes = meta->lods[i].meshes;
                    for (std::vector<rglMesh *>::iterator mit = lod_meshes.begin(); mit < lod_meshes.end();
                         ++mit)
                    {
                        rglMesh *mesh = *mit;
                        mesh->color &= 0xffffff;
                        mesh->color |= factor;
                        if ((mesh->material->flags & 0x700) == 0x700)
                            mesh->sorting_key_valid = false;
                    }
                }
            }
            for (int i = 0; i < skeleton->num_bones; i++)
            {
                unsigned int f = factor;
                rglBone *bone = &skeleton->bones[i];
                for (std::vector<rglMesh *>::iterator it = bone->meshes_1f0.begin();
                     it < bone->meshes_1f0.end(); ++it)
                {
                    rglMesh *mesh = *it;
                    mesh->color &= 0xffffff;
                    mesh->color |= f;
                    if ((mesh->material->flags & 0x700) == 0x700)
                        mesh->sorting_key_valid = false;
                }
                for (std::vector<rglMeta_mesh *>::iterator it = bone->meta_meshes.begin();
                     it < bone->meta_meshes.end(); ++it)
                {
                    rglMeta_mesh *meta = *it;
                    for (int j = 0; j < meta->num_lods; j++)
                    {
                        std::vector<rglMesh *> &lod_meshes = meta->lods[j].meshes;
                        for (std::vector<rglMesh *>::iterator mit = lod_meshes.begin();
                             mit < lod_meshes.end(); ++mit)
                        {
                            rglMesh *mesh = *mit;
                            mesh->color &= 0xffffff;
                            mesh->color |= f;
                            if ((mesh->material->flags & 0x700) == 0x700)
                                mesh->sorting_key_valid = false;
                        }
                    }
                }
            }
        }
    }
    virtual void add_particle_system(rglParticle_system *ps)
    {
        m_particle_systems.push_back(ps);
    }
    virtual void clear_particle_systems();
    virtual void stop_particle_systems()
    {
        rglParticle_system **it = &*m_particle_systems.begin();
        rglParticle_system **const e = &*m_particle_systems.end();
        if (m_particle_systems.size() != 0)
        {
            do
            {
                rglParticle_system *ps = *it;
                ps->m_flags &= 0xfffffffe;
                ps->m_0x1b4 = 0;
                ps->m_0x1b0 = 0;
                ps->m_0x1b8 = 0;
            } while (++it != e);
        }
    }
    virtual int get_particle_system_by_tag(int tag)
    {
        int result = -1;
        long n = (long)m_particle_systems.size();
        for (long i = 0; i != n; i++)
            if (m_particle_systems[i]->m_tag == tag)
                result = (int)i;
        return result;
    }

    // The campaign-map sun frame: the scene's lights are gathered around the
    // entity's bounding sphere (a directional light contributes its direction,
    // a point light the normalised direction to the entity), each weighted by
    // its colour, and the weighted sum is rebuilt into an orthonormal frame
    // whose origin is pushed along its up axis by the entity's shadow scale.
    // WBRE_EQUIV _ZN19rglStrategic_entity13get_sun_frameER15rglMatrix_frameR7rglVec3: identical light accumulation, colour clamps, up/side/forward rebuild (the three isnan-guarded normalisations in the same order) and origin push; only codegen differs -- the target stores the origin as two qwords, keeps its zero vector in xmm7 behind a 0x70 frame and reloads the lights cursor around each sqrtf call, while ours stores the four components individually behind a 0x50 frame
    void get_sun_frame(rglMatrix_frame &frame, rglVec3 &sun)
    {
        rglMatrix_frame const &ini = initial_frame;
        rglVec3 const &c = f_f4;
        rglVec3 p;
        p.x = c.z * ini.rot_u.x + (c.y * ini.rot_f.x + c.x * ini.rot_s.x) + ini.o.x;
        p.y = c.z * ini.rot_u.y + (c.y * ini.rot_f.y + c.x * ini.rot_s.y) + ini.o.y;
        p.z = c.z * ini.rot_u.z + (c.y * ini.rot_f.z + c.x * ini.rot_s.z) + ini.o.z;
        p.w = 0.0f;
        memcpy(&frame.o, &p, sizeof(rglVec3));
        sun.x = 0.0f;
        sun.y = 0.0f;
        sun.z = 0.0f;

        float wx = 0.0f, wy = 0.0f, wz = 0.0f;
        std::vector<rglLight *> &lights = m_scene->lights();
        for (size_t i = 0; i < lights.size(); i++)
        {
            rglLight *light = lights[i];
            float dx, dy, dz, scale;
            if (light->m_type == 2 && (light->m_flags & 1) == 0)
            {
                dx = light->m_direction.x * 0.33f;
                dy = light->m_direction.y * 0.33f;
                dz = light->m_direction.z * 0.33f;
                scale = 1.0f;
            }
            else
            {
                float ex = ini.o.x - light->m_position.x;
                float ey = ini.o.y - light->m_position.y;
                float ez = ini.o.z - light->m_position.z;
                float len2 = ex * ex + ey * ey + ez * ez;
                float len = std::isnan(len2) ? sqrtf(len2) : sqrtf(len2);
                if (len > 1e-10f)
                {
                    float inv = 1.0f / len;
                    dx = ex * inv * 0.33f;
                    dy = ey * inv * 0.33f;
                    dz = ez * inv * 0.33f;
                }
                else
                {
                    dx = 0.0f;
                    dy = 0.33f;
                    dz = 0.0f;
                }
                scale = 1.0f / (len * len);
            }
            float cx = light->m_color.x, cy = light->m_color.y, cz = light->m_color.z;
            sun.x = cx * scale + sun.x;
            sun.y = cy * scale + sun.y;
            sun.z = cz * scale + sun.z;
            float w = cy + cx + cz;
            wx = wx + dx * w;
            wy = wy + dy * w;
            wz = wz + dz * w;
        }

        if (sun.x > 0.95f)
            sun.x = 0.95f;
        if (sun.y > 0.95f)
            sun.y = 0.95f;
        if (sun.z > 0.95f)
            sun.z = 0.95f;

        float len2 = wx * wx + wy * wy + wz * wz;
        float len = std::isnan(len2) ? sqrtf(len2) : sqrtf(len2);
        float ux, uy, uz, side_z;
        if (len > 1e-10f)
        {
            float inv = 1.0f / len;
            ux = -(wx * inv);
            uy = -(wy * inv);
            uz = wz * inv;
            side_z = uy * 0.0f - ux * 0.0f;
        }
        else
        {
            ux = -0.0f;
            uy = -1.0f;
            uz = 0.0f;
            side_z = 0.0f;
        }

        // A light pointing steeply down is flipped so the frame keeps a usable
        // side axis; anything else gets the minimum tilt.
        float tilt;
        if (!(uz > -0.1f))
        {
            uz = -uz;
            tilt = uz * 0.0f;
        }
        else
        {
            tilt = 0.0f;
            uz = 0.1f;
        }

        frame.rot_u.x = ux;
        frame.rot_u.y = uy;
        frame.rot_u.z = uz;
        rglVec3 side;
        side.x = tilt - uy;
        side.y = ux - tilt;
        side.z = side_z;
        frame.rot_s = side;

        len2 = side.y * side.y + side.x * side.x + side.z * side.z;
        len = std::isnan(len2) ? sqrtf(len2) : sqrtf(len2);
        if (len > 1e-10f)
        {
            float inv = 1.0f / len;
            frame.rot_s.x = side.x * inv;
            frame.rot_s.y = side.y * inv;
            frame.rot_s.z = side.z * inv;
        }
        else
        {
            frame.rot_s.x = 0.0f;
            frame.rot_s.y = 1.0f;
            frame.rot_s.z = 0.0f;
        }

        rglVec3 fwd;
        fwd.x = frame.rot_u.y * frame.rot_s.z - frame.rot_u.z * frame.rot_s.y;
        fwd.y = frame.rot_u.z * frame.rot_s.x - frame.rot_u.x * frame.rot_s.z;
        fwd.z = frame.rot_u.x * frame.rot_s.y - frame.rot_u.y * frame.rot_s.x;
        len2 = fwd.x * fwd.x + fwd.y * fwd.y + fwd.z * fwd.z;
        len = std::isnan(len2) ? sqrtf(len2) : sqrtf(len2);
        if (len > 1e-10f)
        {
            float inv = 1.0f / len;
            frame.rot_f.x = fwd.x * inv;
            frame.rot_f.y = fwd.y * inv;
            frame.rot_f.z = fwd.z * inv;
        }
        else
        {
            frame.rot_f.x = 0.0f;
            frame.rot_f.y = 1.0f;
            frame.rot_f.z = 0.0f;
        }

        float d = f_d0;
        frame.o.x = frame.rot_u.x * d + frame.o.x;
        frame.o.y = frame.rot_u.y * d + frame.o.y;
        frame.o.z = frame.rot_u.z * d + frame.o.z;
    }

    // physics body and particle systems.
    void apply_body_movement(float const &dt);

    // WBRE_EQUIV _ZN19rglStrategic_entity4tickEf: same guards (composite-shape moveable optimisation, 0x800000/frame_changed gate, unit-scale split, radius growth, physics active refresh, frame_changed -> apply_body_movement), the same stores and call order; only codegen differs -- the target devirtualises radius()/set_radius()/frame_changed()/box_max()/box_min() behind vtable guards and keeps the shape pointer in rbp, the particle-system loop tests != while the mesh loops test <, and it pushes 4 callee-saved registers instead of 6
    // Advances the entity one frame: scales the collision shape's frame by the
    // entity scale (composite shapes skip it unless they ask for movement or
    // the frame changed), refreshes the bounding box from the shape, ticks the
    // particle systems (growing the entity radius to cover each system's own
    // radius), ticks the skeleton and every mesh's particle systems, refreshes
    // the physics active flag, applies body movement when the frame changed,
    // and copies the initial frame into the current one.
    virtual void tick(float dt)
    {
        rglBody_part *shape = (rglBody_part *)f_a8;
        if (shape)
        {
            if (shape->body_type() != 3 || rgl_disable_moveable_flag_optimization != 0 ||
                rgl_config.edit_mode != 0 || (shape->flags & 0x8e0000) != 0)
            {
                if ((shape->flags & 0x800000) == 0 || frame_changed())
                {
                    if (m_scale.x == 1.0f && m_scale.y == 1.0f && m_scale.z == 1.0f)
                        shape->set_frame(initial_frame);
                    else
                    {
                        rglMatrix_frame frame = initial_frame;
                        rglVec3 inv;
                        inv.x = 1.0f / m_scale.x;
                        inv.y = 1.0f / m_scale.y;
                        inv.z = 1.0f / m_scale.z;
                        frame.apply_scale_local(inv);
                        shape->set_frame(frame);
                    }
                }
            }
            m_box_max = *shape->box_max();
            m_box_min = *shape->box_min();
        }
        std::vector<rglParticle_system *>::iterator it = m_particle_systems.begin();
        while (it != m_particle_systems.end())
        {
            rglParticle_system *ps = *it;
            ps->tick(dt, initial_frame);
            const float *r = radius();
            if (!(ps->f_0x1c0 > *r))
            {
                ++it;
                continue;
            }
            set_radius(ps->f_0x1c0, true);
            ++it;
        }
        if (body)
            ((rglSkeleton *)body)->tick(this, dt, initial_frame);
        for (std::vector<rglMesh *>::iterator mit = meshes.begin(); mit < meshes.end(); ++mit)
            (*mit)->tick_particle_systems(this, dt, initial_frame);
        for (std::vector<rglMeta_mesh *>::iterator mit = meta_meshes.begin(); mit < meta_meshes.end(); ++mit)
            (*mit)->tick_particle_systems(this, dt, initial_frame);
        if (f_159 && !f_171 && !f_172 && physics_entity && rgl_physics_manager.f_30 != 0)
            f_158 = ((hkpEntity *)physics_entity)->isActive() != 0;
        if (frame_changed())
            apply_body_movement(dt);
        f_172 = f_171;
        f_171 = false;
        current_frame = initial_frame;
        if (f_2f0 && f_1d8 == 0)
        {
            rgl_rm.return_render_target_material(f_2f0);
            f_2f0 = 0;
        }
        f_330 = 0;
        f_1d8 = 0;
    }

    // Moves the entity onto the entity it follows: its position is expressed in
    // the follower's frame (with the follower's scale divided out) and written
    // back into the initial frame when it moved, marking the frame changed.
    // WBRE_EQUIV _ZN19rglStrategic_entity8pre_tickERKf: same guards (follower, frame_changed, dt > 0), the same scale == 1 split and the same two frame transforms in the same order; only codegen differs -- GCC 5.4 inlines transform_to_local in both branches and calls the weak transform_to_parent copy only in the unit-scale one, while the target inlines the unit-scale local transform behind a call, and the follower's virtual frame_changed() is devirtualised against the base copy with a runtime test here
    virtual void pre_tick(const float &dt)
    {
        rglEntity *follower = m_move_on;
        if (!follower || !follower->frame_changed())
            return;
        if (!(dt > 0.0f))
            return;

        rglVec3 const &pos = initial_frame.o;
        rglVec3 const &scale = follower->m_scale;
        rglVec3 p;
        if (scale.x == 1.0f && scale.y == 1.0f && scale.z == 1.0f)
        {
            p = follower->initial_frame.transform_to_parent(follower->current_frame.transform_to_local(pos));
        }
        else
        {
            rglVec3 inv;
            inv.x = 1.0f / scale.x;
            inv.y = 1.0f / scale.y;
            inv.z = 1.0f / scale.z;
            rglMat3 local = follower->current_frame;
            local.apply_scale_local(inv);
            rglVec3 d = pos - follower->current_frame.o;
            rglVec3 v;
            v.x = local.rot_s.x * d.x + local.rot_s.y * d.y + local.rot_s.z * d.z;
            v.y = local.rot_f.x * d.x + local.rot_f.y * d.y + local.rot_f.z * d.z;
            v.z = local.rot_u.x * d.x + local.rot_u.y * d.y + local.rot_u.z * d.z;
            rglMat3 world = follower->initial_frame;
            world.apply_scale_local(inv);
            rglVec3 const &o = follower->initial_frame.o;
            p.x = world.rot_s.x * v.x + world.rot_f.x * v.y + world.rot_u.x * v.z + o.x;
            p.y = world.rot_s.y * v.x + world.rot_f.y * v.y + world.rot_u.y * v.z + o.y;
            p.z = world.rot_s.z * v.x + world.rot_f.z * v.y + world.rot_u.z * v.z + o.z;
        }
        if (p.x != pos.x || p.y != pos.y || p.z != pos.z)
        {
            initial_frame.o = p;
            f_171 = true;
        }
    }

    // WBRE_EQUIV _ZN19rglStrategic_entity20add_static_body_partEP12rglBody_part15rglMatrix_frameb: identical body_parts push (same inlined fast path), virtual set_entity_id, the same two normalisations and cross products in the same order and the same add_body call; only codegen differs -- GCC 5.4 inlines _M_emplace_back_aux's growth path here instead of calling the weak copy (+232B) and keeps the flag/this in different callee-saved registers
    // Adds a static collision body part: the frame's side/forward axes are
    // re-orthogonalised (the forward axis is normalised, the side axis the
    // normalised cross of it with the up axis, the up axis the cross of those)
    // before the part is handed to the scene, which returns the physics entity.
    virtual void add_static_body_part(rglBody_part *part, rglMatrix_frame frame, bool flag)
    {
        body_parts.push_back(part);
        part->set_entity_id(m_index);

        float len2 =
            frame.rot_f.y * frame.rot_f.y + frame.rot_f.x * frame.rot_f.x + frame.rot_f.z * frame.rot_f.z;
        float len = std::isnan(len2) ? sqrtf(len2) : sqrtf(len2);
        if (len > 0.0f)
        {
            float inv = 1.0f / len;
            frame.rot_f.x *= inv;
            frame.rot_f.y *= inv;
            frame.rot_f.z *= inv;
        }
        else
        {
            frame.rot_f.x = 0.0f;
            frame.rot_f.y = 1.0f;
            frame.rot_f.z = 0.0f;
        }

        float sx = frame.rot_f.y * frame.rot_u.z - frame.rot_f.z * frame.rot_u.y;
        float sy = frame.rot_f.z * frame.rot_u.x - frame.rot_f.x * frame.rot_u.z;
        float sz = frame.rot_f.x * frame.rot_u.y - frame.rot_f.y * frame.rot_u.x;

        len2 = sy * sy + sx * sx + sz * sz;
        len = std::isnan(len2) ? sqrtf(len2) : sqrtf(len2);
        if (len > 0.0f)
        {
            float inv = 1.0f / len;
            sx *= inv;
            sy *= inv;
            sz *= inv;
        }
        else
        {
            sx = 0.0f;
            sy = 1.0f;
            sz = 0.0f;
        }

        frame.rot_s.x = sx;
        frame.rot_s.y = sy;
        frame.rot_s.z = sz;
        frame.rot_u.x = frame.rot_f.z * sy - frame.rot_f.y * sz;
        frame.rot_u.y = frame.rot_f.x * sz - frame.rot_f.z * sx;
        frame.rot_u.z = frame.rot_f.y * sx - sy * frame.rot_f.x;

        physics_entity = m_scene->add_body(part, frame, flag);
        if (part->flags & 0x20000)
            f_159 = true;
    }
};

#endif
