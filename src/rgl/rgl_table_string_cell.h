// rglTable_string_cell: a table cell that holds a text value.

#ifndef WBRE_RGL_TABLE_STRING_CELL_H
#define WBRE_RGL_TABLE_STRING_CELL_H

#include "rgl_string.h"
#include "rgl_widget.h"

class rglTable_string_cell : public rglWidget_base
{
  public:
    rglString get_value_text() const
    {
        return m_text;
    }

    char pad_308[0x318 - 0x308];
    rglString m_text; // 0x318
};

#endif
