// Free functions: application-level stubs.

#include <vector>

#include "../../include/d3d_font.h"

struct application_layout
{
    char pad[0x100];
    CD3DFont *m_100;
};
extern application_layout application;

enum _D3DFORMAT
{
    _D3DFMT_none = 0
};
enum _D3DMULTISAMPLE_TYPE
{
    _D3DMultisample_none = 0
};
enum _D3DXIMAGE_FILEFORMAT
{
    D3DXIFF_BMP = 0,
    D3DXIFF_DIB = 1,
    D3DXIFF_JPG = 2,
    D3DXIFF_PNG = 3,
    D3DXIFF_TGA = 4
};

extern bool rgl_need_to_reset_device;

int change_fullscreen_size_requested;

void application_change_object_selection(int);
void application_save_new_screenshot();
bool application_is_resolution_supported(int, int, int, bool, bool);
int application_take_screenshot_Imp(const char *, _D3DXIMAGE_FILEFORMAT);

// --- application_draw_text ---

void application_draw_text(float x, float y, unsigned int color, const char *text)
{
    application.m_100->DrawText(x, y, color, rglString(text), 0);
}

void application_change_object_selection(int) {}

void application_save_new_screenshot() {}

bool application_is_resolution_supported(int, int, int, bool p4, bool)
{
    return p4;
}

int application_take_screenshot_Imp(const char *, _D3DXIMAGE_FILEFORMAT)
{
    return 0;
}

int application_set_aa_settings(bool, bool, _D3DMULTISAMPLE_TYPE)
{
    return 0;
}

const char *get_base_path();

static const char _base_path[] = "";

const char *get_base_path()
{
    return _base_path;
}

void application_get_settings(bool *p1, _D3DFORMAT *p2)
{
    *p1 = true;
    *p2 = static_cast<_D3DFORMAT>(0x4b);
}

void change_fullscreen_size_indirect()
{
    change_fullscreen_size_requested = 1;
}

void change_fullscreen_size()
{
    change_fullscreen_size_requested = 0;
    rgl_need_to_reset_device = true;
}

struct screen_size;
std::vector<screen_size *> get_available_screen_sizes_list(bool)
{
    return std::vector<screen_size *>();
}

// --- application_load_language_csv_files ---

#include "../../include/application.h"
#include "../../include/game_screen.h"

extern Application app;

void application_load_language_csv_files()
{
    app.load_language_csv_files();
    int window_id = game_screen.m_100.back();
    game_screen.set_active_window(window_id);
    bool flag = false;
    int color = 0xffff0000;
    rglString text("Language files are loaded...");
    rgl_window_manager.post_message_line(text, color, flag);
}
