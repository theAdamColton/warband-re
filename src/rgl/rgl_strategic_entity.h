// rglStrategic_entity: a scene entity with particle systems and body parts.
// Only the layout needed by reconstructed callers is declared here.

#ifndef WBRE_RGL_STRATEGIC_ENTITY_H
#define WBRE_RGL_STRATEGIC_ENTITY_H

#include "../../include/agent.h"
#include "rgl_entity.h"
#include "rgl_particle_system.h"

class rglBody_part;

class rglStrategic_entity : public rglEntity
{
  public:
    virtual ~rglStrategic_entity();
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
    virtual void add_static_body_part(rglBody_part *part, rglMatrix_frame frame, bool flag);
};

#endif
