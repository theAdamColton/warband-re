// Conversation_manager out-of-line (global) methods. See
// include/conversation_manager.h for the class layout (options @ 0x38, 0xa8
// byte Sentence_option elements).

#include "../../include/conversation_manager.h"

void Conversation_manager::play_voiceover_if_available() {}

int Conversation_manager::get_sentence_option_flags(int param)
{
    return options[param].flags;
}
