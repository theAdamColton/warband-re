// Combat_message: the payload of an order / combat event sent over the wire.

#include "../../include/basic_game.h"
#include "../../include/language_manager_text.h"
#include "../../include/network_player.h"
#include "../../include/rgl_window_manager.h"
#include "../../src/rgl/rgl_snprintf.h"

class MPL_event;
class Game;

extern Game *cur_game;

class Network_manager
{
  public:
    void get_combat_message_event(MPL_event &event, int const &a, unsigned int const &b, int const *c,
                                  unsigned int const &d);
};

extern Network_manager network_manager;
extern char multiplayer_data[];
extern char *cur_mission;

class Combat_message
{
  public:
    void init_combat_message(const int &a, const int &b, const int &c);
    void add_message_value(const int &v);
    rglString generate_message_string();
    void display_message();
    void append_listening_classes_to_string(char *out, int const &index);

  private:
    int x;              // 0x0
    int y;              // 0x4
    int z;              // 0x8
    int values[32];     // 0xc
    unsigned int count; // 0x8c
};

void Combat_message::init_combat_message(const int &a, const int &b, const int &c)
{
    x = a;
    y = b;
    z = c;
}

void Combat_message::add_message_value(const int &v)
{
    values[count] = v;
    count++;
}

// WBRE_EQUIV _ZN14Combat_message34append_listening_classes_to_stringEPcRKi: same instruction stream (same size, same blocks); only the block order (the target lays the cur_game label out as the dispatch fall-through, GCC here keeps the "around me" lookup inline) and the polarity of the two unsigned dispatch branches differ
// Joins the names of the classes listening from `index` on into out: the
// negative values mean "everyone", the ones past the table mean "everyone
// around me", and the rest name a class from the table the game keeps at
// cur_game + 0x1e0.
void Combat_message::append_listening_classes_to_string(char *out, int const &index)
{
    char part[512];
    char acc[512];

    for (int i = index; i < count; i++)
    {
        int kind = values[i];
        if (kind < 0)
            strcpy(part, language_manager.get_text(rglString("ui_everyone")).char_p());
        else if (kind > 8)
            strcpy(part, language_manager.get_text(rglString("ui_everyone_around_me")).char_p());
        else
            strcpy(part, ((rglString *)((char *)cur_game + 0x1e0))[kind].char_p());

        if (i == index)
            strcpy(out, part);
        else
        {
            strcpy(acc, out);
            if (i == count - 1)
                rgl_snprintf(out, 512, language_manager.get_text(rglString("ui_str_and_str")).char_p(), acc,
                             part);
            else
                rgl_snprintf(out, 512, language_manager.get_text(rglString("ui_str_comma_str")).char_p(), acc,
                             part);
        }
    }
}

void Combat_message::display_message()
{
    unsigned int color = ((unsigned int)z < 2 ? 0xffddee89 : 0) - 1;
    rglString message = generate_message_string();

    if (message.length > 0 && basic_game.m_81d0)
    {
        if (basic_game.mode == 1 || (y >= 0 && y == *(int *)(cur_mission + 0xd0)))
        {
            rgl_window_manager.post_message_line(message, color, false);
            if (!basic_game.m_81d0)
                return;
        }
        if (x > 0 && (unsigned int)(basic_game.mode - 2) <= 1)
        {
            MPL_event event;
            network_manager.get_combat_message_event(event, x, (unsigned int &)z, values, count);
            ((Network_player *)((char *)multiplayer_data + 0x158))[x].add_event_to_send(event);
        }
    }
}
