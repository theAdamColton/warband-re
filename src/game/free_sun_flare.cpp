// Free functions: the sun-flare render frame (the rglRenderer::get_world_matrix
// fallback for records that are neither type 0 nor type 2).

#include "../../include/mission.h"
#include "../rgl/rgl_light.h"
#include "../rgl/rgl_renderer.h"
#include "../rgl/rgl_scene.h"
#include "../rgl/rgl_vec4_to_argb.h"

// One loaded skybox (0x170 bytes); only the sun-flare factor at 0xa4 is used.
struct Skybox_flare_entry
{
    char pad_0[0xa4];
    float f_a4;
    char pad_a8[0x170 - 0xa8];
};

extern Skybox_flare_entry *skyboxes;

// Builds the sun-flare billboard frame: the forward axis is the scene's first
// light direction (camera position offset back along it by 500), the basis is
// re-orthonormalised, and the colour/scale follow how directly the light hits
// the view's up axis.
// WBRE_EQUIV _Z23update_sun_flare_entityPK17rglRender_contextP15rglMatrix_framePN7rglMesh23rglRender_rec_copy_dataE: identical logic (same light-direction frame build, ortogonalize call, dot/t clamp with matching NaN branch behaviour, sky factor clamp(v,0,1) with matching NaN/-0 folds, argb colour with the known b>255 vs b>254 helper fold, and the nine-axis scale); GCC differs only in codegen: register allocation, 0x20 vs 0x48 frame, inlined rgl_vec4_to_argb, and scheduling.
__attribute__((stack_protect)) void update_sun_flare_entity(const rglRender_context *ctx,
                                                            rglMatrix_frame *frame,
                                                            rglMesh::rglRender_rec_copy_data *data)
{
    Mission *mission = cur_mission;
    rglLight *sun = *mission->scene->lights().begin();
    const rglVec3 &dir = sun->m_direction;

    frame->o.x = ctx->m_camera_pos.x - dir.x * 500.0f;
    frame->o.y = ctx->m_camera_pos.y - dir.y * 500.0f;
    frame->o.z = ctx->m_camera_pos.z - dir.z * 500.0f;
    *reinterpret_cast<rglVec3 *>(&frame->rot_f) = dir;
    frame->rot_u.x = 0.0f;
    frame->rot_u.y = 0.0f;
    frame->rot_u.z = 1.0f;
    ((rglMat3 &)*frame).ortogonalize();

    float dot = dir.x * ctx->m_proj.rot_u.x + dir.y * ctx->m_proj.rot_u.y + dir.z * ctx->m_proj.rot_u.z;
    float t = (dot - 0.3f) / 0.7f;
    float sq;
    if (0.0f > t)
        sq = 0.0f;
    else if (!(1.0f <= t))
        sq = t * t;
    else
        sq = 1.0f;

    Skybox_flare_entry &sky = skyboxes[mission->skybox_no];
    float v = 1.0f - 150.0f / mission->skybox_fade;
    float factor = (v < 0.0f) ? 0.0f : ((1.0f < v) ? 1.0f : v);
    float c = sky.f_a4 * sq * ctx->m_sun_visibility * factor;

    rglVec3 col;
    col.x = c * 1.1f;
    col.y = c;
    col.z = c * 0.8f;
    col.w = 1.0f;
    data->color = rgl_vec4_to_argb(col) | 0xff000000u;

    if (col.z != 0.0f || col.x != 0.0f || col.y != 0.0f)
    {
        float s = (sq * sq * 5.0f + 2.0f) * 50.0f * sky.f_a4;
        frame->rot_f.x *= s;
        frame->rot_f.y *= s;
        frame->rot_f.z *= s;
        frame->rot_s.x *= s;
        frame->rot_s.y *= s;
        frame->rot_s.z *= s;
        frame->rot_u.x *= s;
        frame->rot_u.y *= s;
        frame->rot_u.z = s * frame->rot_u.z;
    }
}