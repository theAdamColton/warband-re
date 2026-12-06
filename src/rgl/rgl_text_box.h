// rglText_box and rglText_box_simple: text input widgets.

#ifndef WBRE_RGL_TEXT_BOX_H
#define WBRE_RGL_TEXT_BOX_H

#include "rgl_button.h"

#include "../../include/basic_game.h"
#include "../../include/rgl_window_manager.h"

// Number of UTF-8 code points in `text` (the game caps this at 2048).
static int __attribute__((noinline)) rgl_text_box_char_count(const rglString &text)
{
    int const length = text.get_length();
    int count = 0;
    int i = 0;
    while (i < length && count < 0x800)
    {
        unsigned char c = (unsigned char)text[i];
        if ((unsigned char)(c + 0x10) < 5 && i + 3 < length)
            i += 4;
        else if ((unsigned char)(c + 0x20) < 0x10 && i + 2 < length)
            i += 3;
        else if ((unsigned char)(c + 0x3e) < 0x1e)
        {
            if (i + 1 >= length)
                return count;
            i += 2;
        }
        else
            i += 1;
        count++;
    }
    return count;
}

// Encodes one code point as UTF-8, returning the number of bytes written.
static int rgl_text_box_encode_utf8(int code, char *out)
{
    unsigned char b = (unsigned char)code;
    if (code < 0x80)
    {
        out[0] = (char)b;
        return 1;
    }
    if (code < 0x7ff)
    {
        out[0] = (char)(((unsigned char)(code >> 6)) | 0xc0);
        out[1] = (char)((b & 0x3f) | 0x80);
        return 2;
    }
    out[0] = (char)(((unsigned char)(code >> 12)) | 0xe0);
    out[1] = (char)((((unsigned char)(code >> 6)) & 0x3f) | 0x80);
    out[2] = (char)((b & 0x3f) | 0x80);
    return 3;
}

class rglText_box : public rglButton_base
{
  public:
    rglText_box()
    {
        f_330 = false;
        f_328 = false;
        has_focus = false;
        f_32a = false;
        f_32c = 0x1c;
    }

    ~rglText_box()
    {
        if (has_focus)
        {
            has_focus = false;
            rgl_window_manager.m_4ea4 = false;
            add_event((rglWindow_event)0x10000);
            rgl_window_manager.m_18 = nullptr;
        }
    }
    virtual void set_value_i(int v) __attribute__((noinline))
    {
        if (f_330)
        {
            value_i = v;
            if (f_300 - f_2fc <= 0)
            {
                value_i = -1;
                set_text(rglString(""));
            }
            else
            {
                int clamped = v;
                if (clamped < f_2fc)
                    clamped = f_2fc;
                else if (clamped >= f_300)
                    clamped = f_300 - 1;
                value_i = clamped;
                rglString s;
                s.append(value_i);
                set_text(s);
            }
        }
    }
    bool is_language_chinese();
    virtual int get_type()
    {
        return 6;
    }

    virtual void render(rglRender_context *ctx, float &time, const rglVec2 &a, const rglVec2 &b)
    {
        if (has_focus)
        {
            state_314 = 0;
            mesh_flags[4] = false;
            mesh_flags[3] = true;
            mesh_flags[5] = false;
        }
        else
        {
            state_314 = 1;
            mesh_flags[4] = true;
            mesh_flags[5] = false;
            mesh_flags[3] = false;
        }
        rglWidget_base::render(ctx, time, a, b);
    }

    // WBRE_EQUIV _ZN11rglText_box14focus_releasedEv: same focus state reset and speculative add_event call; GCC loads the vtable pointer before the m_18 store and leaves the add_event target relocation unresolved, changing instruction selection only
    virtual void focus_released()
    {
        rgl_window_manager.m_18 = nullptr;
        has_focus = false;
        rgl_window_manager.m_4ea4 = false;
        add_event((rglWindow_event)0x10000);
    }

    virtual void focus_obtained()
    {
        if (rgl_window_manager.m_18 && rgl_window_manager.m_18 != this)
            rgl_window_manager.m_18->focus_released();
        if (rgl_window_manager.m_18 != this)
        {
            has_focus = true;
            rgl_window_manager.m_18 = this;
            focus_timer.start_msec = rgl_cur_msec[focus_timer.type];
            rgl_window_manager.m_4ea4 = true;
        }
    }

