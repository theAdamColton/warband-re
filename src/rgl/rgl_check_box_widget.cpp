// rglCheck_box_widget: out-of-line virtuals.

#include "rgl_check_box_widget.h"

bool rglCheck_box_widget::handle_event(rglWindow_event e)
{
    if (!(e & 0x10))
        return false;
    rgl_window_manager.play_click_sound();
    m_button->field_318 = !m_button->field_318;
    add_event((rglWindow_event)0x10000);
    set_value_i(!value_i);
    return true;
}