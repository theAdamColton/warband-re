// rglMaterial serialization. Kept out of rgl_entity.h because the write body
// needs rglIO_Stream, whose rgl_io.h conflicts with rgl_free.cpp's own
// rgl_file_size definition.

#ifndef WBRE_RGL_MATERIAL_EXTRA_H
#define WBRE_RGL_MATERIAL_EXTRA_H

#include "rgl_entity.h"
#include "rgl_io.h"
#include "rgl_resource_manager.h"

inline void rglMaterial::read(rglIO_Stream &stream)
{
    rglString tmp;
    stream >> m_name;
    stream >> flags;
    stream >> m_at_0xb8;
    for (int i = 0; i < 5; i++)
    {
        stream >> tmp;
        if (tmp == "none")
            textures[i] = 0;
        else
            textures[i] = rgl_rm.get_texture(tmp, true);
    }
    stream >> f_160 >> f_150 >> f_154 >> f_158;
}

// WBRE_EQUIV _ZN11rglMaterial5writeER12rglIO_Stream: same writes, chain and texture-name loop; GCC inserts a 16-byte loop-alignment pad before the texture loop (10 bytes, 394 vs 390 bytes)
inline void rglMaterial::write(rglIO_Stream &stream)
{
    stream << m_name;
    stream << flags;
    stream << m_at_0xb8;
    for (int i = 0; i < 5; i++)
    {
        if (!textures[i])
        {
            stream << "none";
        }
        else
        {
            rglString name("");
            for (int j = 0; j < textures[i]->m_name.length; j++)
            {
                if (textures[i]->m_name[j] == '.')
                    break;
                name.append(textures[i]->m_name[j]);
            }
            stream << name;
        }
    }
    stream << f_160 << f_150 << f_154 << f_158;
}

#endif
