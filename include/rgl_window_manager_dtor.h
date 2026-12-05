// rglWindow_manager's destructor: it must inline ~rglMeta_mesh (the 32 embedded
// meta meshes), so it lives in its own header - rgl_mesh_lod.h pulls in the
// resource manager and, through it, the D3D surface types, which most contexts
// that include rgl_window_manager.h for the layout must not see.

#ifndef WBRE_RGL_WINDOW_MANAGER_DTOR_H
#define WBRE_RGL_WINDOW_MANAGER_DTOR_H

#include "rgl_window_manager.h"
#include "../src/rgl/rgl_mesh_lod.h"

// The destructor's first three statements: the flag byte (0x61) of each of the
// three embedded render contexts, which makes their cleanup idempotent.
// WBRE_EQUIV _ZN17rglWindow_managerD1Ev: same flags, then the same member teardown in the same
// order (tutorial text, ping mesh, message vector, the two message arrays, the 32 embedded
// meshes, the 32 meta meshes with the inlined ~rglMeta_mesh, the four meshes, the overlay lines,
// the three render contexts and the popup buffer); only register allocation differs (the target
// keeps `this` in rbx and spills it to [rsp+8], GCC 5.4 here keeps it in r12 and spills nothing)
// WBRE_EQUIV _ZN17rglWindow_managerD2Ev: same as D1 (same address, same body)
inline rglWindow_manager::~rglWindow_manager()
{
    m_render_context_050.m_flag = true;
    m_render_context_370.m_flag = true;
    m_render_context_690.m_flag = true;
}

#endif
