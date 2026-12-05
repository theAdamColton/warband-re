// rglConfig member functions.

#include "rgl_gl_common.h"

#include "../../include/basic_game.h"

// Local definition matching the global module_ini_options; only the flag at
// 0x27c is needed by this TU.
struct Module_ini_options
{
    char pad_[0x27c];
    int m_at_0x27c; // 0x27c on-demand textures ini flag
};
extern Module_ini_options module_ini_options;

bool rglConfig::use_ondemand_textures() const
{
    if (m_0xac)
        return true;
    return module_ini_options.m_at_0x27c != 0;
}

void save_rgl_config()
{
    rgl_log << "\nSaving options... ";
    FILE *f = basic_game.open_personal_common_file("rgl_config.txt", "w");
    if (f != nullptr)
    {
        rgl_config.write(f);
        fclose(f);
    }
    rgl_log << "OK!\n";
}

extern float rgl_pc_performance_ratio;

// WBRE_EQUIV _ZN9rglConfig4readEP8_IO_FILE: same line/token state machine and post-load clamps; GCC keeps the fgetc/feof checks and the parse switch in a different loop layout and register allocation
void rglConfig::read(_IO_FILE *f)
{
    rglString key;
    rglString value;
    char line[264];
    while (!feof(f))
    {
        int n = 0;
        char *p = line;
        while (true)
        {
            int c = fgetc(f);
            *p = (char)c;
            n++;
            if (feof(f))
                break;
            p++;
            if ((char)c == '\n')
                break;
            if (n > 0xf9)
                break;
        }
        line[n] = 0;
        if (line[0] == '#')
            continue;
        key.clear();
        value.clear();
        int len = strlen(line);
        if (len > 0)
        {
            int state = 0;
            char *q = line;
            while (true)
            {
                char c = *q;
                bool word = ((c & 0xdf) >= 'A' && (c & 0xdf) <= 'Z') || (c >= '0' && c <= '9') || c == ',' ||
                            c == '.' || c == '_';
                if (word)
                {
                    if (state == 0 || state == 1)
                    {
                        key.append(c);
                        state = 1;
                    }
                    else if (state == 2 || state == 3)
                    {
                        value.append(c);
                        state = 3;
                    }
                }
                else
                {
                    if (state == 1)
                        state = 2;
                    else if (state == 3)
                        state = 4;
                }
                if (q == line + len - 1)
                    break;
                q++;
            }
        }
        process_item(key, value);
    }

    if (m_at_0xa8 < 0)
        m_at_0xa8 = 0;
    else if (m_at_0xa8 > 100)
        m_at_0xa8 = 100;
    if (m_at_0xf0 == 0)
        m_at_0xf0 = 0xf;
    m_at_0x118 = m_at_0x114;
    if (m_at_0x134 < -1)
        m_at_0x134 = -1;
    else if (m_at_0x134 > 4)
        m_at_0x134 = 4;
    switch (m_at_0x00)
    {
    case 0:
        m_at_0x40 = 0;
        break;
    case 1:
        m_at_0x40 = 5;
        break;
    case 2:
        m_at_0x40 = 10;
        break;
    case 3:
        m_at_0x40 = 0x14;
        break;
    case 4:
        m_at_0x40 = 0x28;
        break;
    case 5:
    {
        int v = (int)(rgl_pc_performance_ratio * 100.0f);
        if (v > 0x96)
            v = 0x96;
        else if (v < 0x50)
            v = 0x50;
        m_at_0x40 = v;
        break;
    }
    }
    switch (m_at_0x04)
    {
    case 0:
        m_at_0x44 = 0;
        break;
    case 1:
        m_at_0x44 = 1;
        break;
    case 2:
        m_at_0x44 = 3;
        break;
    case 3:
        m_at_0x44 = 5;
        break;
    case 4:
        m_at_0x44 = 10;
        break;
    case 5:
        m_at_0x44 = 99;
        break;
    }
    if (m_at_0x130 < 75.0f)
        m_at_0x130 = 75.0f;
    else if (m_at_0x130 >= 150.0f)
        m_at_0x130 = 150.0f;
    if (module_ini_options.m_at_0x27c != 0)
        m_at_0x38 = 0;
}
