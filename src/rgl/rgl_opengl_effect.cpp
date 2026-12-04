// Reconstructed rglOpenGL_effect diagnostic methods.

#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <new>
#include <string>

#include "rgl_opengl_effect.h"
#include "rgl_graphics_context.h"
#include "rgl_gl_common.h"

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

char *rglOpenGL_effect::load_glsl_from_file(const char *filename)
{
    char *data;
    std::ifstream file(filename);
    if (!file)
    {
        rgl_warning("Could not open file: %s\n", filename);
        data = NULL;
    }
    else
    {
        std::string contents((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
        data = new char[contents.size() + 1];
        strcpy(data, contents.c_str());
        file.close();
    }
    return data;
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

// WBRE_EQUIV _ZN16rglOpenGL_effect19get_attrib_locationEi: same cached/direct attribute-name lookups; GCC lays the two duplicate switch bodies out in a different case order and reassociates the cache entry address (register allocation/scheduling differ)
int rglOpenGL_effect::get_attrib_location(int index)
{
    if (m_type == 0)
    {
        if ((unsigned int)index > 8)
            return -1;
        switch (index)
        {
        case 7:
            if (*(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xe8) == -2)
                *(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xe8) =
                    (*__glewGetAttribLocation)(m_3bc, "inBlendWeight");
            return *(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xe8);
        case 6:
            if (*(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xe4) == -2)
                *(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xe4) =
                    (*__glewGetAttribLocation)(m_3bc, "inBinormal");
            return *(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xe4);
        case 5:
            if (*(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xe0) == -2)
                *(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xe0) =
                    (*__glewGetAttribLocation)(m_3bc, "inTangent");
            return *(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xe0);
        case 4:
            if (*(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xdc) == -2)
                *(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xdc) =
                    (*__glewGetAttribLocation)(m_3bc, "inTexCoord");
            return *(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xdc);
        case 3:
            if (*(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xd8) == -2)
                *(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xd8) =
                    (*__glewGetAttribLocation)(m_3bc, "inColor1");
            return *(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xd8);
        case 2:
            if (*(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xd4) == -2)
                *(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xd4) =
                    (*__glewGetAttribLocation)(m_3bc, "inColor0");
            return *(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xd4);
        case 1:
            if (*(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xd0) == -2)
                *(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xd0) =
                    (*__glewGetAttribLocation)(m_3bc, "inNormal");
            return *(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xd0);
        case 0:
            if (*(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xcc) == -2)
                *(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xcc) =
                    (*__glewGetAttribLocation)(m_3bc, "inPosition");
            return *(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xcc);
        case 8:
            if (*(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xec) == -2)
                *(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xec) =
                    (*__glewGetAttribLocation)(m_3bc, "inBlendIndices");
            return *(int *)(m_attrib_cache + (long)m_attrib_cache_index * 0x24 + 0xec);
        }
        return -1;
    }
    if ((unsigned int)index > 8)
        return -1;
    switch (index)
    {
    case 7:
        return (*__glewGetAttribLocation)(m_3bc, "inBlendWeight");
    case 6:
        return (*__glewGetAttribLocation)(m_3bc, "inBinormal");
    case 5:
        return (*__glewGetAttribLocation)(m_3bc, "inTangent");
    case 4:
        return (*__glewGetAttribLocation)(m_3bc, "inTexCoord");
    case 3:
        return (*__glewGetAttribLocation)(m_3bc, "inColor1");
    case 2:
        return (*__glewGetAttribLocation)(m_3bc, "inColor0");
    case 1:
        return (*__glewGetAttribLocation)(m_3bc, "inNormal");
    case 0:
        return (*__glewGetAttribLocation)(m_3bc, "inPosition");
    case 8:
        return (*__glewGetAttribLocation)(m_3bc, "inBlendIndices");
    }
    return -1;
}
