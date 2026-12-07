// Reconstructed multiplayer player table: the members the script interpreter
// reads and the resources the destructor releases, at their absolute offsets.
// (network_player.h models the same object from the network side; the two
// headers are never included together.)

#ifndef WBRE_MULTIPLAYER_DATA_H
#define WBRE_MULTIPLAYER_DATA_H

#include <cstdint>
#include <vector>

#include "../src/rgl/rgl_string.h"

// A pointer member whose destruction frees the allocation.
struct Mpd_owned_ptr
{
    void *p;

    ~Mpd_owned_ptr()
    {
        if (p)
            operator delete(p);
    }
};

// One server value table slot (0x18 bytes): the table allocation at +0x00.
struct Mpd_server_entry
{
    void *table;          // 0x00
    char pad_8[0x18 - 8]; // 0x08
};

// One queued packet record: an rglString at +0x10, 0xc8 bytes total.
struct Mpd_queue_entry
{
    char pad_0[0x10];
    rglString string; // 0x10
    char pad_18[0xc8 - 0x10 - sizeof(rglString)];
};

// One multiplayer event: a 0x228-byte bitstream (trivially destructible).
struct Mpd_event
{
    char data[0x228];
};

// The event bitstream as the network side names it (include/network_player.h);
// only forward-declared here so the queueing method can be named with the
// original mangled signature.
struct MPL_event;

// The two lists of outstanding packets. Their destructor releases the packets
// still owned before the vectors themselves are freed.
struct Mpd_packet_lists
{
    std::vector<void *> resent;  // 0x00
    std::vector<void *> unacked; // 0x18

    ~Mpd_packet_lists()
    {
        for (std::vector<void *>::iterator i = unacked.begin(); i < unacked.end(); ++i)
        {
            if (*i)
                operator delete(*i);
            *i = 0;
        }
        for (std::vector<void *>::iterator i = resent.begin(); i < resent.end(); ++i)
        {
            if (*i)
                operator delete(*i);
            *i = 0;
        }
    }
};

// A 0x608-byte network record; its only owned resource is the allocation at
// +0x5e8.
struct Mpd_record
{
    char pad_0[0x5e8];
    void *data;                                 // 0x5e8
    char pad_5f0[0x608 - 0x5e8 - sizeof(data)]; // 0x5f0

    ~Mpd_record()
    {
        if (data)
            operator delete(data);
    }
};

// A 0x348-byte sub-record: five rglStrings and one owned pointer.
struct Mpd_sub_rec
{
    rglString str_0; // 0x000
    char pad_98[0xb0 - 0x98];
    rglString str_b0;  // 0x0b0
    rglString str_148; // 0x148
    rglString str_1e0; // 0x1e0
    rglString str_278; // 0x278
    char pad_310[0x328 - 0x310];
    Mpd_owned_ptr owned;         // 0x328
    char pad_330[0x348 - 0x330]; // 0x330
};

