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
        m_180 = nullptr;
    }

    ~Tableau_material()
    {
        for (size_t i = 0; i < (size_t)(m_170 - m_168); i++)
        {
            m_168[i]->f_1a0 = 0;
            rgl_rm.return_render_target_material(m_168[i]);
        }
        m_170 = m_168;
        m_180 = nullptr;
        if (m_168)
            operator delete(m_168);
        if (m_c0)
            operator delete[](m_c0);
    }

  private:
    char pad_98[0xc0 - 0x98]; // 0x98
    void *m_c0;               // 0xc0
    char pad_c8[8];           // 0xc8
    rglString m_d0;           // 0xd0
    rglMaterial **m_168;      // 0x168 begin
    rglMaterial **m_170;      // 0x170 end
    char pad_178[8];          // 0x178
    rglMaterial **m_180;      // 0x180 capacity
};

#endif
