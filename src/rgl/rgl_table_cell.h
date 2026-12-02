// rglTable_cell and derived cell types for table widgets.

#ifndef WBRE_RGL_TABLE_CELL_H
#define WBRE_RGL_TABLE_CELL_H

#include "rgl_widget.h"

class rglTable_cell : public rglWidget_base
{
  public:
    virtual bool is_smaller_than(rglTable_cell *other) const = 0;

  public:
    char pad_308[0x314 - 0x308];
    int value_i;                  // 0x314
    unsigned long long value_u64; // 0x318
};

class rglTable_int_cell : public rglTable_cell
{
  public:
    virtual bool is_smaller_than(rglTable_cell *other) const
    {
        return other->value_i > value_i;
    }
};

class rglTable_uint64_cell : public rglTable_cell
{
  public:
    virtual bool is_smaller_than(rglTable_cell *other) const
    {
        return other->value_u64 > value_u64;
    }
};

#endif
