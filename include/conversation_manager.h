// Reconstructed Conversation_manager and related types.

#ifndef WBRE_CONVERSATION_MANAGER_H
#define WBRE_CONVERSATION_MANAGER_H

#include "../src/rgl/rgl_string.h"
#include "script.h"

// One sentence in the conversation; 0x328 bytes.
struct Conversation_sentence
{
    char pad_0[0x98]; // 0x000
    rglString m_98;   // 0x098
    int flags;        // 0x130
    char pad_134[0x1e0 - 0x134];
    Statement_block block; // 0x1e0 (0xa8 bytes)
    char pad_288[0x320 - 0x288];
    int m_320; // 0x320
    char pad_324[0x328 - 0x324];
};

// One sentence option; 0xa8 bytes.
struct Sentence_option
{
    int flags;      // 0x00
    int f04;        // 0x04
    rglString text; // 0x08 (0x98 bytes)
    char pad_a0[0xa8 - 0xa0];
};

class Conversation_manager
{
  public:
    void start_new(int p1, int p2, int p3, int p4, bool p5);
    void play_voiceover_if_available();
    int get_sentence_option_flags(int param);
    rglString get_sentence_option_text(int param);
    int get_non_utterer_id();
    int get_window_change();
    int get_utterer_id();
    void process_sentence(Sentence_option const &option);
    void get_player_sentence_options(int &count);
    void get_sentence_options(Sentence_option *options, int max, int &count, bool flag);
    void update_current_sentence_text();
    void process_partner_sentence()
    {
        int count;
        get_sentence_options(&partner_option, 1, count, false);
        while (count > 0)
        {
            int idx = partner_option.flags;
            if (sentences[idx].flags & 0x40000)
            {
                process_sentence(partner_option);
                get_sentence_options(&partner_option, 1, count, false);
            }
            else
            {
                process_sentence(partner_option);
                break;
            }
        }
    }
    ~Conversation_manager();

  private:
    char pad_0[0x08];
    Conversation_sentence *sentences; // 0x08
    int window_type;                  // 0x10
    int non_utterer_id;               // 0x14
    int field_18;                     // 0x18
    int field_1c;                     // 0x1c
    int f20;                          // 0x20
    int current_sentence;             // 0x24
    int f28;                          // 0x28
    int options_count;                // 0x2c
    int current_option;               // 0x30
    char pad_34[0x38 - 0x34];
    Sentence_option options[1]; // 0x38
    char pad_e0[0x2a030 - 0xe0];
    Sentence_option partner_option; // 0x2a030
    char pad_2a0da[0x5402e - 0x2a0da];
    int pad_5402e; // 4 bytes to 0x54030
    bool f_54030;  // 0x54030
    char pad_54031[0x54038 - 0x54031];
    rglString m_54038; // 0x54038
};

#endif
