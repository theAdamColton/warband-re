// Module_ini_options: a single rglString member whose destructor is the
// entire class teardown.

#ifndef WBRE_MODULE_INI_OPTIONS_H
#define WBRE_MODULE_INI_OPTIONS_H

#include "../src/rgl/rgl_string.h"

class Module_ini_options
{
  public:
    ~Module_ini_options() {}

    rglString m_0;
};

#endif
