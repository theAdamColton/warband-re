// rglText_box out-of-line methods.

#include "rgl_text_box.h"

#include "../../include/language_manager.h"

// WBRE_EQUIV _ZN11rglText_box19is_language_chineseEv: identical logic (a copy of the global language code compared with "cns"/"cnt", first temp destroyed on both paths); GCC merges the shared epilogue, so ours is 16B smaller with a different block layout
bool rglText_box::is_language_chinese()
{
    rglString language(language_manager.m_3ecf0);
    if (language == "cns")
        return true;
    rglString language2(language_manager.m_3ecf0);
    return language2 == "cnt";
}