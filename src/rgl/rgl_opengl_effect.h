// Reconstructed rglOpenGL_effect: a GLSL effect (shaders + techniques). It owns
// three std::map<std::string, unsigned int> tables (pinned to the disassembly at
// 0x08/0x38/0x68) and four std::map<std::string, std::vector<GLSLConstantMap>>
// tables (0x2f0/0x320/0x350/0x380). Release() frees the GL objects named by the
// three int maps; the destructor additionally frees the four constant maps.
// Diagnostic methods use only their arguments.

#ifndef WBRE_RGL_OPENGL_EFFECT_H
#define WBRE_RGL_OPENGL_EFFECT_H

#include "../../include/rgl_math.h"

#include <map>
#include <string>
#include <vector>

struct GLSLConstantMap
{
};

enum rglOpenGL_effect_type
{
    RGL_OPENGL_EFFECT_DEFAULT = 0,
    RGL_OPENGL_EFFECT_POSTFX = 1,
    RGL_OPENGL_EFFECT_EARLYZ = 2,
    RGL_OPENGL_EFFECT_3 = 3,
};

class rglOpenGL_effect
{
  public:
    rglOpenGL_effect(rglOpenGL_effect_type type);
    void check_for_compile_errors(const char *name, unsigned int shader);
    void check_for_linking_errors(const char *vs_name, const char *fs_name, unsigned int program);
    void dump_glsl_to_file(const char *name, const char *data);
    char *load_glsl_from_file(const char *filename);
    void Release();
    int GetTechniqueByName(char const *name);
    int get_attrib_location(int index);
    ~rglOpenGL_effect();

    // Script shader parameters (defined elsewhere; only called from here).
    void SetScriptShaderParam(char const *name, int value);
    void SetScriptShaderParam(char const *name, float value);
    void SetScriptShaderParam(char const *name, rglMatrix_frame *matrix);
    void SetScriptShaderParam(char const *name, rglVec3 const &vec);

    void load_techniques_xml(rglOpenGL_effect_type type);

  private:
    int m_type;                                       // 0x00
    std::map<std::string, unsigned int> m_vs_shaders; // 0x08
    std::map<std::string, unsigned int> m_fs_shaders; // 0x38
    std::map<std::string, unsigned int> m_programs;   // 0x68
    char pad_mid_[0x128 - 0x98];                      // 0x98

  public:
    float m_at_0x128;            // 0x128
    char pad_12c[0x150 - 0x12c]; // 0x12c
    float m_at_0x150;            // 0x150

  private:
    char pad_154[0x2f0 - 0x154];                                   // 0x154
    std::map<std::string, std::vector<GLSLConstantMap> > m_vmap_1; // 0x2f0
    std::map<std::string, std::vector<GLSLConstantMap> > m_vmap_2; // 0x320
    std::map<std::string, std::vector<GLSLConstantMap> > m_vmap_3; // 0x350
    std::map<std::string, std::vector<GLSLConstantMap> > m_vmap_4; // 0x380
    char *m_attrib_cache;     // 0x3b0 per-material attribute cache records (stride 0x24)
    int m_attrib_cache_index; // 0x3b8
    int m_3bc;                // 0x3bc GL program
};

#endif
