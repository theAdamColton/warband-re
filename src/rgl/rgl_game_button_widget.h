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
    // and tails into rglWidget_base::set_text. Left unreconstructed:
    //  - with the extern call, the body is byte-identical except 15 bytes of GCC
    //    argument-setup scheduling around the measure call (rsi=text / movaps
    //    scale->xmm0 hoisted out of vs sunk into the font-null branch); EQUIV then
    //    errors because the stripped measure helper (0xebb4d0) has no target symbol
    //    for the fuzzer to resolve;
    //  - defining measure + its static UTF-8 tokenizer (0xeba860) locally instead
    //    makes the fuzzer execute our copy while it stubs the binary's 0xebb4d0,
    //    so the two sides diverge (target=ret vs ours=fault).
    // Needs a harness-side mapping for 0xebb4d0 (or an exact-scheduling match).

    bool f_318; // 0x318
    int f_31c;  // 0x31c
    int f_320;  // 0x320
};

#endif
