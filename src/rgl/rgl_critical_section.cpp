// Out-of-line methods for rglCritical_section.

#include "rgl_gl_common.h"

bool rglCritical_section::is_hold()
{
    return SDL_AtomicGet(&m_atomic) != -1;
}

void rglCritical_section::enter(bool nested)
{
    if (!nested)
        return;
    pthread_mutex_lock(&m_mutex);
    SDL_AtomicAdd(&m_atomic, 1);
    SDL_AtomicGet(&m_atomic);
}

void rglCritical_section::leave(bool nested)
{
    if (!nested)
        return;
    SDL_AtomicAdd(&m_atomic, -1);
    SDL_AtomicGet(&m_atomic);
    pthread_mutex_unlock(&m_mutex);
}
