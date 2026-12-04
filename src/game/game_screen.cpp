#include "../../include/game_screen.h"

__attribute__((used)) inline void Game_screen::set_active_window(int window_id)
{
    rgl_window_manager.set_overlay_mesh(0, true);
    if (m_windows[window_id]->full_screen())
    {
        while (!m_100.empty())
        {
            m_windows[m_100.back()]->deactivate();
            m_100.pop_back();
        }
        rgl_window_manager.clear_all();
    }
    void *container = cur_presentation_container;
    if (container)
    {
        void *old = *(void **)container;
        cur_presentation_container = 0;
        *(void **)((char *)container + 8) = old;
    }
    push_active_window(window_id);
}

// WBRE_EQUIV _ZN11Game_screen18push_active_windowEi: gate's -fkeep-inline-functions
// inlines _M_push_back_aux and GCC speculatively devirtualizes the empty
// Game_window slots; the target calls both out of line.
__attribute__((used, noinline)) inline void Game_screen::push_active_window(int window_id)
{
    rgl_window_manager.set_overlay_mesh(0, true);
    m_100.push_back(window_id);
    m_windows[window_id]->activate();
    rgl_window_manager.set_mouse_visible(m_windows[m_100.back()]->mouse_visible());
}

// WBRE_EQUIV _ZN11Game_screen17pop_active_windowEv: gate's -fdevirtualize-speculatively
// devirtualizes the inline Game_window::reactivate/mouse_visible slots; the target
// calls both through the vtable out of line.
__attribute__((used)) inline void Game_screen::pop_active_window()
{
    rgl_window_manager.set_overlay_mesh(0, true);
    m_windows[m_100.back()]->deactivate();
    m_100.pop_back();
    if (!m_100.empty())
    {
        m_windows[m_100.back()]->reactivate();
        rgl_window_manager.set_mouse_visible(m_windows[m_100.back()]->mouse_visible());
    }
}
