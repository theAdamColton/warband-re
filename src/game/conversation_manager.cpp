// Conversation_manager out-of-line (global) methods.

#include "../../include/conversation_manager.h"

#include "../../include/basic_game.h"
#include "../../include/game.h"
#include "../../include/language_manager.h"

// WBRE_EQUIV _ZN20Conversation_manager4readER12rglIO_StreamRKi: logic identical; GCC schedules the new[] element-count load (movsxd) before the explicit `sentences = 0` store, reversing two independent instructions.
void Conversation_manager::read(rglIO_Stream &stream, int const &version)
{
    stream >> num_sentences;
    delete[] sentences;
    sentences = 0;
    sentences = new Conversation_sentence[num_sentences];
    for (int i = 0; i < num_sentences; i++)
        sentences[i].read(stream, version);
}

// WBRE_EQUIV _ZN20Conversation_manager18get_sentence_matchEib: target inlines rglHash_vector::operator[] with a direct-first hash layout and edx for flags; our inline duplicates the probe but assigns ecx and outlines the direct slot. Semantics identical.
bool Conversation_manager::get_sentence_match(int index, bool flag)
{
    Conversation_sentence *sentence = &sentences[index];
    if (sentence->f134 != window_type)
        return false;
    unsigned int flags = sentence->flags;
    if (flag && !(flags & 0x10000))
        return false;
    unsigned int value = flags & 0xfff;
    if (value == 0xfff)
        return true;
    if (!(flags & 0x20000))
        return value == (unsigned)non_utterer_id;
    int key = field_18;
    if (key < 0)
        return false;
    return value == (unsigned)cur_game->parties[key].f234;
}

void Conversation_manager::start_new(int p1, int p2, int p3, int p4, bool p5)
{
    non_utterer_id = p1;
    field_18 = p3;
    f_54030 = p5;
    cur_game->field_774 = 0;
    cur_game->field_198ac = 0;
    cur_game->conv_end = cur_game->conv_begin;
    for (int i = 0; i < 5; i++)
        cur_game->conv_strings[i].clear();
    cur_game->field_19ba8 = 0;
    window_type = p4;
    field_1c = p2;
    current_sentence = -1;
    f28 = 0;
    f20 = -1;
    process_partner_sentence();
}

void Conversation_manager::play_voiceover_if_available() {}

int Conversation_manager::get_sentence_option_flags(int param)
{
    return *(int *)((char *)options_data + 8 + param * sizeof(Sentence_option));
}

rglString Conversation_manager::get_sentence_option_text(int param)
{
    return ((Sentence_option *)options_data)[param].text;
}

int Conversation_manager::get_non_utterer_id()
{
    if (sentences[current_sentence].flags & 0x10000)
        return non_utterer_id;
    return cur_game->player_troop;
}

int Conversation_manager::get_window_change()
{
    if (window_type == 6)
        return 1;
    long diff = cur_game->conv_end - cur_game->conv_begin;
    if ((diff >> 3) != 0)
        return *(int *)(cur_game->conv_end - 8);
    return 0;
}

int Conversation_manager::get_utterer_id()
{
    int f = sentences[current_sentence].flags;
    if (f & 0x10000)
        return cur_game->player_troop;
    if (basic_game.conv_script_result > 0)
        return basic_game.conv_script_result;
    if (f & 0xfff00000)
        return (unsigned)f >> 20;
    return non_utterer_id;
}

void Conversation_manager::process_sentence(Sentence_option const &option)
{
    cur_game->conv_end = cur_game->conv_begin;
    f20 = -1;
    basic_game.conv_script_result = -1;
    int idx = option.flags;
    int wt = sentences[idx].m_320;
    current_sentence = idx;
    window_type = wt;
    f28 = option.f04;
    cur_game->conv_sentence_option = option.f04;
    sentences[idx].block.run(4);
    update_current_sentence_text();
}

// WBRE_EQUIV _ZN20Conversation_manager28update_current_sentence_textEv: same hash loop, bucket scan, fallback and process_text/assign sequence; GCC keeps the bucket pointer in r13/r12 and orders the counted-loop prologue differently, so only allocation and scheduling differ.
void Conversation_manager::update_current_sentence_text()
{
    rglString text;
    if (current_sentence < 0)
        text = "Error";
    else
    {
        const Conversation_sentence *sentence = &sentences[current_sentence];

        // Hash the sentence's text into one of the language manager's buckets and
        // use the translated variant stored next to the matching original.
        unsigned int hash = 0;
        for (unsigned int i = 0; i < (unsigned int)sentence->m_98.length; i++)
            hash = (hash * 59 + sentence->m_98[i]) % Language_Manager::NUM_BUCKETS;

        const rglString *variant = 0;
        int const known = (int)language_manager.ids[hash].size();
        for (int i = 0; i < known; i++)
        {
            if (language_manager.ids[hash][i].same_as(sentence->m_98))
            {
                variant = &language_manager.texts[hash][i];
                break;
            }
        }
        if (variant)
            text = *variant;
        else
            text = *(const rglString *)sentence;
    }

    rglString processed = basic_game.process_text(text, false);
    m_54038 = processed;
}

void Conversation_manager::get_player_sentence_options(int &count)
{
    get_sentence_options((Sentence_option *)options_data, 0x400, count, true);
    while (count > 0 && (sentences[*(int *)options_data].flags & 0x40000))
    {
        process_sentence(*(Sentence_option *)options_data);
        get_sentence_options((Sentence_option *)options_data, 0x400, count, true);
    }
    options_count = count;
}
