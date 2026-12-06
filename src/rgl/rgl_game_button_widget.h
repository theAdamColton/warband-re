// rglGame_button_widget: a game-specific button widget.

#ifndef WBRE_RGL_GAME_BUTTON_WIDGET_H
#define WBRE_RGL_GAME_BUTTON_WIDGET_H

#include "rgl_button.h"

class rglGame_button_widget : public rglButton_base
{
  public:
    rglGame_button_widget()
    {
        f_318 = false;
        f_31c = 0;
        f_320 = 1;
    }

    ~rglGame_button_widget() {}
    virtual int get_type()
    {
        return 10;
    }

    // rglGame_button_widget also overrides rglWidget_base::set_text (vtable slot
    // 53, 0xed7ba0, 429B, weak). It measures the text with rgl_measure_text_width
    // (extern-only/undefined in rgl_widget.h), scales the text size to the layout
    // box, sets text_position (inline when the vtable still carries the base impl)
    // and tails into rglWidget_base::set_text. Left unreconstructed: the equiv
    // fuzzer rejects the undefined rgl_measure_text_width call (unresolved reloc,
    // gate: ERROR), and that function's real body needs an unnamed static UTF-8
    // tokenizer (0xeba860, 505B) that is not reconstructed yet. Reconstruct
    // measure + tokenizer first, then re-add this override.

    bool f_318; // 0x318
    int f_31c;  // 0x31c
    int f_320;  // 0x320
};

#endif
