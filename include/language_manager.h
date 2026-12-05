// Language_Manager: looks up the translated text for a string id. Ids hash
// into 3571 buckets; each bucket keeps the ids and their texts side by side.

#ifndef WBRE_LANGUAGE_MANAGER_H
#define WBRE_LANGUAGE_MANAGER_H

#include "../src/rgl/rgl_string.h"

#include <vector>

class Language_Manager
{
  public:
    Language_Manager();
    ~Language_Manager();

    enum
    {
        NUM_BUCKETS = 3571
    };

    // The text for an id ("STR NOT FOUND: <id>" for unknown ids), and the
    // text for an id or null. Defined inline in language_manager_text.h,
    // which most users never include: the original always calls them.
    const rglString &get_text(const rglString &id);
    const rglString *get_data_text(const rglString &id);
    void load_csv_file(const rglString &path);

    std::vector<rglString> ids[NUM_BUCKETS];    // 0x00000
    std::vector<rglString> texts[NUM_BUCKETS];  // 0x14ec8
    std::vector<rglString> f29d90[NUM_BUCKETS]; // 0x29d90
    rglString not_found;                        // 0x3ec58
    rglString m_3ecf0;                          // 0x3ecf0
    bool m_3ed88;                               // 0x3ed88
};

// WBRE_EQUIV _ZN16Language_ManagerC1Ev: same stores/loops as target, only GCC RA and loop alignment differ (ours keeps one induction var, target rematerialises bases from the stack)
// WBRE_EQUIV _ZN16Language_ManagerC2Ev: same as C1 (shared constructor body)
inline Language_Manager::Language_Manager()
{
    int i;
    for (i = 0; i < NUM_BUCKETS; i++)
    {
        texts[i].clear();
        ids[i].clear();
        f29d90[i].clear();
    }
    m_3ed88 = false;
    not_found = "STR NOT FOUND";
}

inline Language_Manager::~Language_Manager() = default;

extern Language_Manager language_manager;

#endif
