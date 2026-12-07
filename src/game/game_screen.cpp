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

__attribute__((used, noinline)) inline void Game_screen::push_active_window(int window_id)
{
    rgl_window_manager.set_overlay_mesh(0, true);
    m_100.push_back(window_id);
    typedef void (*activate_fn)(Game_window *);
    Game_window *window = m_windows[window_id];
    ((activate_fn *)(*(void ***)window))[0x18 / sizeof(void *)](window);
    rgl_window_manager.set_mouse_visible(m_windows[m_100.back()]->mouse_visible());
}

__attribute__((used)) inline void Game_screen::pop_active_window()
{
    rgl_window_manager.set_overlay_mesh(0, true);
    m_windows[m_100.back()]->deactivate();
    m_100.pop_back();
    if (m_100.empty())
        return;
    typedef void (*reactivate_fn)(Game_window *);
    Game_window *window = m_windows[m_100.back()];
    ((reactivate_fn *)(*(void ***)window))[0x28 / sizeof(void *)](window);
    typedef bool (*mouse_visible_fn)(Game_window *);
    window = m_windows[m_100.back()];
    rgl_window_manager.set_mouse_visible(
        ((mouse_visible_fn *)(*(void ***)window))[0x58 / sizeof(void *)](window));
}
