// Reconstructed Conversation_manager. Only the two byte-matched accessors are
// defined: an empty `play_voiceover_if_available`, and
// `get_sentence_option_flags`, which reads the `flags` field (the first int) of
// the `options` array that lives at offset 0x38, each `Sentence_option`
// element being 0xa8 bytes. The remaining sentence/window/utterer accessors
// and the destructor reach into game/conversation state and are left
// undefined.

#ifndef WBRE_CONVERSATION_MANAGER_H
#define WBRE_CONVERSATION_MANAGER_H

// One sentence option; 0xa8 bytes. Only the `flags` field (first int) is read
// by the reconstructed method; the rest is opaque.
struct Sentence_option
{
    int flags; // 0x0
    char pad[0xa8 - 4];
};

class Conversation_manager
{
  public:
    void play_voiceover_if_available();
    int get_sentence_option_flags(int param);

    // left undefined (reach into game/conversation state)
    const char *get_sentence_option_text(int param);
    int get_non_utterer_id();
    int get_window_change();
    int get_utterer_id();
    void process_sentence(Sentence_option const &option);
    void get_player_sentence_options(int &count);
    void process_partner_sentence();
    ~Conversation_manager();

  private:
    char pad[0x38];
    Sentence_option options[1]; // 0x38
};

#endif
