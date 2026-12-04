// Reconstructed Network_player: a large per-client multiplayer record.
// Fields are at their absolute offsets as seen in the binary.

#ifndef WBRE_NETWORK_PLAYER_H
#define WBRE_NETWORK_PLAYER_H

#include <vector>

#include "../src/rgl/rgl_string.h"

struct MPL_event
{
    MPL_event();
    long long pad[0x228 / 8];
};

struct Packet_contents_rec;

// One queued packet record: an rglString at +0x10, 0xc8 bytes total.
struct Packet_queue_entry
{
    char pad_0[0x10];
    rglString string; // 0x10
    char pad_18[0xc8 - 0x10 - sizeof(rglString)];
};

class Network_player
{
  public:
    void buy_item(int const &a, int const &b);
    void pick_item_up(int const &a, int const &b);
    bool item_slot_is_picked_up(int const &a) const;
    void reset_bought_item_ids();
    void set_active_state(int state);
    void add_event_to_send(MPL_event const &event);
    void add_event_to_send_include_semi_active(MPL_event const &event);
    bool item_is_default(int const &id) const;
    int get_value_of_original_items() const;
    void reset();
    void reset_packet_data();

    int status; // 0x0000

  private:
    char pad_4[0x4]; // 0x0004

  public:
    int disconnect_timer_type;     // 0x0008 rgl_cur_msec index
    unsigned long disconnect_msec; // 0x0010

  private:
    char pad_18[0x20 - 0x18];                           // 0x0018
    char disconnecting;                                 // 0x0020
    char pad_21[0xf330 - 0x21];                         // 0x0021
    std::vector<Packet_queue_entry> queue_a;            // 0xf330
    std::vector<Packet_queue_entry> queue_b;            // 0xf348
    int field_f360;                                     // 0xf360
    int field_f364;                                     // 0xf364
    void *field_f368;                                   // 0xf368
    void *field_f370;                                   // 0xf370
    char pad_f378[0xf380 - 0xf378];                     // 0xf378
    unsigned char field_f380;                           // 0xf380
    char pad_f381[3];                                   // 0xf381
    int field_f384;                                     // 0xf384 index into cur_mission->agents
    char pad_f388[0xf398 - 0xf388];                     // 0xf388
    int team_chat_state;                                // 0xf398
    char pad_f39c[8];                                   // 0xf39c
    int bought_item_ids[9];                             // 0xf3a4
    int item_slot_picked[9];                            // 0xf3c8
    char pad_f3ec[0x1c];                                // 0xf3ec
    std::vector<MPL_event> events;                      // 0xf408
    void *field_f420;                                   // 0xf420
    void *field_f428;                                   // 0xf428
    char pad_f430[0xf438 - 0xf430];                     // 0xf430
    void *field_f438;                                   // 0xf438
    std::vector<Packet_contents_rec *> resent_packets;  // 0xf440
    std::vector<Packet_contents_rec *> unacked_packets; // 0xf458
    char pad_f470[0xf4e0 - 0xf470];                     // 0xf470
    unsigned long long field_f4e0;                      // 0xf4e0
    char pad_f4e8[0xf508 - 0xf4e8];                     // 0xf4e8
    void *field_f508;                                   // 0xf508
    char pad_f510[0xf548 - 0xf510];                     // 0xf510
    void *field_f548;                                   // 0xf548
    char pad_f550[0x103c8 - 0xf550];                    // 0xf550
};

#endif
