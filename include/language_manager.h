// Language_Manager: looks up the translated text for a string id.

#ifndef WBRE_LANGUAGE_MANAGER_H
#define WBRE_LANGUAGE_MANAGER_H

#include "../src/rgl/rgl_string.h"

class Language_Manager
{
  public:
    const rglString &get_text(const rglString &id);
    const rglString *get_data_text(const rglString &id);
};

extern Language_Manager language_manager;

#endif
