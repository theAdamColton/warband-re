// Module_ini_options out-of-line (global) methods.

#include "../../include/module_ini_options.h"

#include "../../include/basic_game.h"

#include <cstdio>
#include <cstring>

#include "../../src/rgl/rgl_ini_file.h"

extern rglString mod_dir;
_IO_FILE *fcaseopen(const char *name, const char *mode);

void Module_ini_options::reset_to_default()
{
    m_98 = 0;
    m_1fc = 10000;
    float tiny = 0.002f;
    m_200 = 10000;
    float half = 0.5f;
    m_224 = tiny;
    m_204 = 200000;
    m_208 = 10000;
    m_228 = tiny;
    m_20c = 21401;
    m_210 = 10000;
    float one = 1.0f;

    m_214 = 10000;
    m_22c = half;
    m_218 = 10000;
    m_21c = 10000;
    m_230 = half;
    m_220 = 10000;
    m_c0 = one;
    m_234 = 2.4f;
    m_c4 = one;
    m_1f4 = 0;
    m_1f8 = 1000000;
    m_9c = 0;
    m_a0 = 0;
    m_a4 = 0.15f;
    m_a8 = 6.5f;
    m_ac = 0.8f;
    m_b0 = 2.0f;
    m_b4 = 5;
    m_b8 = 5;
    m_bc = 5;
    m_c8 = one;
    m_cc = 15.0f;
    m_d8 = 0.0f;
    m_d0 = 5.0f;
    m_d4 = 0;
    m_dc = 0.0f;
    m_f4 = 175.0f;
    m_e0 = 0.0f;
    m_f8 = 1.5707964f; // pi/2
    m_e4 = 0.0f;
    m_fc = 0.1f;
    m_e8 = 0.0f;
    m_100 = 0;
    m_ec = 0.0f;
    m_104 = -1000;
    m_f0 = 0.0f;
    m_108 = 0;
    m_128 = 0.0f;
    m_10c = 0;
    m_12c = 0.0f;
    m_110 = 0;
    m_13c = 0.0f;
    m_114 = 0;
    m_140 = 0.0f;
    m_118 = 0;
    m_144 = 0.0f;
    m_11c = 1200;
    m_120 = 2;
    m_130 = one;
    m_124 = 12;
    m_134 = half;
    m_138 = half;
    m_148 = one;
    m_14c = one;
    m_150 = 0;
    float three = 3.0f;
    m_154 = 180;
    m_158 = one;
    m_15c = one;
    m_164 = 25.0f;
    m_16c = 0;
    m_160 = one;
    m_170 = 0;
    m_168 = three;
    m_174 = 0;
    m_178 = 0;
    m_1a0 = three;
    m_17c = 1;
    m_1b8 = 0;
    m_1bc = 0;
    m_1a8 = 0;
    m_1a4 = 0;
    m_198 = 0;
    m_194 = 0;
    m_190 = 0;
    m_18c = 0;
    m_188 = 0;
    m_184 = 0;
    m_180 = 0;
    basic_game.server_table_widths[0] = 28;
    m_19c = 1;
    m_1b0 = 0;
    m_1ac = 1;
    m_1b4 = 1;
    m_1c0 = 1;
    m_1c4 = 1;
    m_1c8 = 1;
    m_258 = one;
    m_1cc = 1;
    m_1e8 = 0;
    m_25c = one;
    m_1d0 = 0;
    m_264 = one;
    m_1d4 = 0;
    m_at_0x1d8 = 0;
    m_1dc = 0;
    m_1e0 = 0;
    m_1e4 = 0.01f;
    m_1ec = false;
    m_1f0 = 1;
    m_238 = 0;
    m_23c = 0;
    m_at_0x240 = 0;
    m_244 = 0;
    m_248 = 0;
    m_24c = 30;
    m_250 = 150;
    m_254 = 0;
    m_260 = 10.0f;
    m_268 = 3;
    m_26c = 0;
    m_270 = 0;
    m_274 = 0;
    m_280 = 0;
    m_at_0x27c = 0;
    m_284 = 0;
    m_288 = 100;
    m_28c = 0;
    m_290 = 0;
    m_294 = 0;
    m_298 = 0;
}
// WBRE_EQUIV _ZN18Module_ini_options26read_operation_set_versionEv: GCC 5.4 reorders the read loop and state machine (different block layout and register allocation, 1451B vs 1418B); identical semantics: same mod_dir+"module.ini" path, strcpy_chk/fcaseopen, 4096-entry rglIni_file parse with the same state machine, and the same "operation_set_version" strtol lookup stored to m_278
void Module_ini_options::read_operation_set_version()
{
    rglString path(mod_dir);
    path.append("module.ini");
    m_278 = 0;
    char file_name[256];
    strcpy(file_name, path.char_p());
    FILE *f = fcaseopen(file_name, "r");
    if (f != nullptr)
    {
        rglIni_file ini;
        {
            rglString key;
            rglString value;
            char line[256];
            ini.count = 0;
            while (!feof(f))
            {
                int n = 0;
                char c;
                do
                {
                    c = (char)fgetc(f);
                    line[n] = c;
                    n++;
                } while (!feof(f) && c != '\n' && n < 250);
                line[n] = 0;
                if (line[0] == '#')
                    continue;
                if (line[0] == '\n')
                    continue;
                if (ini.count > 0xfff)
                {
                    rgl_warning("Too many lines in Ini file. Ignoring...");
                    continue;
                }
                key.clear();
                value.clear();
                int len = strlen(line);
                if (len > 0)
                {
                    int state = 0;
                    char *q = line;
                    char *end = line + len - 1;
                    while (true)
                    {
                        char c = *q;
                        if (c > ' ' && c != '=')
                        {
                            if (state == 0)
                            {
                                key.append(c);
                                state = 1;
                            }
                            else if (state == 2)
                            {
                                value.append(c);
                                state = 3;
                            }
                            else if (state == 1)
                            {
                                key.append(c);
                            }
                            else if (state == 3)
                            {
                                value.append(c);
                            }
                        }
                        else
                        {
                            if (state == 1)
                                state = 2;
                            else if (state == 3)
                                state = 4;
                        }
                        if (q == end)
                            break;
                        q++;
                    }
                }
                key.convert_to_lowercase();
                ini.entries[ini.count].key = key;
                ini.entries[ini.count].value = value;
                ini.count++;
            }
        }
        fclose(f);
        for (int i = 0; i < ini.count; i++)
        {
            rglString key;
            rglString value;
            if (i >= 0 && i < ini.count)
            {
                key = ini.entries[i].key;
                value = ini.entries[i].value;
            }
            if (key == "operation_set_version")
            {
                m_278 = (int)strtol(value.char_p(), nullptr, 10);
                break;
            }
        }
    }
}
