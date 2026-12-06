// rglVertical_scrollable_widget: a rglScrollable_widget whose board grows with its children.

#ifndef WBRE_RGL_VERTICAL_SCROLLABLE_WIDGET_H
#define WBRE_RGL_VERTICAL_SCROLLABLE_WIDGET_H

#include "rgl_scrollable_widget.h"

class rglVertical_scrollable_widget : public rglScrollable_widget
{
  public:
    virtual ~rglVertical_scrollable_widget() {}

    // WBRE_EQUIV _ZN29rglVertical_scrollable_widget45update_board_size_and_position_using_childrenEv: identical logic/calls and identical instruction sequence; the only difference is scheduling: the accumulator init `movaps xmm2,xmm1` is emitted before the range-for's (end-begin)>>3 emptiness guard in the target but after it in ours (same total size, same offsets from the loop body onward)
    void update_board_size_and_position_using_children()
    {
        rglVec2 max_size = {0.0f, 0.0f};
        if (f_830->m_children.size() != 0)
        {
            std::vector<rglWidget_base *>::iterator it = f_830->m_children.begin();
            do
            {
                rglWidget_base *child = *it;
                float x = child->local_position.x + child->layout_size.x;
                max_size.x = max_size.x > x ? max_size.x : x;
                float y = child->local_position.y + child->layout_size.y;
                max_size.y = max_size.y > y ? max_size.y : y;
                ++it;
            } while (it != f_830->m_children.end());
        }
        f_830->set_size(max_size);
        if (layout_size.y > max_size.y)
        {
            rglContainer_widget *board = f_830;
            board->local_position.x = 0;
            board->local_position.y = layout_size.y - max_size.y;
            if (board->parent != nullptr)
                board->parent->update_child(board);
            else
                board->position = board->local_position;
            board->update_children();
        }
        update_sliders();
    }
};

#endif