// Reconstructed multiplayer player table: the members the script interpreter
// reads, at their absolute offsets.

#ifndef WBRE_MULTIPLAYER_DATA_H
#define WBRE_MULTIPLAYER_DATA_H

#include <cstdint>

// One player slot; 0x103c8 bytes.
class Network_player
{
  public:
    bool is_active() const
    {
        return status == 2;
    }

    bool item_slot_is_picked_up(int const &slot) const;
    void reset_bought_item_ids();
    void set_active_state(int state);
    void reset();

    int status;                     // 0x00000 (2 = active)
    char pad_4[4];                  // 0x00004
    int disconnect_timer_type;      // 0x00008 rgl_cur_msec index
    char pad_c[4];                  // 0x0000c
    unsigned long disconnect_msec;  // 0x00010
    char pad_18[0xf2e8 - 0x18];     // 0x00018
    int field_f2e8;                 // 0xf2e8 troop-table index base
    char pad_f2ec[0xf381 - 0xf2ec]; // 0xf2ec
    char field_f381;                // 0xf381
    char pad_f382[0xf384 - 0xf382]; // 0xf382
    int agent_no;                   // 0xf384 agent assigned to this player (-1: none)
    int field_f388;                 // 0xf388
    int team;                       // 0xf38c the player's team
    int field_f390;                 // 0xf390
    char pad_f394[0xf398 - 0xf394]; // 0xf394
    int field_f398;                 // 0xf398 1: the agent has yet to be created
    int field_f39c;                 // 0xf39c mission spawn entry to use (clamped to 0..0x7f)
    char pad_f3a0[0xf3a4 - 0xf3a0]; // 0xf3a0
    int item_ids[9];                // 0xf3a4 equipment the player picked up
    char pad_f3c8[0xf516 - 0xf3c8]; // 0xf3c8
    uint16_t ping;                  // 0xf516 last ping sample
    char pad_f518[0xfd10 - 0xf518]; // 0xf518
    uint64_t gs_unique_id;          // 0xfd10
    char pad_fd18[0x103c8 - 0xfd18];
};

class Multiplayer_data
{
  public:
    void init_server_name();
    void init_for_new_map();

    int m_0;                              // 0x000 selected profile index
    char pad_4[4];                        // 0x004
    void *m_8;                            // 0x008 std::vector begin (0x118-byte entries)
    void *m_10;                           // 0x010 std::vector end
    char pad_18[0x54 - 0x18];             // 0x018
    char field_54;                        // 0x054
    char pad_55[0xf0 - 0x55];             // 0x055
    int local_player_slot;                // 0x0f0 index into players[]
    char pad_f4[0x158 - 0xf4];            // 0x0f4
    Network_player players[250];          // 0x158
    char pad_fdb2a8[0xfdb5c0 - 0xfdb2a8]; // 0xfdb2a8
    int field_fdb5c0;                     // 0xfdb5c0
    int field_fdb5c4;                     // 0xfdb5c4
};

extern Multiplayer_data multiplayer_data;

#endif
