// Free functions: script shader parameters.

#include <map>
#include <string>

#include "../rgl/rgl_gl_common.h"
#include "../rgl/rgl_opengl_effect.h"
#include "../rgl/rgl_renderer.h"

extern rglOpenGL_effect *g_pEffect;

// WBRE_EQUIV _Z50apply_shader_parameters_from_scripts_render_threadv: identical instruction stream (modulo
// relocations) except the target carries one extra 26-byte exception landing pad (save exception, leave(true),
// _Unwind_Resume); our build emits no EH pad for this body, everything else matches byte for byte.
void apply_shader_parameters_from_scripts_render_thread()
{
    rgl_renderer.shader_script_params_cs.enter(true);

    std::map<std::string, int> &int_params = rgl_renderer.m_shader_script_params_int;
    for (std::map<std::string, int>::iterator it = int_params.begin(); it != int_params.end(); ++it)
        g_pEffect->SetScriptShaderParam(it->first.c_str(), it->second);
    int_params.clear();

    std::map<std::string, float> &float_params = rgl_renderer.m_shader_script_params_float;
    for (std::map<std::string, float>::iterator it = float_params.begin(); it != float_params.end(); ++it)
        g_pEffect->SetScriptShaderParam(it->first.c_str(), it->second);
    float_params.clear();

    std::map<std::string, rglVec3> &vec3_params = rgl_renderer.m_shader_script_params_vec3;
    for (std::map<std::string, rglVec3>::iterator it = vec3_params.begin(); it != vec3_params.end(); ++it)
        g_pEffect->SetScriptShaderParam(it->first.c_str(), it->second);
    vec3_params.clear();

    std::map<std::string, rglMatrix_frame> &frame_params = rgl_renderer.m_shader_script_params_frame;
    for (std::map<std::string, rglMatrix_frame>::iterator it = frame_params.begin(); it != frame_params.end();
         ++it)
        g_pEffect->SetScriptShaderParam(it->first.c_str(), &it->second);
    frame_params.clear();

    rgl_renderer.shader_script_params_cs.leave(true);
}
