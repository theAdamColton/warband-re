// Reconstructed rglOpenGL_effect: a GLSL effect (shaders + techniques). It owns
// three std::map<std::string, unsigned int> tables (pinned to the disassembly at
// 0x08/0x38/0x68) and four std::map<std::string, std::vector<GLSLConstantMap>>
// tables (0x2f0/0x320/0x350/0x380). Release() frees the GL objects named by the
// three int maps; the destructor additionally frees the four constant maps.
// Diagnostic methods use only their arguments.

#ifndef WBRE_RGL_OPENGL_EFFECT_H
#define WBRE_RGL_OPENGL_EFFECT_H

#include <map>
#include <string>
#include <vector>

struct GLSLConstantMap
{
};

class rglOpenGL_effect
{
  public:
    void check_for_compile_errors(const char *name, unsigned int shader);
    void check_for_linking_errors(const char *vs_name, const char *fs_name, unsigned int program);
    void dump_glsl_to_file(const char *name, const char *data);
    void Release();
    ~rglOpenGL_effect();

  private:
    char pad_[0x08];                                               // 0x00
    std::map<std::string, unsigned int> m_vs_shaders;              // 0x08
    std::map<std::string, unsigned int> m_fs_shaders;              // 0x38
    std::map<std::string, unsigned int> m_programs;                // 0x68
    char pad_mid_[0x258];                                          // 0x98
    std::map<std::string, std::vector<GLSLConstantMap> > m_vmap_1; // 0x2f0
    std::map<std::string, std::vector<GLSLConstantMap> > m_vmap_2; // 0x320
    std::map<std::string, std::vector<GLSLConstantMap> > m_vmap_3; // 0x350
    std::map<std::string, std::vector<GLSLConstantMap> > m_vmap_4; // 0x380
};

#endif
