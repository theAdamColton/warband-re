// Inline bodies of the Language_Manager text lookups.

#ifndef WBRE_LANGUAGE_MANAGER_TEXT_H
#define WBRE_LANGUAGE_MANAGER_TEXT_H

#include "language_manager.h"

inline const rglString &Language_Manager::get_text(const rglString &id)
{
    unsigned int i;
    int h = 0;
    for (i = 0; i < (unsigned int)id.get_length(); i++)
    {
        h *= 59;
        h += *id[i];
        h = (unsigned int)h % NUM_BUCKETS;
    }
    unsigned int b = h;
    std::vector<rglString> &bucket = ids[b];
    int n = bucket.size();
    for (int i = 0; i < n; i++)
        if (bucket[i].same_as(id))
            return texts[b][i];
    not_found = "STR NOT FOUND: ";
    not_found.append(id);
    return not_found;
}

inline const rglString *Language_Manager::get_data_text(const rglString &id)
{
    unsigned int i;
    int h = 0;
    for (i = 0; i < (unsigned int)id.get_length(); i++)
    {
        h *= 59;
        h += *id[i];
        h = (unsigned int)h % NUM_BUCKETS;
    }
    unsigned int b = h;
    std::vector<rglString> &bucket = ids[b];
    int n = bucket.size();
    for (int i = 0; i < n; i++)
        if (bucket[i].same_as(id))
            return &texts[b][i];
    return 0;
}

#endif
