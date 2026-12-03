// rglTable_cell and derived cell types for table widgets.

#ifndef WBRE_RGL_TABLE_CELL_H
#define WBRE_RGL_TABLE_CELL_H

#include "rgl_widget.h"

class rglTable_cell : public rglWidget_base
{
  public:
    virtual bool is_smaller_than(rglTable_cell *other) const
    {
        return false;
    }
    virtual rglString get_value_text() const
    {
        return "";
    }

  public:
    union
    {
        int value_i;
        bool value_bool;
    }; // 0x314
    unsigned long long value_u64; // 0x318
};

class rglTable_int_cell : public rglTable_cell
{
  public:
    ~rglTable_int_cell() {}

    virtual bool is_smaller_than(rglTable_cell *other) const
    {
        return other->value_i > value_i;
    }
    virtual rglString get_value_text() const
    {
        rglString s;
        s.append(value_i);
        return s;
    }
};

class rglTable_uint64_cell : public rglTable_cell
{
  public:
    ~rglTable_uint64_cell() {}

    virtual bool is_smaller_than(rglTable_cell *other) const
    {
        return other->value_u64 > value_u64;
    }
    virtual rglString get_value_text() const
    {
        rglString s;
        s.append(value_u64);
        return s;
    }
};

class rglTable_bool_cell : public rglTable_cell
{
  public:
    ~rglTable_bool_cell() {}

    virtual bool is_smaller_than(rglTable_cell *other) const
    {
        if (value_bool)
            return false;
        return other->value_bool;
    }
    virtual rglString get_value_text() const
    {
        if (value_bool)
            return "X";
        return "";
    }
};

class rglTable_player_count_cell : public rglTable_cell
{
  public:
    ~rglTable_player_count_cell() {}

    virtual bool is_smaller_than(rglTable_cell *other) const
    {
        if (other->value_i > value_i)
            return true;
        if (other->value_i == value_i)
            return (int)other->value_u64 > (int)value_u64;
        return false;
    }
    virtual rglString get_value_text() const
    {
        rglString s;
        s.append(value_i);
        s.append("/");
        s.append((int &)value_u64);
        return s;
    }
};

#endif
