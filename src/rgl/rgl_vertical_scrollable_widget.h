// rglVertical_scrollable_widget: a rglScrollable_widget whose board grows with its children.

#ifndef WBRE_RGL_VERTICAL_SCROLLABLE_WIDGET_H
#define WBRE_RGL_VERTICAL_SCROLLABLE_WIDGET_H

#include "rgl_scrollable_widget.h"

class rglVertical_scrollable_widget : public rglScrollable_widget
{
  public:
    virtual ~rglVertical_scrollable_widget() {}

    // WBRE_WIP _ZN29rglVertical_scrollable_widget45update_board_size_and_position_using_childrenEv: codegen only — target pre-computes the child count (sub/sar 3/test) before a bottom-tested loop while ours top-tests pointers, keeps the board in rdi and reloads it into rbp (ours keeps it in rbx), and folds max into the accumulator (maxss xmm2/xmm1, val) vs our maxss-into-val + movaps; same stores, calls and semantics [demoted seed=0x57948b9e41d09605: run #10 (ptr): stop mismatch: target=pages vs ours=steps]
    void update_board_size_and_position_using_children()
    {
        rglContainer_widget *board = f_830;
        rglVec2 max_size = {0.0f, 0.0f};
        for (rglWidget_base *child : board->m_children)
        {
            max_size.x = max_size.x < child->local_position.x + child->layout_size.x
                             ? child->local_position.x + child->layout_size.x
                             : max_size.x;
            max_size.y = max_size.y < child->local_position.y + child->layout_size.y
                             ? child->local_position.y + child->layout_size.y
                             : max_size.y;
        }
        board->set_size(max_size);
        if (layout_size.y > max_size.y)
        {
            board->local_position.x = 0;
            board->local_position.y = layout_size.y - max_size.y;
            if (board->parent != nullptr)
                board->parent->update_child(board);
            board->update_children();
        }
        update_sliders();
    }
};

#endif