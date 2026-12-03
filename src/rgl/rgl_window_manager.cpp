// rglWindow_manager out-of-line methods.

#include "../../include/rgl_window_manager.h"
#include "../../include/basic_game.h"
#include "rgl_gl_common.h"
#include "rgl_mesh_lod.h"
#include "rgl_popup.h"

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

template <class T> static inline void rgl_safe_delete(T *&p)
{
    if (p)
    {
        delete p;
        p = 0;
    }
}

// WBRE_EQUIV _ZN17rglWindow_manager9clear_allEv: same size; only compare-operand order in the
// inlined child/popup delete loops and one hoisted zeroing in the lod destroy differ
void rglWindow_manager::clear_all()
{
    basic_game.m_81d0 = true;
    m_ff3c = true;
    m_ff3d = true;
    m_c00 = 0.75f;
    m_18 = 0;
    m_c08.start_msec = rgl_cur_msec[m_c08.type] - 100000;
    m_c18.start_msec = rgl_cur_msec[m_c18.type] - 100000;
    m_c28.start_msec = rgl_cur_msec[m_c28.type] - 100000;
    m_overlay_start_msec = rgl_cur_msec[m_overlay_timer_type] - 100000;
    rgl_delete_elements(m_popups);
    m_popups.erase(m_popups.begin(), m_popups.end());
    rgl_safe_delete(m_c50);
    set_overlay_mesh(0, true);
    if (m_c78)
        delete m_c78;
    m_c78 = 0;
    m_4e94 = 0;
    m_4e99 = false;
    m_4d28 = 0;
    m_tutorial_message_bg.render_flags = 0;
    m_4ea1 = false;
    m_4ea2 = false;
    m_4ea0 = rgl_config.m_0x150 != 0;
    m_26c = 0;
    m_4ea3 = true;
    m_c49 = true;
    m_c58 = -1.0f;
}
