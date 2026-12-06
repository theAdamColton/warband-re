// rglWindow_manager::dispatch_message body.
//
// Weak/inline like the rest of the window manager, but split into its own
// header because it needs the widget types (rgl_widget.h drags in the
// resource manager) and rgl_window_manager.h is included from contexts that
// must not pull them in.

#ifndef WBRE_RGL_WINDOW_MANAGER_DISPATCH_H
#define WBRE_RGL_WINDOW_MANAGER_DISPATCH_H

#include "rgl_window_manager.h"
#include "../src/rgl/rgl_popup.h"
#include "../src/rgl/rgl_widget.h"

// WBRE_EQUIV _ZN17rglWindow_manager16dispatch_messageE15rglWindow_event: GCC -O2
// speculatively devirtualizes the focused widget's get_type() to rglWidget_base::get_type
// (the only override visible in this standalone TU) and short-circuits slot==&base::get_type
// to the popup path, because the base returns 0 != 15; the target TU saw the full widget
// hierarchy and kept the plain call [vtable+0x1d8]. Identical logic: the base-slot
// short-circuit reaches the same popup the target's call yields (0 != 15), and every other
// slot - including a null one - goes through the vtable exactly as the target does.
inline void rglWindow_manager::dispatch_message(rglWindow_event event)
{
    if (m_18)
    {
        if (event == (rglWindow_event)1)
        {
            // Mouse-movement events only reach the focused widget when it is
            // a scrollbar (widget type 15).
            if (m_18->get_type() != 15)
                goto popup;
        }
        else if ((((int)event - 2) & ~2) == 0)
        {
            goto popup;
        }
        // The focused widget handles the event; shared by the scrollbar and
        // the general-dispatch paths.
        m_18->handle_event(event);
        if (m_18)
            return;
        // The focused widget closed itself; still forward to the topmost popup.
        goto popup_unchecked;
    }
popup:
    // The message log entry point forwards anything the focused widget did
    // not swallow to the topmost popup.
    if (!m_popups.empty())
        m_popups[m_popups.size() - 1]->handle_event(event);
    return;
popup_unchecked:
    m_popups[m_popups.size() - 1]->handle_event(event);
}

#endif