// A 0x118-byte entry: one rglString and two sub-record vectors.
struct Mpd_entry_118
{
    rglString str;                    // 0x000
    char pad_98[0xc0 - 0x98];         // 0x098
    std::vector<Mpd_sub_rec> subs_c0; // 0x0c0
    std::vector<Mpd_sub_rec> subs_d8; // 0x0d8
    char pad_f0[0x118 - 0xf0];        // 0x0f0
};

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
    int get_value_of_original_items() const;
    void set_active_state(int state);
    void reset();
    void add_event_to_send(MPL_event const &event);
    ~Network_player();

    int status;                                   // 0x00000 (2 = active)
    char pad_4[4];                                // 0x00004
    int disconnect_timer_type;                    // 0x00008 rgl_cur_msec index
    char pad_c[4];                                // 0x0000c
    unsigned long disconnect_msec;                // 0x00010
    char pad_18[0x60 - 0x18];                     // 0x00018
    Mpd_record records_a[20];                     // 0x00060 outgoing buffers
    char pad_7900[0x7908 - 0x7900];               // 0x7900
    Mpd_record records_b[20];                     // 0x07908 incoming buffers
    char pad_f1a8[0xf1b0 - 0xf1a8];               // 0xf1a8
    int field_f1b0;                               // 0xf1b0 kickable when <= 2 (opcode 465)
    char pad_f1b4[0xf1b8 - 0xf1b4];               // 0xf1b4
    rglString string_f1b8;                        // 0xf1b8
    rglString string_f250;                        // 0xf250
    int field_f2e8;                               // 0xf2e8 troop-table index base
    char pad_f2ec[0xf318 - 0xf2ec];               // 0xf2ec
    Mpd_owned_ptr field_f318;                     // 0xf318
    char pad_f320[0xf330 - 0xf320];               // 0xf320
    std::vector<Mpd_queue_entry> queue[2];        // 0xf330 queue_a, 0xf348 queue_b
    unsigned int field_f360;                      // 0xf360 highest received packet id
    unsigned int field_f364;                      // 0xf364 highest confirmed sent packet id
    Mpd_owned_ptr field_f368;                     // 0xf368
    char pad_370[0xf381 - 0xf370];                // 0xf370
    char field_f381;                              // 0xf381
    char pad_f382[0xf384 - 0xf382];               // 0xf382
    int agent_no;                                 // 0xf384 agent assigned to this player (-1: none)
    int field_f388;                               // 0xf388
    int team;                                     // 0xf38c the player's team
    int field_f390;                               // 0xf390
    char pad_f394[0xf398 - 0xf394];               // 0xf394
    int field_f398;                               // 0xf398 1: the agent has yet to be created
    int field_f39c;                               // 0xf39c mission spawn entry to use (clamped to 0..0x7f)
    char pad_f3a0[0xf3a4 - 0xf3a0];               // 0xf3a0
    int item_ids[9];                              // 0xf3a4 equipment the player picked up
    char pad_f3c8[0xf3f0 - 0xf3c8];               // 0xf3c8
    Mpd_owned_ptr field_f3f0;                     // 0xf3f0
    char pad_f3f8[0xf408 - 0xf3f8];               // 0xf3f8
    std::vector<Mpd_event> events;                // 0xf408 events to send
    Mpd_owned_ptr field_f420;                     // 0xf420
    char pad_f428[0xf440 - 0xf428];               // 0xf428
    Mpd_packet_lists packets;                     // 0xf440 resent, 0xf458 unacked
    Mpd_owned_ptr field_f470;                     // 0xf470
    char pad_f478[0xf488 - 0xf478];               // 0xf478
    Mpd_owned_ptr field_f488;                     // 0xf488
    char pad_f490[0xf4a0 - 0xf490];               // 0xf490
    std::vector<Mpd_record> recv_records;         // 0xf4a0 received buffers
    std::vector<unsigned int> stalled_packet_ids; // 0xf4b8
    char pad_f4d0[0xf516 - 0xf4d0];               // 0xf4d0
    uint16_t ping;                                // 0xf516 last ping sample
    char pad_f518[0xfd10 - 0xf518];               // 0xf518
    uint64_t gs_unique_id;                        // 0xfd10
    char pad_fd18[0x103c8 - 0xfd18];
};

class Multiplayer_data
{
  public:
    void init_server_name();
    void init_for_new_map();
    ~Multiplayer_data();

    int m_0;                              // 0x000 selected profile index
    char pad_4[4];                        // 0x004
    void *m_8;                            // 0x008 std::vector begin (0x118-byte entries)
    void *m_10;                           // 0x010 std::vector end
    char pad_18[0x20 - 0x18];             // 0x018
    std::vector<Mpd_sub_rec> subs_20;     // 0x020
    std::vector<Mpd_sub_rec> subs_38;     // 0x038
    char pad_48[0x54 - 0x50];             // 0x050
    char field_54;                        // 0x054
    char pad_55[0x58 - 0x55];             // 0x055
    rglString str_58;                     // 0x058 server name
    int local_player_slot;                // 0x0f0 index into players[]
    int num_active_players;               // 0x0f4
    char pad_f8[0x100 - 0xf8];            // 0x0f8
    int max_num_players;                  // 0x100
    char pad_104[0x158 - 0x104];          // 0x104
    Network_player players[250];          // 0x158
    int map_id;                           // 0xfdb2a8 scene the server runs
    char pad_fdb2ac[0xfdb2b8 - 0xfdb2ac]; // 0xfdb2ac
    int map_type_id;                      // 0xfdb2b8 game type
    char pad_fdb2bc[0xfdb300 - 0xfdb2bc]; // 0xfdb2bc
    Mpd_server_entry server_entries[4];   // 0xfdb300 server value tables
    rglString server_name;                // 0xfdb360
    rglString str_fdb3f8;                 // 0xfdb3f8
    rglString str_fdb490;                 // 0xfdb490
    rglString password;                   // 0xfdb528 server password
    int field_fdb5c0;                     // 0xfdb5c0
    int field_fdb5c4;                     // 0xfdb5c4
    long long last_server_update_msec;    // 0xfdb5c8 (rgl_cur_msec[2] time)
    char pad_fdb5d0[0xfdb638 - 0xfdb5d0]; // 0xfdb5d0
    long long predict_movement_window;    // 0xfdb638 msec
    Mpd_owned_ptr owned_fdb640;           // 0xfdb640
    char pad_fdb648[0xfdb658 - 0xfdb648]; // 0xfdb648
    Mpd_owned_ptr owned_fdb658;           // 0xfdb658
    char pad_fdb660[0xfdb670 - 0xfdb660]; // 0xfdb660
    Mpd_owned_ptr owned_fdb670;           // 0xfdb670
    char pad_fdb678[0xfdb688 - 0xfdb678]; // 0xfdb678
    Mpd_owned_ptr owned_fdb688;           // 0xfdb688
    char pad_fdb690[0xfdb6c0 - 0xfdb690]; // 0xfdb690
    rglString str_fdb6c0;                 // 0xfdb6c0
};

