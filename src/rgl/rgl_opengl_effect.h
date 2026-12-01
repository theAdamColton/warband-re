// Reconstructed rglOpenGL_effect: a GLSL effect (shaders + techniques). Only the
// diagnostic methods are reconstructed; they use their arguments and not any
// member, so the class body is kept empty.

#ifndef WBRE_RGL_OPENGL_EFFECT_H
#define WBRE_RGL_OPENGL_EFFECT_H

class rglOpenGL_effect
{
  public:
    void check_for_compile_errors(const char *name, unsigned int shader);
    void check_for_linking_errors(const char *vs_name, const char *fs_name, unsigned int program);
    void dump_glsl_to_file(const char *name, const char *data);
};

#endif
