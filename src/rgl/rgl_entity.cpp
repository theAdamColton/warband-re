// rglEntity out-of-line methods. See rgl_entity.h for the layout.

#include "rgl_entity.h"

#include "rgl_gl_common.h"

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
                float dy = position.y - camera.y;
                float dx = position.x - camera.x;
                float dz = position.z - camera.z;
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

// WBRE_WIP _ZNK9rglEntity20has_animated_textureEv: loop compare operands are swapped in the first mesh loop and the type-9 body loops get aligned (original: unaligned)
bool rglEntity::has_animated_texture() const
{
    if (::has_animated_texture(meshes, meta_meshes))
        return true;
    if (entity_type() == 9 && body)
        return ::has_animated_texture(body->meshes, body->meta_meshes);
    return false;
}
