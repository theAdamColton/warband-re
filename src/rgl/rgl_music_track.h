// rglMusic_track: one music track entry in rglSound_manager.

#ifndef WBRE_RGL_MUSIC_TRACK_H
#define WBRE_RGL_MUSIC_TRACK_H

#include <cerrno>
#include <sys/stat.h>

#include "rgl_io.h"
#include "rgl_snprintf.h"

const char *get_base_path();

class rglMusic_track
{
  public:
    inline void read(rglIO_Stream &stream, rglString const &name)
    {
        m_a8 = 0;
        stream >> this->name;

        char path[0x400];
        rgl_snprintf(path, sizeof path, "%smusic/%s", name.char_p(), this->name.char_p());
        struct stat st;
        if (stat(path, &st) == -1 && errno == ENOENT)
        {
            rgl_snprintf(path, sizeof path, "%sMusic/%s", name.char_p(), this->name.char_p());
            if (stat(path, &st) == -1 && errno == ENOENT)
            {
                rgl_snprintf(path, sizeof path, "%smusic/%s", get_base_path(), this->name.char_p());
                if (stat(path, &st) == -1 && errno == ENOENT)
                {
                    rgl_snprintf(path, sizeof path, "%sMusic/%s", get_base_path(), this->name.char_p());
                }
            }
        }
        this->name = path;

        stream >> flags;
        stream >> m_4;
        m_4 |= flags;
        if ((flags & 0x3f) != 0)
            m_8 = flags & 0x3f;
        else
            m_8 = 0x3f;
        m_c = m_8 | (m_4 & 0x3f);
    }

    int flags;      // 0x00: bit 6 (0x40) selects the stream open mode
    int m_4;        // 0x04
    int m_8;        // 0x08
    int m_c;        // 0x0c
    rglString name; // 0x10
    float m_a8;     // 0xa8: track start time (seconds)
};

#endif