    // WBRE_EQUIV _ZN11rglText_box12handle_eventE15rglWindow_event: same event/key handling, UTF-8 editing and focus/click flow; our GCC keeps the vtable calls out of line and uses local UTF-8/count helpers, so frame and relocation layout differ (1622 vs 1682 bytes)
    virtual bool handle_event(rglWindow_event e)
    {
        bool result = false;
        bool changed = false;

        if (e == (rglWindow_event)2)
        {
            f_328 = true;
            goto base;
        }
        if (e == (rglWindow_event)4)
        {
            f_328 = false;
            goto base;
        }
        if (!has_focus)
        {
            if (e == (rglWindow_event)0x10)
                goto focus_gained;
            goto base;
        }
        if (e == (rglWindow_event)0x1000)
            goto key_event;
        if (e != (rglWindow_event)0x10)
            goto base;
        if (f_328)
            goto base;

        if (f_330)
        {
            int value = 0;
            if (text.get_length() > 0)
                value = (int)strtol(text.char_p(), nullptr, 10);
            set_value_i(value);
        }

        goto check_mouse;

        {
            int key;
            int char_count;

        key_event:
            key = rgl_window_manager.m_4eac;
            char_count = rgl_text_box_char_count(text);
            changed = false;

            if (f_330)
            {
                int digit = key - '0';
                if ((unsigned)digit <= 9)
                {
                    int value = 0;
                    if (text.get_length() > 0)
                        value = (int)strtol(text.char_p(), nullptr, 10);
                    int saved = f_2fc;
                    f_2fc = 0;
                    set_value_i(digit + value * 10);
                    f_2fc = saved;
                    goto after_key;
                }
                if (key == 8)
                {
                    int length = text.get_length();
                    if (length < 1)
                        goto after_key;
                    text.delete_range(length - 1, 1);
                    update_text();
                    goto after_key;
                }
                goto after_key;
            }

            if (basic_game.char_buffer[0] != 0)
            {
                for (int *p = basic_game.char_buffer; *p != 0; p++)
                {
                    char bytes[3];
                    int count = rgl_text_box_encode_utf8(*p, bytes);
                    for (int i = 0; i < count; i++)
                        text.append(bytes[i]);
                    if (is_language_chinese() && count > 1)
                        text.append(' ');
                }
                update_text();
                for (int i = 0; i < 50; i++)
                    basic_game.char_buffer[i] = 0;
                changed = true;
                goto after_key;
            }

            if (key < 0x20)
            {
                if (key != 8)
                    goto after_key;

                int length = text.get_length();
                if (length < 1)
                {
                    update_text();
                    goto after_key;
                }

                int count = 1;
                unsigned char c = (unsigned char)text[length - 1];
                if (is_language_chinese() && c == ' ' && length > 1)
                {
                    c = (unsigned char)text[length - 2];
                    if ((c & 0xc0) == 0x80)
                        count = 2;
                }
                if ((c & 0xc0) == 0x80 && count < length)
                {
                    count++;
                    int index = length - count;
                    while (true)
                    {
                        unsigned char cc = (unsigned char)text[index];
                        if ((cc & 0xc0) != 0x80 || length <= count)
                            break;
                        count++;
                        index--;
                    }
                }
                text.delete_range(length - count, count);
                update_text();
                goto after_key;
            }

            if (f_32c <= char_count || (key & 0xfffffffd) == 0x3c)
                goto after_key;

            {
                char bytes[3];
                int count = rgl_text_box_encode_utf8(key, bytes);
                for (int i = 0; i < count; i++)
                    text.append(bytes[i]);
                if (is_language_chinese() && count > 1)
                    text.append(' ');
                update_text();
            }

        after_key:
            if (key == 0xd || key == 0x1b)
            {
                if (!f_330)
                {
                    result = true;
                    if (changed)
                        goto base;
                    goto focus_release;
                }

                result = true;
                {
                    int value = 0;
                    if (text.get_length() > 0)
                        value = (int)strtol(text.char_p(), nullptr, 10);
                    set_value_i(value);
                }
                goto check_mouse;
            }

            result = true;
            goto base;
        }

    focus_gained:
        focus_obtained();
        result = true;
        rgl_window_manager.play_click_sound();
        if (f_32a)
        {
            set_text(rglString(""));
            set_text_color(0xff000000);
            f_32a = false;
        }
        goto base;

    check_mouse:
        if (e == (rglWindow_event)0x1000)
        {
            if (!changed)
                goto focus_release;
            goto base;
        }
        if (e != (rglWindow_event)0x10)
            goto base;
        if (rgl_window_manager.m_mouse_pos.x > 1.0f)
            goto base;
        if (rgl_window_manager.m_mouse_pos.y > 0.75f)
            goto base;
        if (rgl_window_manager.m_mouse_pos.x < 0.0f)
            goto base;
        if (rgl_window_manager.m_mouse_pos.y < 0.0f)
            goto base;
        goto focus_release;

    focus_release:
        rgl_window_manager.play_click_sound();
        focus_released();
        goto base;

    base:
        if (rglWidget_base::handle_event(e))
            result = true;
        return result;
    }

