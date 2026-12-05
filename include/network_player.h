// Reconstructed Network_player: a large per-client multiplayer record.
// Fields are at their absolute offsets as seen in the binary.

#ifndef WBRE_NETWORK_PLAYER_H
#define WBRE_NETWORK_PLAYER_H

#include <new>
#include <vector>

#include "basic_game.h"
#include "../src/rgl/rgl_string.h"

// A pointer member whose destruction frees the allocation.
struct Owned_ptr
{
    void *p;

    Owned_ptr() : p(0) {}
    Owned_ptr &operator=(void *q)
    {
        p = q;
        return *this;
    }
    operator void *() const
    {
        return p;
    }
    ~Owned_ptr()
    {
        if (p)
            operator delete(p);
    }
};

// One multiplayer event: a 0x228-byte bitstream. The events vector copies
// these as 69 qwords (rep movsq).
struct MPL_event
{
    MPL_event();
    long long data[0x210 / 8]; // 0x000
    int first_sent_packet_no;  // 0x210
    char pad_214[0x228 - 0x214];
};

struct Packet_contents_rec;

// One queued packet record: an rglString at +0x10, 0xc8 bytes total.
struct Packet_queue_entry
{
    char pad_0[0x10];
    rglString string; // 0x10
    char pad_18[0xc8 - 0x10 - sizeof(rglString)];
};

// The two lists of outstanding packets. Their destructor releases the packets
// still owned before the vectors themselves are freed.
struct Packet_lists
{
    std::vector<Packet_contents_rec *> resent;  // 0x00
    std::vector<Packet_contents_rec *> unacked; // 0x18

    ~Packet_lists()
    {
        for (std::vector<Packet_contents_rec *>::iterator i = unacked.begin(); i < unacked.end(); ++i)
        {
            if (*i)
                operator delete(*i);
            *i = 0;
        }
        for (std::vector<Packet_contents_rec *>::iterator i = resent.begin(); i < resent.end(); ++i)
        {
            if (*i)
                operator delete(*i);
            *i = 0;
        }
    }
};

// A 0x608-byte record owned by Network_player; its only owned resource is the
// allocation at +0x5e8.
struct Network_player_record
{
    char pad_0[0x5e8];
    void *data;                                 // 0x5e8
    char pad_600[0x608 - 0x5e8 - sizeof(data)]; // 0x600

    ~Network_player_record()
    {
        if (data)
            operator delete(data);
    }
};

class Network_player
{
  public:
    friend class Network_common;

    ~Network_player();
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
    void find_packet_size_and_average_dt_to_send_packet();
    void save_picked_up_items_for_next_spawn();

    int status; // 0x0000

    // The network diagnostics dump reads the raw packet counters.
    friend void dump_current_network_state();

  private:
    char pad_4[0x4]; // 0x0004

  public:
    int disconnect_timer_type;     // 0x0008 rgl_cur_msec index
    char pad_c[0x10 - 0xc];        // 0x000c
    unsigned long disconnect_msec; // 0x0010

  private:
    char pad_18[0x20 - 0x18];                      // 0x0018
    char disconnecting;                            // 0x0020
    char pad_21[0x60 - 0x21];                      // 0x0021
    Network_player_record records_a[20];           // 0x0060
    char pad_7900[0x7908 - 0x7900];                // 0x7900
    Network_player_record records_b[20];           // 0x7908
    char pad_f1a8[0xf1b8 - 0xf1a8];                // 0xf1a8
    rglString string_f1b8;                         // 0xf1b8
    rglString string_f250;                         // 0xf250
    char pad_f2e8[0xf318 - 0xf2e8];                // 0xf2e8
    Owned_ptr field_f318;                          // 0xf318
    char pad_f320[0xf330 - 0xf320];                // 0xf320
    std::vector<Packet_queue_entry> queue[2];      // 0xf330 queue_a, 0xf348 queue_b
    unsigned int field_f360;                       // 0xf360 highest received packet id
    unsigned int field_f364;                       // 0xf364 highest confirmed sent packet id
    Owned_ptr field_f368;                          // 0xf368
    void *field_f370;                              // 0xf370
    char pad_f378[0xf380 - 0xf378];                // 0xf378
    unsigned char field_f380;                      // 0xf380
    char pad_f381[3];                              // 0xf381
    int field_f384;                                // 0xf384 index into cur_mission->agents
    char pad_f388[8];                              // 0xf388
    int field_f390;                                // 0xf390 troop index (-1 none)
    char pad_f394[4];                              // 0xf394
    int team_chat_state;                           // 0xf398
    char pad_f39c[8];                              // 0xf39c
    int bought_item_ids[9];                        // 0xf3a4
    int item_slot_picked[9];                       // 0xf3c8
    char pad_f3ec[0xf3f0 - 0xf3ec];                // 0xf3ec
    Owned_ptr field_f3f0;                          // 0xf3f0
    char pad_f3f8[0xf408 - 0xf3f8];                // 0xf3f8
    std::vector<MPL_event> events;                 // 0xf408
    Owned_ptr field_f420;                          // 0xf420
    void *field_f428;                              // 0xf428
    char pad_f430[0xf438 - 0xf430];                // 0xf430
    void *field_f438;                              // 0xf438
    Packet_lists packets;                          // 0xf440 resent, 0xf458 unacked
    Owned_ptr field_f470;                          // 0xf470
    char pad_f478[0xf488 - 0xf478];                // 0xf478
    Owned_ptr field_f488;                          // 0xf488
    char pad_f490[0xf4a0 - 0xf490];                // 0xf490
    std::vector<Network_player_record> field_f4a0; // 0xf4a0 received buffers
    std::vector<unsigned int> stalled_packet_ids;  // 0xf4b8
    char pad_f4d0[0xf4e0 - 0xf4d0];                // 0xf4d0
    unsigned long long field_f4e0;                 // 0xf4e0
    char pad_f4e8[0xf508 - 0xf4e8];                // 0xf4e8
    void *field_f508;                              // 0xf508
    char pad_f510[0xf538 - 0xf510];                // 0xf510
    float field_f538;                              // 0xf538 average dt actually sent
    int field_f53c;                                // 0xf53c packets per second target
    int field_f540;                                // 0xf540 packet size in bytes
    int field_f544;                                // 0xf544 number of packets buffered
    void *field_f548;                              // 0xf548
    char pad_f550[0x103c8 - 0xf550];               // 0xf550
};

// Only queued while hosting (mode 1), or while this player is connected
// (status 2 means active, 1 means semi-active but still queued).
// WBRE_EQUIV _ZN14Network_player37add_event_to_send_include_semi_activeERK9MPL_event: the target keeps
// the two early-return blocks (disconnecting at +0x50, status==0 at +0x58) as separate repz-ret
// blocks; our GCC 5.4.0 tail-merges the two identical returns into one block, moving the
// _M_emplace_back_aux stub 8 bytes earlier. Main body, event copy (rep movsq + _M_finish reload),
// and all branches are byte-identical.
inline void Network_player::add_event_to_send_include_semi_active(MPL_event const &event)
{
    if (disconnecting)
        return;
    if (basic_game.mode != 1 && status == 0)
        return;
    events.emplace_back(event);
}

// WBRE_EQUIV _ZN14Network_playerD1Ev: loop entry uses `cmp end,begin; jbe` instead of the original `cmp begin,end; jae` (branch polarity only)
// WBRE_EQUIV _ZN14Network_playerD2Ev: loop entry uses `cmp end,begin; jbe` instead of the original `cmp begin,end; jae` (branch polarity only)
inline Network_player::~Network_player() {}

#endif
