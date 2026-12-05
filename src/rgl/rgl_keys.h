// rglKeys: keyboard state, one int per key code for this frame and the last.

#ifndef WBRE_RGL_KEYS_H
#define WBRE_RGL_KEYS_H

#include "rgl_string.h"

// 0xc78 bytes.
class rglKeys
{
  public:
    ~rglKeys()
    {
        if (m_at_0xc38)
            delete m_at_0xc38;
    }

    int down[0x100];             // 0x000 key held this frame
    int was_down[0x100];         // 0x400 key held last frame
    char pad_800[0xc00 - 0x800]; // 0x800
    float mouse_dx;              // 0xc00 mouse movement this frame
    float mouse_dy;              // 0xc04
    int mouse_rel_x;             // 0xc08 last relative mouse dx stored by the window tick
    int mouse_rel_y;             // 0xc0c last relative mouse dy stored by the window tick
    char pad_c10[0xc38 - 0xc10]; // 0xc10
    void *m_at_0xc38;            // 0xc38
    char pad_c40[0xc50 - 0xc40]; // 0xc40
    int sdl_rel_x;               // 0xc50 SDL_GetRelativeMouseState output
    int sdl_rel_y;               // 0xc54 SDL_GetRelativeMouseState output
    int mouse_wheel;             // 0xc58 wheel delta this frame (+-120)
    char pad_c5c[0xc64 - 0xc5c]; // 0xc5c
    int m_c64;                   // 0xc64 set when a mouse-move message was requested
    char pad_c68[0xc78 - 0xc68]; // 0xc68

