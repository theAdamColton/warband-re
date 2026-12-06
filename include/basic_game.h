// Reconstructed Basic_game (global game state) and the script variable
// storage it holds: the members the script interpreter touches, at their
// absolute offsets.

#ifndef WBRE_BASIC_GAME_H
#define WBRE_BASIC_GAME_H

#include "rgl_math.h"

#include <list>
#include <vector>

#include "../src/rgl/rgl_io.h"

#include "../src/rgl/rgl_string.h"

// Growable array of script values (global variables, slots); 0x18 bytes.
class Custom_data
{
  public:
#ifndef WBRE_NO_CUSTOM_DATA_ENSURE_SIZE_DEF
    // WBRE_EQUIV _ZN11Custom_data11ensure_sizeERKi: identical pow2-rounding resize+zero logic; -fkeep-inline-functions forces vector::_M_default_append out of line in ours while the target inlined it
    // Grow data to at least size entries.
    void ensure_size(const int &size)
    {
        int old_size = (int)data.size();
        if (size <= data.size())
            return;
        int new_size = size;
        if (new_size < 0x10)
            new_size = 0x10;
        else if (new_size < 0x20)
            new_size = 0x20;
        else if (new_size < 0x40)
            new_size = 0x40;
        else if (new_size < 0x80)
            new_size = 0x80;
        else if (new_size < 0x100)
            new_size = 0x100;
        else if (new_size < 0x200)
            new_size = 0x200;
        else if (new_size < 0x400)
            new_size = 0x400;
        else if (new_size < 0x800)
            new_size = 0x800;
        else if (new_size < 0x1000)
            new_size = 0x1000;
        else if (new_size < 0x2000)
            new_size = 0x2000;
        else if (new_size < 0x4000)
            new_size = 0x4000;
        else if (new_size < 0x8000)
            new_size = 0x8000;
        else if (new_size < 0x10000)
            new_size = 0x10000;
        data.resize(new_size);
        for (int i = old_size; i < new_size; ++i)
            data[i] = 0;
    }

#else
    // Grow data to at least size entries. TUs that must keep the out-of-line
    // call define WBRE_NO_CUSTOM_DATA_ENSURE_SIZE_DEF before including this.
    void ensure_size(const int &size);
#endif // WBRE_NO_CUSTOM_DATA_ENSURE_SIZE_DEF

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
    // WBRE_EQUIV _ZN11Custom_data10load_stateER12rglIO_Stream: identical read-int/resize/read-loop logic; GCC 5.4 differs only in register allocation (target keeps r14/r15 for the realloc path) and cold-path scheduling
    void load_state(rglIO_Stream &stream)
    {
        int n;
        stream >> n;
        data.resize(n);
        for (int i = 0; i < n; ++i)
            stream >> data[i];
    }

    std::vector<long long> data; // 0x00
};

// Intrusive list laid out like libstdc++'s list sentinel (next/prev plus
// element count); each element owns a byte array at node + 0x10.
class Basic_game_list
{
  public:
    ~Basic_game_list()
    {
        char *sentinel = reinterpret_cast<char *>(this);
        char *node = *reinterpret_cast<char **>(sentinel);
        if (node != sentinel)
        {
            char *n = node;
            do
            {
                char *data = *reinterpret_cast<char **>(n + 0x10);
                if (data)
                    delete[] data;
                n = *reinterpret_cast<char **>(n);
            } while (n != sentinel);
            n = *reinterpret_cast<char **>(sentinel);
            do
            {
                char *next = *reinterpret_cast<char **>(n);
                ::operator delete(n);
                n = next;
            } while (n != sentinel);
        }
    }

    char pad_[0x18];
};

class rglManifold;

class Basic_game
{
  public:
    // WBRE_EQUIV _ZN10Basic_gameD1Ev: identical destruction order and objects; GCC keeps `this` in rbp and the loop node in rbx where the target uses rbx/rbp (register allocation only)
    // WBRE_EQUIV _ZN10Basic_gameD2Ev: same body as D1
    ~Basic_game() {}

    rglString m_0;                // 0x0000 username (char_p used by fill_personal_screenshots_filename)
    rglString m_98;               // 0x0098
    rglString m_130;              // 0x0130
    rglString m_1c8;              // 0x01c8
    rglString m_260;              // 0x0260
    rglString m_2f8[8];           // 0x02f8
    int http_request_count;       // 0x07b8 number of finished async http responses in m_2f8
    char pad_7bc[0x7c0 - 0x7bc];  // 0x07bc
    long long trigger_params[8];  // 0x07c0 trigger_param_1.. of the running trigger
    long scratch;                 // 0x0800 script result register (read back after run_game_script)
    int fixed_point_multiplier;   // 0x0808 scale of script fixed-point values
    char pad_80c[0x810 - 0x80c];  // 0x080c
    rglString m_810;              // 0x0810 string buffer used by get_money_string
    Custom_data global_variables; // 0x08a8
    long long registers[128];     // 0x08c0 reg0..reg127
    rglMatrix_frame position_registers[128]; // 0x0cc0 pos0..pos127
    rglString m_2cc0[128];                   // 0x2cc0
    char field_78c0;                         // 0x78c0 map data already loaded
    char pad_78c1[0x7ce8 - 0x78c1];
    struct Map_scene *map_scene;  // 0x7ce8 campaign map
    rglManifold *map_data;        // 0x7cf0 campaign map mesh
    std::vector<char *> vec_7cf8; // 0x7cf8
    std::vector<char *> vec_7d10; // 0x7d10
    std::vector<char *> vec_7d28; // 0x7d28
    std::vector<char *> vec_7d40; // 0x7d40
    Basic_game_list list_7d58;    // 0x7d58
    char pad_7d70[0x7d80 - 0x7d70];
    Basic_game_list list_7d80; // 0x7d80
    char pad_7d98[0x7da8 - 0x7d98];
    Basic_game_list list_7da8; // 0x7da8
    char pad_7dc0[0x7e30 - 0x7dc0];
    int mode;                   // 0x7e30 1 = dedicated/listen server hosting (all players get events)
    unsigned int bit_masks[33]; // 0x7e34 (1 << n) - 1
    rglString m_7eb8;           // 0x7eb8
    char pad_7f50[0x7f61 - 0x7f50];
    char field_7f61; // 0x7f61
    char pad_7f62[0x7f64 - 0x7f62];
    int conv_script_result; // 0x7f64
    float field_7f68;       // 0x7f68
    char field_7f6c;        // 0x7f6c
    char pad_7f6d[0x7f70 - 0x7f6d];
    rglString m_7f70; // 0x7f70
    rglString m_8008; // 0x8008
    rglString m_80a0; // 0x80a0
    rglString m_8138; // 0x8138
    bool m_81d0;      // 0x81d0
    bool m_81d1;      // 0x81d1
    char pad_81d2[2];
    int char_buffer[50];        // 0x81d4 pending input characters (UTF-32, zero terminated)
    int server_table_widths[2]; // 0x829c cells per table row (reset_table_data_to_default)
    char pad_82a4[0x82a8 - 0x82a4];
    std::vector<rglString> vec_82a8; // 0x82a8
    int field_82c0;                  // 0x82c0 index of the last command in vec_82a8

    rglString process_text(const rglString &text, const bool &url_encode);
    void process_command_line(rglString &command);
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
