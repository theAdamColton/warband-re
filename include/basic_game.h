// Reconstructed Basic_game (global game state) and the script variable
// storage it holds: the members the script interpreter touches, at their
// absolute offsets.

#ifndef WBRE_BASIC_GAME_H
#define WBRE_BASIC_GAME_H

#include "rgl_math.h"

#include <vector>

#include "../src/rgl/rgl_io.h"

#include "../src/rgl/rgl_string.h"

// Growable array of script values (global variables, slots); 0x18 bytes.
class Custom_data
{
  public:
    // Grow data to at least size entries.
    void ensure_size(const int &size);

    long long get(int index) const
    {
        if (index >= 0 && index < data.size())
            return data[index];
        return 0;
    }
    void set(int index, long long value)
    {
        ensure_size(index + 1);
        data[index] = value;
    }
    void save_state(rglIO_Stream &stream) const
    {
        int n = (int)data.size();
        stream << n;
        for (int i = 0; i < n; ++i)
            stream << data[i];
    }

    std::vector<long long> data; // 0x00
};

class Basic_game
{
  public:
    rglString m_0;                // 0x0000 username (char_p used by fill_personal_screenshots_filename)
    char pad_98[0x7c0 - 0x98];    // 0x0098
    long long trigger_params[8];  // 0x07c0 trigger_param_1.. of the running trigger
    long scratch;                 // 0x0800 script result register (read back after run_game_script)
    int fixed_point_multiplier;   // 0x0808 scale of script fixed-point values
    char pad_80c[0x810 - 0x80c];  // 0x080c
    rglString m_810;              // 0x0810 string buffer used by get_money_string
    Custom_data global_variables; // 0x08a8
    long long registers[128];     // 0x08c0 reg0..reg127
    rglMatrix_frame position_registers[128]; // 0x0cc0 pos0..pos127
    char pad_regs_end[0x7ce8 - 0xcc0 - 128 * sizeof(rglMatrix_frame)];
    struct Map_scene *map_scene; // 0x7ce8 campaign map
    char pad_7cf0[0x7e30 - 0x7cf0];
    int mode;                   // 0x7e30 1 = dedicated/listen server hosting (all players get events)
    unsigned int bit_masks[33]; // 0x7e34 (1 << n) - 1
    char pad_7eb8[0x7f61 - 0x7eb8];
    char field_7f61; // 0x7f61
    char pad_7f62[0x7f64 - 0x7f62];
    int conv_script_result; // 0x7f64
    float field_7f68;       // 0x7f68
    char pad_7f6c[0x81d0 - 0x7f6c];
    bool m_81d0; // 0x81d0
    bool m_81d1; // 0x81d1

    rglString process_text(const rglString &text, const bool &url_encode);
    rglString process_token(rglString &accum, rglString &out);
    void subprocess_text_for_ru(rglString &s);
    void subprocess_text_for_ru(char *s);
    void _fill_local_application_filename(char *buf, int const &size);
    void fill_character_filename_old(char *buf, const int &i);
    void fill_personal_characters_filename(char *buf, const int &i);
    void fill_personal_scenes_filename(char *buf, int const &size);
    void fill_personal_common_filename(char *buf, int const &size);
    void fill_personal_savegames_filename(char *buf, int const &size);
    void fill_personal_screenshots_filename(char *buf, int const &size);
    bool is_mission_object_meta_type_spawned_item(const int &i);
    bool is_valid_username(const rglString &name);
    bool is_valid_password(const rglString &name);
    FILE *open_personal_common_file(char *a, char *b);
    FILE *_open_local_application_file(char *a, char *b);
};

extern Basic_game basic_game;

#endif