  protected:
    rglTimer focus_timer; // 0x318
    bool f_328;           // 0x328
    bool has_focus;       // 0x329
    bool f_32a;           // 0x32a
    char pad_32b[1];      // 0x32b
    int f_32c;            // 0x32c
    bool f_330;           // 0x330
    char pad_331[7];      // 0x331
};

class rglText_box_simple : public rglText_box
{
  public:
    // The class adds no members, so this only runs rglText_box's focus cleanup and
    // then rglButton_base's; it is spelled out because the binary owns these two
    // out-of-line thunks (vtable slots 2 and 3).
    ~rglText_box_simple() {}

    virtual int get_type()
    {
        return 7;
    }

    // Drops the four border/cursor meshes and rebuilds them from the current
    // text size: the box is 1.3x the text height tall, the left/right borders
    // are a quarter of that width each and the cursor sits on the left edge.
    // WBRE_EQUIV _ZN18rglText_box_simple18set_text_box_widthERKf: same four mesh deletes, the devirtualised
    // set_text_position/set_size/set_mesh/set_mesh_repeat_x calls with identical vec operands; GCC schedules the
    // border computation around the rglString temporary differently (reloads it from [rsp+4], 16B larger frame)
    virtual void set_text_box_width(const float &w)
    {
        if (meshes[RGL_WIDGET_MESH_1])
        {
            delete meshes[RGL_WIDGET_MESH_1];
            meshes[RGL_WIDGET_MESH_1] = 0;
        }
        if (meshes[RGL_WIDGET_MESH_2])
        {
            delete meshes[RGL_WIDGET_MESH_2];
            meshes[RGL_WIDGET_MESH_2] = 0;
        }
        if (meshes[RGL_WIDGET_MESH_0])
        {
            delete meshes[RGL_WIDGET_MESH_0];
            meshes[RGL_WIDGET_MESH_0] = 0;
        }
        if (meshes[RGL_WIDGET_MESH_8])
        {
            delete meshes[RGL_WIDGET_MESH_8];
            meshes[RGL_WIDGET_MESH_8] = 0;
        }

        float const text_h = text_size.x;
        float const height = text_h * 1.3f;
        set_text_position(rglVec2{text_h * 0.15f, text_h * 0.45f});
        set_size(rglVec2{w - text_h * 0.3f, height});

        float const border = height * 0.25f;
        {
            rglString name("text_box_border_l");
            set_mesh(RGL_WIDGET_MESH_1, rgl_rm.get_mesh(name)->create_copy(), rglVec2{0.0f, 0.0f},
                     rglVec2{border, height});
        }
        {
            rglString name("text_box_border_r");
            set_mesh(RGL_WIDGET_MESH_2, rgl_rm.get_mesh(name)->create_copy(), rglVec2{w - border, 0.0f},
                     rglVec2{w, height});
        }
        {
            rglString name("text_box_border_m");
            set_mesh_repeat_x(RGL_WIDGET_MESH_0, rgl_rm.get_mesh(name)->create_copy(), rglVec2{border, 0.0f},
                              rglVec2{w - border, height});
        }
        {
            rglString name("text_box_cursor");
            set_mesh(RGL_WIDGET_MESH_8, rgl_rm.get_mesh(name)->create_copy(), rglVec2{0.0f, 0.0f},
                     rglVec2{border, height});
        }
    }
};

#endif
