// Language_Manager: looks up the translated text for a string id. Ids hash
// into 3571 buckets; each bucket keeps the ids and their texts side by side.

#ifndef WBRE_LANGUAGE_MANAGER_H
#define WBRE_LANGUAGE_MANAGER_H

#include "../src/rgl/rgl_string.h"
#include "basic_game.h"

#include <cstdio>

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
    // The two-letter code of a language's display name ("English" -> "en");
    // names it does not know pass through unchanged.
    __attribute__((noinline)) rglString get_language_two_char_code(rglString name);
    // Stores the two-letter code of "language" in the current language slot and,
    // when "write_file" is set, rewrites language.txt in the player's common folder.
    bool set_language(rglString language, bool write_file);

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

inline rglString Language_Manager::get_language_two_char_code(rglString name)
{
    if (name == "Chinese (Simplified)")
        return "cns";
    if (name == "Chinese (Traditional)")
        return "cnt";
    if (name == "Cesky")
        return "cz";
    if (name == "Dansk")
        return "da";
    if (name == "Deutsch")
        return "de";
    if (name == "Greek")
        return "el";
    if (name == "English")
        return "en";
    if (name == "Espanol")
        return "es";
    if (name == "Suomi")
        return "fi";
    if (name == "Francais")
        return "fr";
    if (name == "Hrvatski")
        return "hr";
    if (name == "Magyar")
        return "hu";
    if (name == "Italiano")
        return "it";
    if (name == "Nihongo")
        return "ja";
    if (name == "NihongoNew")
        return "jp";
    if (name == "Norsk")
        return "nb";
    if (name == "Nederlands")
        return "nl";
    if (name == "Polski")
        return "pl";
    if (name == "Portugues")
        return "pt";
    if (name == "Russkiy")
        return "ru";
    if (name == "Slovencina")
        return "sk";
    if (name == "Slovenscina")
        return "sl";
    if (name == "Svenska")
        return "sv";
    if (name == "Turkce")
        return "tr";
    return name;
}

// WBRE_EQUIV _ZN16Language_Manager12set_languageE9rglStringb: same statements, calls and branches; only codegen differs (target materialises the true return before the write test and normalises the m_3ed88 store with setne, and it lays its two unwind landing pads 8 bytes further apart)
inline bool Language_Manager::set_language(rglString language, bool write_file)
{
    if (language.get_length() - language.get_cursor() > 3)
        language = get_language_two_char_code(language);

    if (language.same_as(m_3ecf0))
        return false;

    m_3ecf0 = language;
    m_3ed88 = m_3ecf0 == "ru";

    if (write_file)
    {
        FILE *file = basic_game.open_personal_common_file("language.txt", "w");
        fputc(m_3ecf0[0], file);
        fputc(m_3ecf0[1], file);
        if (m_3ecf0.get_length() == 3)
            fputc(m_3ecf0[2], file);
        fclose(file);
    }
    return true;
}

#endif