    __attribute__((noinline)) rglString get_key_description(int key)
    {
        rglString description("unknown");
        switch (key)
        {
        case 0x01:
            description = "Esc";
            break;
        case 0x02:
            description = "1";
            break;
        case 0x03:
            description = "2";
            break;
        case 0x04:
            description = "3";
            break;
        case 0x05:
            description = "4";
            break;
        case 0x06:
            description = "5";
            break;
        case 0x07:
            description = "6";
            break;
        case 0x08:
            description = "7";
            break;
        case 0x09:
            description = "8";
            break;
        case 0x0a:
            description = "9";
            break;
        case 0x0b:
            description = "0";
            break;
        case 0x0c:
            description = "-";
            break;
        case 0x0d:
            description = "=";
            break;
        case 0x0e:
            description = "Back Space";
            break;
        case 0x0f:
            description = "Tab";
            break;
        case 0x10:
            description = "Q";
            break;
        case 0x11:
            description = "W";
            break;
        case 0x12:
            description = "E";
            break;
        case 0x13:
            description = "R";
            break;
        case 0x14:
            description = "T";
            break;
        case 0x15:
            description = "Y";
            break;
        case 0x16:
            description = "U";
            break;
        case 0x17:
            description = "I";
            break;
        case 0x18:
            description = "O";
            break;
        case 0x19:
            description = "P";
            break;
        case 0x1a:
            description = "[";
            break;
        case 0x1b:
            description = "]";
            break;
        case 0x1c:
            description = "Enter";
            break;
        case 0x1d:
            description = "Ctrl (left)";
            break;
        case 0x1e:
            description = "A";
            break;
        case 0x1f:
            description = "S";
            break;
        case 0x20:
            description = "D";
            break;
        case 0x21:
            description = "F";
            break;
        case 0x22:
            description = "G";
            break;
        case 0x23:
            description = "H";
            break;
        case 0x24:
            description = "J";
            break;
        case 0x25:
            description = "K";
            break;
        case 0x26:
            description = "L";
            break;
        case 0x27:
            description = ";";
            break;
        case 0x28:
            description = "'";
            break;
        case 0x29:
            description = "~";
            break;
        case 0x2a:
            description = "Shift (left)";
            break;
        case 0x2b:
            description = "\\";
            break;
        case 0x2c:
            description = "Z";
            break;
        case 0x2d:
            description = "X";
            break;
        case 0x2e:
            description = "C";
            break;
        case 0x2f:
            description = "V";
            break;
        case 0x30:
            description = "B";
            break;
        case 0x31:
            description = "N";
            break;
        case 0x32:
            description = "M";
            break;
        case 0x33:
            description = ",";
            break;
        case 0x34:
            description = ".";
            break;
        case 0x35:
            description = "/";
            break;
        case 0x36:
            description = "Shift (right)";
            break;
        case 0x37:
            description = "Numpad *";
            break;
        case 0x38:
            description = "Alt (left)";
            break;
        case 0x39:
            description = "Space";
            break;
        case 0x3a:
            description = "Caps Lock";
            break;
        case 0x3b:
            description = "F1";
            break;
        case 0x3c:
            description = "F2";
            break;
        case 0x3d:
            description = "F3";
            break;
        case 0x3e:
            description = "F4";
            break;
        case 0x3f:
            description = "F5";
            break;
        case 0x40:
            description = "F6";
            break;
        case 0x41:
            description = "F7";
            break;
        case 0x42:
            description = "F8";
            break;
        case 0x43:
            description = "F9";
            break;
        case 0x44:
            description = "F10";
            break;
        case 0x47:
            description = "Numpad 7";
            break;
        case 0x48:
            description = "Numpad 8";
            break;
        case 0x49:
            description = "Numpad 9";
            break;
        case 0x4a:
            description = "Numpad -";
            break;
        case 0x4b:
            description = "Numpad 4";
            break;
        case 0x4c:
            description = "Numpad 5";
            break;
        case 0x4d:
            description = "Numpad 6";
            break;
        case 0x4e:
            description = "Numpad +";
            break;
        case 0x4f:
            description = "Numpad 1";
            break;
        case 0x50:
            description = "Numpad 2";
            break;
        case 0x51:
            description = "Numpad 3";
            break;
        case 0x52:
            description = "Numpad 0";
            break;
        case 0x53:
            description = "Numpad .";
            break;
        case 0x57:
            description = "F11";
            break;
        case 0x58:
            description = "F12";
            break;
        case 0x9c:
            description = "Numpad Enter";
            break;
        case 0x9d:
            description = "Ctrl (right)";
            break;
        case 0xb5:
            description = "Numpad /";
            break;
        case 0xb8:
            description = "Alt (right)";
            break;
        case 0xc7:
            description = "Home";
            break;
        case 0xc8:
            description = "Up Arrow";
            break;
        case 0xc9:
            description = "Page Up";
            break;
        case 0xcb:
            description = "Left Arrow";
            break;
        case 0xcd:
            description = "Right Arrow";
            break;
        case 0xcf:
            description = "End";
            break;
        case 0xd0:
            description = "Down Arrow";
            break;
        case 0xd1:
            description = "Page Down";
            break;
        case 0xd2:
            description = "Insert";
            break;
        case 0xd3:
            description = "Delete";
            break;
        case 0xe0:
            description = "Left Mouse Btn";
            break;
        case 0xe1:
            description = "Right Mouse Btn";
            break;
        case 0xe2:
            description = "Middle Mouse Btn";
            break;
        case 0xe3:
            description = "Mouse Btn 4";
            break;
        case 0xe4:
            description = "Mouse Btn 5";
            break;
        case 0xe5:
            description = "Mouse Btn 6";
            break;
        case 0xe6:
            description = "Mouse Btn 7";
            break;
        case 0xe7:
            description = "Mouse Btn 8";
            break;
        case 0xee:
            description = "Scroll Up";
            break;
        case 0xef:
            description = "Scroll Down";
            break;
        }
        return description;
    }

    int shorts_to_int(short &a, short &b);
    void int_to_shorts(int &a, short &b, short &c);

    // Pressed this frame, not held last frame.
    bool clicked(int key) const
    {
        return key >= 0 && down[key] && !was_down[key];
    }
};

extern rglKeys rgl_keys;

#endif
