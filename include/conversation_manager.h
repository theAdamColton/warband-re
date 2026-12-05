// Reconstructed Conversation_manager and related types.

#ifndef WBRE_CONVERSATION_MANAGER_H
#define WBRE_CONVERSATION_MANAGER_H

#include "../src/rgl/rgl_string.h"
#include "script.h"

// One sentence in the conversation; 0x328 bytes.
class Sentence
{
  public:
    void read(rglIO_Stream &stream, int const &version);

    rglString m_0;              // 0x000
    rglString m_98;             // 0x098
    int flags;                  // 0x130
    int f134;                   // 0x134
    Statement_block conditions; // 0x138
    Statement_block block;      // 0x1e0
    rglString m_288;            // 0x288
    int m_320;                  // 0x320
    char pad_324[4];            // 0x324
};

typedef Sentence Conversation_sentence;

// One sentence option; 0xa8 bytes.
struct Sentence_option
{
    int flags;      // 0x00 sentence index
    int f04;        // 0x04
    int f08;        // 0x08 sentence flags
    rglString text; // 0x10
};

class Conversation_manager
{
  public:
    void read(rglIO_Stream &stream, int const &version);
    bool get_sentence_match(int index, bool flag);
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
        get_sentence_options(partner_options, 1, count, false);
        while (count > 0)
        {
            int idx = partner_options[0].flags;
            if (sentences[idx].flags & 0x40000)
            {
                process_sentence(partner_options[0]);
                get_sentence_options(partner_options, 1, count, false);
            }
            else
            {
                process_sentence(partner_options[0]);
                break;
            }
        }
    }
    // WBRE_WIP _ZN20Conversation_managerD1Ev: codegen differs (empty body vs full member destruction)
    // WBRE_WIP _ZN20Conversation_managerD2Ev: codegen differs (empty body vs full member destruction)
    ~Conversation_manager() {}

  private:
    int num_sentences;                     // 0x00
    char pad_4[4];                         // 0x04
    Conversation_sentence *sentences;      // 0x08
    int window_type;                       // 0x10
    int non_utterer_id;                    // 0x14
    int field_18;                          // 0x18
    int field_1c;                          // 0x1c
    int f20;                               // 0x20
    int current_sentence;                  // 0x24
    int f28;                               // 0x28
    int options_count;                     // 0x2c
    char options_data[0x2a030 - 0x30];     // 0x30
    Sentence_option partner_options[1024]; // 0x2a030
    bool f_54030;                          // 0x54030
    char pad_54031[0x54038 - 0x54031];
    rglString m_54038; // 0x54038
};

#endif