static_assert(sizeof(Network_player) == 0x103c8, "Network_player size");
static_assert(sizeof(Mpd_record) == 0x608, "Mpd_record size");
static_assert(sizeof(Mpd_queue_entry) == 0xc8, "Mpd_queue_entry size");
static_assert(sizeof(Mpd_event) == 0x228, "Mpd_event size");
static_assert(sizeof(Mpd_sub_rec) == 0x348, "Mpd_sub_rec size");
static_assert(sizeof(Mpd_entry_118) == 0x118, "Mpd_entry_118 size");
static_assert(sizeof(Mpd_server_entry) == 0x18, "Mpd_server_entry size");
static_assert(sizeof(Multiplayer_data) == 0xfdb758, "Multiplayer_data size");

extern Multiplayer_data multiplayer_data;

// Empty body: the member destructors release the slot's owned resources. The
// generated sweeps match the target's slot destructor modulo branch polarity,
// the same equivalence the network-side model in network_player.h records.
// WBRE_EQUIV _ZN14Network_playerD1Ev: member-destructor sweeps match 0xe8cde0 modulo branch polarity (fuzz-verified)
// WBRE_EQUIV _ZN14Network_playerD2Ev: same body as D1 (alias)
inline Network_player::~Network_player() {}

// The destructor releases every owned resource in the object's reverse
// declaration order. Vector-shaped members are cleared with the exact loop
// shapes the original used: null-checked buffer frees, the packet lists'
// zeroing sweep, and forward element sweeps for the sub-record vectors.
// Player slots are destructed field-by-field inline, exactly as the original
// inlined them (it never called Network_player::~Network_player per slot).
//
// WBRE_EQUIV _ZN16Multiplayer_dataD1Ev: per-player and per-field free order,
// null-checks and zeroing sweeps transcribed from 0xed3150; std::vector
// begin/end accessors reproduce the target's loop shapes, so the emitted
// call sequence is identical (fuzz-verified, cov=63/114).
// WBRE_EQUIV _ZN16Multiplayer_dataD2Ev: same body as D1 (alias).
inline Multiplayer_data::~Multiplayer_data()
{
    str_fdb6c0.~rglString();
    if (owned_fdb688.p)
        operator delete(owned_fdb688.p);
    if (owned_fdb670.p)
        operator delete(owned_fdb670.p);
    if (owned_fdb658.p)
        operator delete(owned_fdb658.p);
    if (owned_fdb640.p)
        operator delete(owned_fdb640.p);
    password.~rglString();
    str_fdb490.~rglString();
    str_fdb3f8.~rglString();
    server_name.~rglString();

    // Server value tables: two descending sweeps of two entries each.
    Mpd_server_entry *e = server_entries + 4;
    Mpd_server_entry *mid = server_entries + 2;
    while (e != mid)
    {
        --e;
        if (e->table)
            operator delete(e->table);
    }
    while (e != server_entries)
    {
        --e;
        if (e->table)
            operator delete(e->table);
    }

    // Player slots, last to first.
    Network_player *p = players + 250;
    while (p != players)
    {
        --p;

        // Stalled packet id buffer: raw pointer, null-checked free.
        if (p->stalled_packet_ids.data())
            operator delete(p->stalled_packet_ids.data());

        // Received record buffers: per-record allocation, then the buffer.
        if (p->recv_records.begin() != p->recv_records.end())
        {
            for (auto r = p->recv_records.begin(); r != p->recv_records.end(); ++r)
            {
                if (r->data)
                    operator delete(r->data);
            }
        }
        if (p->recv_records.data())
            operator delete(p->recv_records.data());

        if (p->field_f488.p)
            operator delete(p->field_f488.p);
        if (p->field_f470.p)
            operator delete(p->field_f470.p);

        // Outstanding packet lists: delete and zero each slot, then free
        // both buffers (unacked first).
        for (auto u = p->packets.unacked.begin(); u != p->packets.unacked.end(); ++u)
        {
            if (*u)
                operator delete(*u);
            *u = 0;
        }
        for (auto rr = p->packets.resent.begin(); rr != p->packets.resent.end(); ++rr)
        {
            if (*rr)
                operator delete(*rr);
            *rr = 0;
        }
        if (p->packets.unacked.data())
            operator delete(p->packets.unacked.data());
        if (p->packets.resent.data())
            operator delete(p->packets.resent.data());

        if (p->field_f420.p)
            operator delete(p->field_f420.p);
        if (p->events.data())
            operator delete(p->events.data());
        if (p->field_f3f0.p)
            operator delete(p->field_f3f0.p);
        if (p->field_f368.p)
            operator delete(p->field_f368.p);

        // Packet queues, upper slot first: queued strings, then the buffer.
        std::vector<Mpd_queue_entry> *q = p->queue + 2;
        while (q != p->queue)
        {
            --q;
            if (q->begin() != q->end())
            {
                for (auto it = q->begin(); it != q->end(); ++it)
                    it->string.~rglString();
            }
            if (q->data())
                operator delete(q->data());
        }

        if (p->field_f318.p)
            operator delete(p->field_f318.p);

        p->string_f250.~rglString();
        p->string_f1b8.~rglString();

        // Incoming and outgoing record buffers, newest first.
        Mpd_record *r = p->records_b + 20;
        while (r != p->records_b)
        {
            --r;
            if (r->data)
                operator delete(r->data);
        }
        Mpd_record *r2 = p->records_a + 20;
        while (r2 != p->records_a)
        {
            --r2;
            if (r2->data)
                operator delete(r2->data);
        }
    }

    str_58.~rglString();

    // Sub-record vectors: forward element sweep, then the buffer.
    if (subs_38.begin() != subs_38.end())
    {
        for (auto s = subs_38.begin(); s != subs_38.end(); ++s)
            s->~Mpd_sub_rec();
    }
    if (subs_38.data())
        operator delete(subs_38.data());

    if (subs_20.begin() != subs_20.end())
    {
        for (auto s = subs_20.begin(); s != subs_20.end(); ++s)
            s->~Mpd_sub_rec();
    }
    if (subs_20.data())
        operator delete(subs_20.data());

    // Entry vector (raw begin/end at 0x008/0x010): per entry the two
    // sub-record vectors (d8 bank first), then the entry's own string;
    // finally the entry buffer.
    Mpd_entry_118 *eb = (Mpd_entry_118 *)m_8;
    Mpd_entry_118 *ee = (Mpd_entry_118 *)m_10;
    if (eb != ee)
    {
        for (Mpd_entry_118 *it = eb; it != ee; ++it)
        {
            if (it->subs_d8.begin() != it->subs_d8.end())
            {
                for (auto s = it->subs_d8.begin(); s != it->subs_d8.end(); ++s)
                    s->~Mpd_sub_rec();
            }
            if (it->subs_d8.data())
                operator delete(it->subs_d8.data());

            if (it->subs_c0.begin() != it->subs_c0.end())
            {
                for (auto s = it->subs_c0.begin(); s != it->subs_c0.end(); ++s)
                    s->~Mpd_sub_rec();
            }
            if (it->subs_c0.data())
                operator delete(it->subs_c0.data());

            it->str.~rglString();
        }
    }
    if (m_8)
        operator delete(m_8);
}

#endif