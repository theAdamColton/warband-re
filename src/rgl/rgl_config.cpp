// rglConfig member functions.

#include "rgl_gl_common.h"
#include "rgl_ini_file.h"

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

extern rglString mod_dir;
extern int g_supports_directx_7;

// Lazily parsed module.ini flag: byte at data_start+0x14, cleared once the
// file has been read. Referenced through the section base so it keeps the
// engine's absolute .data location.
extern bool data_start[];
#define module_ini_unread data_start[0x14]

// WBRE_EQUIV _ZN9rglConfig22get_use_vertex_shadersEv: fails gate --seed 0x2865bd0703d4e933 (run #0): memory write differs at 0x6ff0fb28: target=2970e00000000000 vs ours=0709537900000000; was EQUIV: identical parse/lookup semantics; GCC proves the redundant entries bounds check and drops it, changing loop register allocation
bool rglConfig::get_use_vertex_shaders()
{
    if (module_ini_unread)
    {
        g_supports_directx_7 = 1;
        rglString path(mod_dir);
        path.append("module.ini");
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
                if (key == "supports_directx_7")
                {
                    g_supports_directx_7 = (int)strtol(value.char_p(), nullptr, 10);
                    break;
                }
            }
        }
        module_ini_unread = false;
    }
    if (!g_supports_directx_7)
        return true;
    return m_at_0x08 != 0;
}

static void write_config_int(_IO_FILE *f, const char *name, int value)
{
    char buf[256];
    snprintf(buf, 256, "%s = %d\n", name, value);
    fprintf(f, "%s\n", buf);
}

static void write_config_bool(_IO_FILE *f, const char *name, int value)
{
    char buf[256];
    snprintf(buf, 256, "%s = %d\n", name, value != 0);
    fprintf(f, "%s\n", buf);
}

static inline void write_config_float(_IO_FILE *f, const char *name, float value)
{
    char buf[256];
    snprintf(buf, 256, "%s = %.4f\n", name, value);
    fprintf(f, "%s\n", buf);
}

inline void rglConfig::write(_IO_FILE *f)
{
    write_config_int(f, "first_time", m_at_0xa4);
    write_config_int(f, "texture_detail", m_at_0xa8);
    write_config_int(f, "render_buffer_size", m_at_0xf0);
    write_config_int(f, "max_framerate", m_at_0xb8);
    write_config_bool(f, "start_windowed", m_at_0xbc);
    write_config_bool(f, "use_pixel_shaders", m_at_0xe0);
    write_config_bool(f, "use_vertex_shaders", m_at_0x08);
    write_config_bool(f, "fake_reflections", m_at_0xd8);
    write_config_bool(f, "show_framerate", m_at_0xb4);
    write_config_bool(f, "use_ondemand_textures_", m_0xac);
    write_config_bool(f, "use_ondemand_textures_mt", m_at_0xb0);
    write_config_bool(f, "disable_music", m_at_0xe4);
    write_config_bool(f, "disable_sound", m_at_0xe8);
    write_config_bool(f, "disable_frequency_variation", m_at_0xdc);
    write_config_bool(f, "cheat_mode", m_0xd0);
    write_config_bool(f, "enable_blood", m_at_0xd4);
    write_config_bool(f, "enable_edit_mode", edit_mode);
    write_config_bool(f, "force_single_threading", m_at_0xc8);
    write_config_bool(f, "debug_mode", m_at_0xcc);
    write_config_int(f, "display_width", m_at_0xf4);
    write_config_int(f, "display_height", m_at_0xf8);
    write_config_int(f, "display_bits", m_at_0xfc);
    write_config_int(f, "antialiasing", m_at_0x100);
    write_config_int(f, "sample_quality", m_at_0x104);
    write_config_int(f, "alpha2coverage", m_at_0x108);
    write_config_int(f, "force_vsync", m_at_0x10c);
    write_config_int(f, "shadowmap_quality", m_at_0x114);
    write_config_int(f, "shader_quality", m_at_0x120);
    write_config_int(f, "postfx_dof", m_at_0x124);
    write_config_int(f, "postfx_hdr", m_at_0x128);
    write_config_int(f, "postfx_autoexp", m_at_0x12c);
    write_config_float(f, "flora_degrade_distance", m_at_0x130);
    write_config_int(f, "flora_lod_detail", m_at_0x134);
    write_config_int(f, "use_instancing", m_at_0x138);
    write_config_int(f, "use_secure_connection", m_at_0x13c);
    write_config_int(f, "max_number_of_connections", m_at_0x140);
    write_config_int(f, "look_for_server_on_this_machine", m_at_0x144);
    write_config_float(f, "music_volume", m_at_0x10);
    write_config_float(f, "sound_volume", m_at_0x14);
    write_config_float(f, "mouse_sensitivity", m_at_0x18);
    write_config_int(f, "invert_mouse", invert_mouse_y);
    write_config_int(f, "enable_lighting", m_at_0x24);
    write_config_int(f, "enable_particles", m_at_0x28);
    write_config_int(f, "enable_blood", m_at_0xd4);
    write_config_int(f, "enable_character_shadows", m_at_0x2c);
    write_config_int(f, "enable_accurate_shadows", m_at_0x34);
    write_config_int(f, "number_of_corpses", m_at_0x00);
    write_config_int(f, "grass_density", m_at_0x38);
    write_config_int(f, "combat_speed", m_at_0x50);
    write_config_int(f, "friend_combat_difficulty", m_at_0x58);
    write_config_int(f, "adapter_format", m_at_0xa0);
    write_config_int(f, "reduce_combat_ai", m_at_0x48);
    write_config_int(f, "reduce_campaign_ai", m_at_0x4c);
    write_config_int(f, "combat_difficulty", m_at_0x54);
    write_config_int(f, "display_labels", m_at_0x5c);
    write_config_int(f, "display_targeting_reticule", m_at_0x6c);
    write_config_int(f, "display_attack_direction", m_at_0x70);
    write_config_int(f, "turn_camera_with_horse_in_first_person", m_at_0x74);
    write_config_int(f, "verbose_damage", m_at_0x60);
    write_config_int(f, "verbose_shot_difficulty", m_at_0x64);
    write_config_float(f, "battle_size", m_at_0x84);
    write_config_int(f, "attack_direction_control", control_attack_direction);
    write_config_int(f, "defend_direction_control", m_at_0x7c);
    write_config_int(f, "lance_control", lance_difficulty);
    write_config_int(f, "anisotropic_filtering", m_at_0x3c);
    write_config_int(f, "enable_environment_shadows", m_at_0x30);
    write_config_int(f, "verbose_casualties", m_at_0x68);
    write_config_int(f, "verbose_experience", m_at_0x88);
    write_config_int(f, "realistic_shadows_on_plants", m_at_0x8c);
    write_config_int(f, "number_of_ragdolls", m_at_0x04);
    write_config_float(f, "gamma", m_at_0x90);
    write_config_float(f, "character_detail", m_at_0x94);
    write_config_float(f, "character_shadow_detail", m_at_0x98);
    write_config_float(f, "control_mouse_movement_y_scale", mouse_sensitivity);
    write_config_int(f, "blood_stains", m_at_0x20);
    write_config_int(f, "use_winmm_audio", m_at_0x148);
    write_config_bool(f, "enable_version_check", m_at_0x14c);
    write_config_bool(f, "enable_aspect_ratio_control", m_0x150);
    write_config_bool(f, "realistic_headshots", m_at_0x154);
    write_config_int(f, "auto_gfx_quality", m_at_0x0c);
    write_config_int(f, "enable_gamepad_vibration", m_at_0x158);
}
