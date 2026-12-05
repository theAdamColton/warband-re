// rglParticle_system: out-of-line methods.

#include "rgl_particle_system.h"

#include <math.h>

#include "rgl_entity.h"
#include "rgl_gl_common.h"
#include "rgl_render_context.h"
#include "rgl_scene.h"

static void particle_start_up_impl(rglParticle_system *sys, rglParticle &p);

// Local definition matching the global module_ini_options; only the flag at
// 0x1b0 is needed by this TU.
struct Module_ini_options
{
    char pad_[0x1b0];
    int m_at_0x1b0; // 0x1b0 particle flag
};
extern Module_ini_options module_ini_options;

void rglParticle_system::start_up_particle(rglParticle &p)
{
    if (m_0x104)
        return;
    particle_start_up_impl(this, p);
}

// Emits every particle of the system into the system's particle mesh. The frame
// is built from the camera direction and the system's up axis (side = normalised
// cross(cam_dir, up), forward = cross(up, side)); the mesh is looked up on first
// use and the emit loop stops once the mesh holds more than its share of
// vertices.
// WBRE_EQUIV _ZN18rglParticle_system6renderEP17rglRender_context: identical guards, frame build (cross/normalise/cross), mesh lookup and emit loop; the target keeps this in r13 with a shared epilogue and spills the two vectors to stack slots, ours differs only in register allocation and branch layout (709 vs 676 bytes)
void rglParticle_system::render(rglRender_context *ctx)
{
    rglScene *sc = ctx->scene();
    if (sc == 0)
        return;
    long long span = (long long)m_data_end - (long long)m_data;
    if ((unsigned long long)((span >> 2) * 0x8f5c28f5c28f5c29LL) == 0)
        return;
    if (rgl_config.m_at_0x28 == 0 && module_ini_options.m_at_0x1b0 == 0)
        return;
    if (m_mesh == 0)
        m_mesh = sc->get_particle_mesh_with_material(reinterpret_cast<rglMaterial *>(m_entity));

    rglMatrix_frame frame;
    rglVec3 const &cam_dir = sc->m_at_0x3b0;
    rglVec3 &side = frame.rot_s;
    rglVec3 &forward = frame.rot_f;

    side.x = cam_dir.y * m_u.z - cam_dir.z * m_u.y;
    side.y = cam_dir.z * m_u.x - cam_dir.x * m_u.z;
    side.z = cam_dir.x * m_u.y - cam_dir.y * m_u.x;

    float len = sqrtf(side.x * side.x + side.y * side.y + side.z * side.z);
    if (len > 1e-10f)
    {
        float inv = 1.0f / len;
        side.x *= inv;
        side.y *= inv;
        side.z *= inv;
    }
    else
    {
        side.x = 0.0f;
        side.y = 1.0f;
        side.z = 0.0f;
    }

    forward.x = m_u.y * side.z - side.y * m_u.z;
    forward.y = m_u.z * side.x - side.z * m_u.x;
    forward.z = m_u.x * side.y - side.x * m_u.y;

    rglParticle *const q_end = reinterpret_cast<rglParticle *>(m_data_end);
    rglParticle *q = reinterpret_cast<rglParticle *>(m_data);
    while (q != q_end)
    {
        rglMesh_vertex const *const vb = &*m_mesh->mesh_vertices.begin();
        rglMesh_vertex const *const ve = &*m_mesh->mesh_vertices.end();
        long long vspan = (long long)ve - (long long)vb;
        if ((unsigned long long)((vspan >> 3) * 0xaaaaaaaaaaaaaaabLL) > 0x3e7fULL)
            return;
        add_particle_to_mesh(*q, frame, m_mesh, sc->m_at_0x3c0);
        ++q;
    }
}