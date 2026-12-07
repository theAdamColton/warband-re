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
#include "../src/rgl/rgl_simple_button.h"
#include "../src/rgl/rgl_widget.h"

// The focused widget's get_type() must stay a plain virtual call ([vtable+0x1d8]):
// with only rglWidget_base's own override visible here GCC -O2 devirtualizes it
// and short-circuits the type test, so one subclass that overrides get_type
// (rglSimple_button) is included to keep the call indirect, as in the target.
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
    if (m_popups.begin() == m_popups.end())
        return;
    m_popups[m_popups.size() - 1]->handle_event(event);
    return;
popup_unchecked:
    m_popups[m_popups.size() - 1]->handle_event(event);
}

#endif