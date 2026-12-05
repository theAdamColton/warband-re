// rglSkeleton_model, rglSkeleton_anim, rglHLSLTechnique: GPU resources.

#ifndef WBRE_RGL_SHADER_EXTRA_H
#define WBRE_RGL_SHADER_EXTRA_H

#include "rgl_entity.h"
#include "rgl_io.h"
#include "rgl_opengl_effect.h"
#include "rgl_resource.h"
#include "rgl_resource_manager.h"
#include "../../include/agent.h"

class rglOpenGL_effect;

void rgl_warning(const char *fmt, ...);

inline void rglShader_stage::read(rglIO_Stream &stream)
{
    stream >> f_0;
    stream >> f_4;
    stream >> f_8;
    stream >> f_c;
}

class rglSkeleton_model : public rglResource
{
  public:
    virtual int resource_type()
    {
        return 7;
    }
    inline ~rglSkeleton_model()
    {
        if (num_bones)
            delete[] bones;
        delete[] m_c0;
    }

    int num_bones; // 0xac bone count for the array below
    char pad_b0[0xb8 - 0xb0];
    rglSkeleton_model_bone *bones; // 0xb8
    float *m_c0;                   // 0xc0
};

#include <vector>

// 0x38 bytes: one skeleton's keyframe arrays inside rglSkeleton_anim (the four
// pointers are the arrays the destructor delete[]s, the rest is float data).
struct rglSkeleton_anim_bones
{
    char *m_key0; // 0x00
    char *m_key1; // 0x08
    char pad_10[0x8];
    char *m_key2; // 0x18
    char *m_key3; // 0x20
    char pad_28[0x10];

    inline ~rglSkeleton_anim_bones()
    {
        if (m_key2)
            delete[] m_key2;
        if (m_key3)
            delete[] m_key3;
        if (m_key0)
            delete[] m_key0;
        if (m_key1)
            delete[] m_key1;
    }
};

class rglSkeleton_anim : public rglResource
{
  public:
    virtual int resource_type()
    {
        return 8;
    }
    inline ~rglSkeleton_anim()
    {
        if (m_at_d0)
            delete[] m_at_d0;
        if (m_at_d8)
            delete[] m_at_d8;
    }

  private:
    char pad_ac[4];                              // 0xac
    std::vector<rglSkeleton_anim_bones> m_bones; // 0xb0
    char pad_c8[8];                              // 0xc8
    char *m_at_d0;                               // 0xd0
    char *m_at_d8;                               // 0xd8
};

class rglHLSLTechnique : public rglResource
{
  public:
    rglHLSLTechnique()
    {
        m_restored = 0;
        m_technique = 0;
        m_shadow_technique = 0;
        m_pre_shaded = 0;
        m_hdr = 0;
        m_alpha_test = 0;
        m_alpha_test_shadow = 0;
        m_flags = 0;
    }
    inline ~rglHLSLTechnique()
    {
        m_technique = 0;
        m_shadow_technique = 0;
        m_pre_shaded = 0;
        m_hdr = 0;
        m_alpha_test = 0;
        m_alpha_test_shadow = 0;
        m_restored = 0;
    }
    virtual int resource_type()
    {
        return 9;
    }
    // WBRE_EQUIV _ZN16rglHLSLTechnique7restoreEP16rglOpenGL_effect: same lookup/fallback sequence and -2 table clear; GCC allocates the two table-clear loops' pointers to different registers (rax/rcx vs rdx/rcx) and reorders some stack-string setup, so loop bodies are byte-shifted though values and calls match
    int restore(rglOpenGL_effect *effect)
    {
        rglString str;
        if (m_restored)
            return 0;
        m_flags = 0;
        int *p = reinterpret_cast<int *>(reinterpret_cast<char *>(this) + 0xcc);
        for (int i = 0; i < 6; ++i)
            for (int j = 0; j < 9; ++j)
                *p++ = -2;
        for (int i = 0; i < 6; ++i)
            for (int j = 0; j < 52; ++j)
                *p++ = -2;
        str = m_name;
        m_technique = effect->GetTechniqueByName(str.char_p());
        if (!m_technique)
        {
            rgl_post_warning_line("Unable to get technique with name %s", str.char_p());
            m_technique =
                reinterpret_cast<rglHLSLTechnique *>(rgl_rm.m_ondemand_textures.front())->m_technique;
        }
        str = m_name;
        str.append("_SHDW");
        m_shadow_technique = effect->GetTechniqueByName(str.char_p());
        if (!m_shadow_technique)
            m_shadow_technique = m_technique;
        str = m_name;
        str.append("_PRESHADED");
        m_pre_shaded = effect->GetTechniqueByName(str.char_p());
        if (!m_pre_shaded)
            m_pre_shaded = m_technique;
        str = m_name;
        str.append("_HDR");
        m_hdr = effect->GetTechniqueByName(str.char_p());
        if (!m_hdr)
            m_hdr = m_technique;
        else
            m_flags |= 1;
        str = m_name;
        str.append("_ALPHATEST");
        m_alpha_test = effect->GetTechniqueByName(str.char_p());
        if (!m_alpha_test)
            m_alpha_test = m_technique;
        str = m_name;
        str.append("_ALPHATESTSHDW");
        m_alpha_test_shadow = effect->GetTechniqueByName(str.char_p());
        if (!m_alpha_test_shadow)
            m_alpha_test_shadow = m_technique;
        m_restored = 1;
        return 0;
    }

  private:
    unsigned char m_restored;  // 0xac
    char pad_ad[3];            // 0xad
    int m_flags;               // 0xb0
    int m_technique;           // 0xb4
    int m_shadow_technique;    // 0xb8
    int m_pre_shaded;          // 0xbc
    int m_hdr;                 // 0xc0
    int m_alpha_test;          // 0xc4
    int m_alpha_test_shadow;   // 0xc8
    char pad_cc[0x688 - 0xcc]; // arrays etc
};

inline void rglShader::read(rglIO_Stream &stream)
{
    rglString tmp;
    stream >> m_name;
    stream >> f_ac;
    stream >> f_b4;
    stream >> f_288;
    stream >> f_b8;
    if (f_370 > 3)
        rgl_error("Number of elternatives exceeds %d for material %s.", 3, m_name.char_p());
    for (int i = 0; i < f_b8; i++)
        stream >> m_uniform_names[i];
    stream >> f_370;
    if (f_370 > 4)
        rgl_error("Number of stages exceeds %d for material %s.", 4, m_name.char_p());
    for (int i = 0; i < f_370; i++)
        m_stages[i].read(stream);
    if (f_ac & 0x2000)
    {
        if (f_ac & 0x80000000)
        {
            rgl_warning("Only non-skinned HLSL shaders could have rgl_shf_uses_instancing flag, it will be "
                        "ignored!");
            f_ac &= ~0x2000;
        }
    }
}

inline void rglShader::write(rglIO_Stream &stream)
{
    stream << m_name;
    stream << f_ac;
    stream << f_b4;
    stream << f_288;
    stream << f_b8;
    for (int i = 0; i < f_b8; i++)
        stream << m_uniform_names[i];
    stream << f_370;
    for (int i = 0; i < f_370; i++)
    {
        stream << m_stages[i].f_0;
        stream << m_stages[i].f_4;
        stream << m_stages[i].f_8;
        stream << m_stages[i].f_c;
    }
}

#endif
