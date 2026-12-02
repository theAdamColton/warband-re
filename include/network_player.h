// Reconstructed Network_player: a large per-client multiplayer record.
// Fields are at their absolute offsets as seen in the binary.

#ifndef WBRE_NETWORK_PLAYER_H
#define WBRE_NETWORK_PLAYER_H

#include <vector>

struct MPL_event
{
    MPL_event();
    long long pad[0x228 / 8];
};

class Network_player
{
  public:
    void buy_item(int const &a, int const &b);
    void pick_item_up(int const &a, int const &b);
    bool item_slot_is_picked_up(int const &a) const;
    void reset_bought_item_ids();

    // declared, undefined (blocked: reference multiplayer/network state)
    void set_active_state(int state);
    void add_event_to_send(MPL_event const &event);
    void add_event_to_send_include_semi_active(MPL_event const &event);
    bool item_is_default(int const &id) const;

    // declared, undefined (blocked: large reset method)
    void reset();

    int status; // 0x0000

  private:
    char pad_4[0x4]; // 0x0004

  public:
    int disconnect_timer_type;     // 0x0008 rgl_cur_msec index
    unsigned long disconnect_msec; // 0x0010

  private:
    char pad_18[0x20 - 0x18];        // 0x0018
    char disconnecting;              // 0x0020
    char pad_21[0xf377];             // 0x0021
    int team_chat_state;             // 0xf398
    char pad_f39c[8];                // 0xf39c
    int bought_item_ids[9];          // 0xf3a4
    int item_slot_picked[9];         // 0xf3c8
    char pad_f3ec[0x1c];             // 0xf3ec
    std::vector<MPL_event> events;   // 0xf408
    char pad_f420[0x103c8 - 0xf420]; // 0xf420
};

#endif
