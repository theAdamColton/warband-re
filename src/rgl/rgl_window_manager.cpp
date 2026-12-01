// rglWindow_manager out-of-line methods.

#include "../../include/rgl_window_manager.h"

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
