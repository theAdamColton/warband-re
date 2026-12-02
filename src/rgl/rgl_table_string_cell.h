// rglTable_string_cell: a table cell that holds a text value.
// WBRE_WIP _ZN20rglTable_string_cellD0Ev: vptr reset to rglTable_cell vtable missing (inherited from rglWidget_base in our source)
// WBRE_WIP _ZN20rglTable_string_cellD1Ev: vptr reset to rglTable_cell vtable missing (inherited from rglWidget_base in our source)
// WBRE_WIP _ZN20rglTable_string_cellD2Ev: vptr reset to rglTable_cell vtable missing (inherited from rglWidget_base in our source)

#ifndef WBRE_RGL_TABLE_STRING_CELL_H
#define WBRE_RGL_TABLE_STRING_CELL_H

#include <strings.h>

#include "rgl_string.h"
#include "rgl_table_cell.h"
#include "rgl_widget.h"

class rglTable_string_cell : public rglWidget_base
{
  public:
    ~rglTable_string_cell() {}

    virtual bool is_smaller_than(rglTable_cell *other) const
    {
        rglTable_string_cell *o = (rglTable_string_cell *)other;
        if (m_text.length == 0)
            return false;
        if (o->m_text.length == 0)
            return true;
        return strcasecmp(m_text.char_p(), o->m_text.char_p()) < 0;
    }

    rglString get_value_text() const
    {
        return m_text;
    }

    char pad_308[0x318 - 0x308];
    rglString m_text; // 0x318
};

#endif
