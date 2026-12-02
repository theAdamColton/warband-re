// Info_page: a page of information text, derived from rglString.
// Holds a name (f_98), an id/key (f_130), and an array of 16 rglString entries.

#ifndef WBRE_INFO_PAGE_H
#define WBRE_INFO_PAGE_H

#include "../src/rgl/rgl_string.h"

class Info_page : public rglString
{
  public:
    ~Info_page() {}

    const rglString *get_text() const;

  private:
    rglString f_98;
    rglString f_130;
    char pad_1c8[0x208 - 0x1c8];
    rglString f_208[16];
};

#endif
