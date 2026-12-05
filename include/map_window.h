// Reconstructed Map_window: a game window that occupies the full screen.
// Inherits from Game_window (vtable + int members + two rglStrings, 0x150
// bytes); adds an rglString at 0x1d8, an rglString at 0x270, an int at 0x308,
// and load_state fields at 0x43c+.

#ifndef WBRE_MAP_WINDOW_H
#define WBRE_MAP_WINDOW_H

#include "game_window.h"
#include "language_manager.h"
#include "rgl_math.h"
#include "rgl_window_manager.h"
#include "../src/rgl/rgl_io.h"
#include "../src/rgl/rgl_renderer.h"
#include "../src/rgl/rgl_text_box.h"
#include "widget_create.h"

class Map_window : public Game_window
{
  public:
    virtual ~Map_window() {}
    virtual bool full_screen()
    {
        return true;
    }
    // WBRE_EQUIV _ZN10Map_window13mouse_visibleEv: same tests; GCC inverts the
    // m_4ea1 branch and keeps the float compare cold, giving 56 vs 67 bytes
    virtual bool mouse_visible()
    {
        if (!rgl_renderer.m_d6ac)
            return true;
        return rgl_window_manager.m_4ea0 && (rgl_window_manager.m_4ea1 || rgl_window_manager.m_feb8 <= 0.5f);
    }
    virtual void deactivate()
    {
        rgl_window_manager.clear_all();
        field_308 = -1;
        string_270 = "";
    }
    virtual void save_state(rglIO_Stream &stream) const
    {
        stream << vec_43c;
        stream << vec_44c;
        stream << f_45c;
        stream << f_460;
        stream << f_464;
    }
    virtual void load_state(rglIO_Stream &stream)
    {
        stream >> vec_43c;
        stream >> vec_44c;
        stream >> f_45c;
        stream >> f_460;
        stream >> f_464;
    }

    // WBRE_EQUIV _ZN10Map_window17open_chat_textboxEv: same creation/configuration/focus sequence,
    // calls and stores; the target keeps the early set_text slot in r12 (so it pushes an extra
    // callee-saved register and uses a 0x168 frame), while our GCC reuses r14 for both the early
    // slot and the text box and places the temporaries 0x10 higher (register/stack allocation only).
    virtual void open_chat_textbox()
    {
        if (!m_text_box)
        {
            int unknown = 0;
            float f4 = 0.02f;
            float f3 = 0.6f;
            float f2 = 0.5f;
            float f1 = 0.2f;
            m_text_box = widget_create_text_box_simple(m_container, "", "", f1, f2, f3, f4, unknown);

            m_chat_widget = new rglWidget_base();
            m_chat_widget->set_position(rglVec2{0.2f, 0.53f});
            {
                unsigned int value = 0x200;
                rglVec2 text_size = {0.02f, 0.02f};
                typedef void (*set_text_size_fn)(rglWidget_base *, const rglVec2 &);
                ((set_text_size_fn *)(*(void ***)m_chat_widget))[0x100 / sizeof(void *)](m_chat_widget,
                                                                                         text_size);
                typedef void (*set_text_flags_fn)(rglWidget_base *, const unsigned int &);
                ((set_text_flags_fn *)(*(void ***)m_chat_widget))[0x110 / sizeof(void *)](m_chat_widget,
                                                                                          value);
                unsigned int color = 0xffffffff;
                typedef void (*set_text_color_fn)(rglWidget_base *, const unsigned int &);
                ((set_text_color_fn *)(*(void ***)m_chat_widget))[0x180 / sizeof(void *)](m_chat_widget,
                                                                                          color);
            }
            typedef void (*add_child_fn)(rglContainer_widget *, rglWidget_base *);
            ((add_child_fn *)(*(void ***)m_container))[0x1e8 / sizeof(void *)](m_container, m_chat_widget);
        }

        m_chat_widget->set_text(language_manager.get_text(rglString("ui_command_line")));
        m_text_box->unhide();
        m_chat_widget->unhide();
        m_text_box->focus_obtained();
        *reinterpret_cast<char *>(reinterpret_cast<char *>(m_text_box) + 0x329) = 0;
        m_text_box->set_text(string_1d8);
    }

  private:
    rglContainer_widget *m_container; // 0x150
    char pad_158[0x1c8 - 0x158];      // 0x158
    rglText_box_simple *m_text_box;   // 0x1c8
    rglWidget_base *m_chat_widget;    // 0x1d0
    rglString string_1d8;             // 0x1d8
    rglString string_270;             // 0x270
    int field_308;                    // 0x308
    char pad_30c[0x43c - 0x30c];      // 0x30c
    rglVec3 vec_43c;                  // 0x43c
    rglVec3 vec_44c;                  // 0x44c
    float f_45c;                      // 0x45c
    float f_460;                      // 0x460
    float f_464;                      // 0x464
};

#endif
