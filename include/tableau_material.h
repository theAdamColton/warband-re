// Tableau_material: a material with render-target material instances managed
// through the global rgl_rm. Inherits rglString. 0x188 bytes.

#ifndef WBRE_TABLEAU_MATERIAL_H
#define WBRE_TABLEAU_MATERIAL_H

#include <cstddef>

#include "../src/rgl/rgl_entity.h"
#include "../src/rgl/rgl_resource_manager.h"
#include "../src/rgl/rgl_string.h"

class Tableau_material : public rglString
{
  public:
    void reset_material_instances()
    {
        for (size_t i = 0; i < (size_t)(m_170 - m_168); i++)
        {
            m_168[i]->f_1a0 = 0;
            rgl_rm.return_render_target_material(m_168[i]);
        }
        m_170 = m_168;
        source_material = nullptr;
    }

    ~Tableau_material()
    {
        for (size_t i = 0; i < (size_t)(m_170 - m_168); i++)
        {
            m_168[i]->f_1a0 = 0;
            rgl_rm.return_render_target_material(m_168[i]);
        }
        m_170 = m_168;
        source_material = nullptr;
        if (m_168)
            operator delete(m_168);
        if (m_c0)
            operator delete[](m_c0);
    }

    char pad_98[8]; // 0x98
    int f_a0;       // 0xa0 render target width
    int f_a4;       // 0xa4 render target height
    int f_a8;       // 0xa8 scaled width
    int f_ac;       // 0xac scaled height
    float f_b0;     // 0xb0 rect x
    float f_b4;     // 0xb4 rect y
    float f_b8;     // 0xb8 rect width
    float f_bc;     // 0xbc rect height
    void *m_c0;     // 0xc0

    char pad_c8[8];               // 0xc8
    rglString m_d0;               // 0xd0
    rglMaterial **m_168;          // 0x168 instances begin
    rglMaterial **m_170;          // 0x170 instances end
    rglMaterial **m_178;          // 0x178 instances end of storage
    rglMaterial *source_material; // 0x180 template material cloned into new instances
};

#endif
