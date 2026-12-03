// Combat_message: the payload of an order / combat event sent over the wire.

#include "../../include/basic_game.h"
#include "../../include/network_player.h"
#include "../../include/rgl_window_manager.h"

class MPL_event;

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
