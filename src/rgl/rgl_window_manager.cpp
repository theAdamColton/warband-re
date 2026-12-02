// rglWindow_manager out-of-line methods.

#include "../../include/rgl_window_manager.h"
#include "../../include/basic_game.h"

struct rglSound_properties;
class rglSound
{
  public:
    void play_sound(rglSound_properties *props) const;
};
class rglSound_manager
{
  public:
    rglSound *get_sound(int const &id);
};
extern rglSound_manager rgl_sound_manager;

extern "C"
{
    int SDL_ShowCursor(int toggle);
    int SDL_SetRelativeMouseMode(int enabled);
}

void rglWindow_manager::set_mouse_visible(bool visible)
{
    m_mouse_visible = visible;
    SDL_ShowCursor(visible);
    SDL_SetRelativeMouseMode(!visible);
}

void rglWindow_manager::restore_mouse_visible() {}

void rglWindow_manager::build_debug_objects_mesh() {}

void rglWindow_manager::post_qued_msg_line(const rglString &text, int color)
{
    if (!basic_game.m_81d0 || m_ff50 > 31)
        return;
    int index = (m_ff50 + m_ff54) % 32;
    m_ff58[index] = text;
    m_11258[index] = color;
    m_ff50++;
}

void rglWindow_manager::play_click_sound()
{
    struct Props
    {
        int *m_0;
        int m_8;
        int m_c;
        int m_10;
        int m_14;
        int m_18;
        int m_1c;
        float m_20;
        int m_24;
    } props;
    props.m_0 = 0;
    props.m_c = 0;
    props.m_10 = 0;
    props.m_14 = 0;
    props.m_18 = 0;
    props.m_20 = 1.0f;
    props.m_24 = 0;
    props.m_8 = m_4e9c;
    rglSound *sound = rgl_sound_manager.get_sound(m_4e9c);
    sound->play_sound(reinterpret_cast<rglSound_properties *>(&props));
}
