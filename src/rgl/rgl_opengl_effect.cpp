// Reconstructed rglOpenGL_effect diagnostic methods.

#include <cstdio>
#include <new>

#include "rgl_opengl_effect.h"
#include "rgl_graphics_context.h"

rglOpenGL_effect::rglOpenGL_effect(rglOpenGL_effect_type type)
{
    load_techniques_xml(type);
}

void rglOpenGL_effect::check_for_compile_errors(const char *name, unsigned int shader)
{
    int result;
    (*__glewGetShaderiv)(shader, 0x8b81, &result);
    if (result == 0)
    {
        int log_length = 0;
        (*__glewGetShaderiv)(shader, 0x8b84, &log_length);
        if (log_length > 1)
        {
            char *log = new char[log_length];
            (*__glewGetShaderInfoLog)(shader, log_length, 0, log);
            rgl_warning("Shader compiling error on %s \n%s\n", name, log);
            delete[] log;
        }
        rgl_gc.delete_shader(shader);
    }
}

void rglOpenGL_effect::check_for_linking_errors(const char *vs_name, const char *fs_name,
                                                unsigned int program)
{
    int result;
    (*__glewGetProgramiv)(program, 0x8b82, &result);
    if (result == 0)
    {
        int log_length = 0;
        (*__glewGetProgramiv)(program, 0x8b84, &log_length);
        if (log_length > 1)
        {
            char *log = new char[log_length];
            (*__glewGetProgramInfoLog)(program, log_length, 0, log);
            rgl_warning("Shader linking error on VS:%s and FS:%s \n%s\n", vs_name, fs_name, log);
            delete log;
        }
        rgl_gc.delete_program(program);
    }
}

void rglOpenGL_effect::dump_glsl_to_file(const char *name, const char *data)
{
    _IO_FILE *stream = fcaseopen(name, "w");
    if (stream == NULL)
        return;
    fputs(data, stream);
    fclose(stream);
}

void rglOpenGL_effect::Release()
{
    for (std::map<std::string, unsigned int>::iterator it = m_programs.begin(); it != m_programs.end(); ++it)
        rgl_gc.delete_program(it->second);
    m_programs.clear();

    for (std::map<std::string, unsigned int>::iterator it = m_vs_shaders.begin(); it != m_vs_shaders.end();
         ++it)
        rgl_gc.delete_shader(it->second);
    m_vs_shaders.clear();

    for (std::map<std::string, unsigned int>::iterator it = m_fs_shaders.begin(); it != m_fs_shaders.end();
         ++it)
        rgl_gc.delete_shader(it->second);
    m_fs_shaders.clear();
}
