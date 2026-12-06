// Reconstructed campaign-map state: Game and its parties. The Party class
// lives in party.h (a superset of the minimal stub that used to sit here);
// game.h keeps the parts the script interpreter and the party methods need.

#ifndef WBRE_GAME_H
#define WBRE_GAME_H

#include "../src/rgl/rgl_game_object.h"
#include "../src/rgl/rgl_manifold.h"
#include "../src/rgl/rgl_resource_manager.h"
#include "../src/rgl/rgl_strategic_entity.h"
#include "../src/rgl/rgl_string.h"
#include "../src/rgl/rgl_io.h"
#include "../src/rgl/rgl_snprintf.h"
#include "../src/rgl/rgl_gl_common.h"
#include "../src/rgl/rgl_vec4_to_argb.h"
#include "../src/rgl/rgl_widget.h"
#include "achievement_manager.h"

#include "basic_game.h"
#include "game_sounds.h"
#include "item.h"
#include "language_manager.h"
#include "party.h"
#include "quest.h"
#include "rgl_containers.h"
#include "rgl_random.h"
#include "rgl_window_manager.h"

#include <math.h>

#include <deque>

#include <vector>

class rglScene;
class rglBody_part;

// A skill kind; 0x1e0 bytes.
struct Skill
{
    char pad_0[0x1cc];
    int max_level; // 0x1cc
    char pad_1d0[0x1d8 - 0x1d0];
    unsigned int flags; // 0x1d8 (0x10: the party leader's level adds a bonus)
    char pad_1dc[0x1e0 - 0x1dc];
};
extern Skill skills[42];

// Value of an item instance: the kind's value scaled by the modifier's price
// and rounded to the nearest integer (floor + 1 when the fraction exceeds 0.5).
static inline int item_sort_value(const Item &item)
{
    if (item.item_id < 0)
        return 0;
    float x = (float)item_kinds[item.item_id].value * item_modifiers[item.kind].price;
    float fl = floorf(x);
    int i = (int)fl;
    return (x - fl <= 0.5f) ? i : i + 1;
}

// Number of inventory slots a hero of a given (capped) skill level carries.
static const int k_hero_inv_slots[11] = {30, 36, 42, 48, 54, 60, 66, 72, 78, 84, 96};

// One entry of the global troop/skill table (Game::troop_kinds); 0x1070 bytes.
// Named fields at their absolute offsets; the rest is opaque padding.
struct Troop_kind
{
    int get_skill_level(int skill) const
    {
        return (skill_levels[skill / 8] >> (skill % 8 * 4)) & 0xf;
    }

    int inv_count() const
    {
        if (!(flags & 0x10))
            return 0x5a;
        int level = get_skill_level(12);
        int max = skills[12].max_level;
        if (level > max)
            level = max;
        switch (level)
        {
        case 0:
            return 0x1e;
        case 1:
            return 0x24;
        case 2:
            return 0x2a;
        case 3:
            return 0x30;
        case 4:
            return 0x36;
        case 5:
            return 0x3c;
        case 6:
            return 0x42;
        case 7:
            return 0x48;
        case 8:
            return 0x4e;
        case 9:
            return 0x54;
        case 10:
            return 0x60;
        default:
            return 0x60;
        }
    }

    char pad_0[0x268];
    unsigned long long flags;    // 0x268 troop flags (0x10 hero)
    unsigned long long flags_hi; // 0x270 (only the 0x10 bit is read; 0x278 must stay zero in codegen)
    char pad_278[0x284 - 0x278];
    int f_284;         // 0x284 faction index
    int upgrade_troop; // 0x288 nonzero: the troop can upgrade
    char pad_28c[0x290 - 0x28c];
    int strength; // 0x290
    int agility;  // 0x294
    int f298;     // 0x298
    int f29c;     // 0x29c
    union
    {
        unsigned int skill_levels[6];   // 0x2a0 4-bit skill levels, eight per word
        unsigned short skill_words[12]; // 0x2a0 the same bytes as 16-bit words
    };
    float f2b8[7];     // 0x2b8 (28 bytes)
    int experience;    // 0x2d4 hero experience
    float health;      // 0x2d8 hero hit points (percent)
    int f2dc;          // 0x2dc
    int f2e0;          // 0x2e0
    int f2e4;          // 0x2e4
    int level;         // 0x2e8
    int troop_class;   // 0x2ec default group class
    Item inv[96];      // 0x2f0..0x5f0 the troop's inventory items
    unsigned int gold; // 0x5f0
    char pad_5f4[0x1008 - 0x5f4];
    Item f_1008[10]; // 0x1008..0x1058 the ten equipment slots
    char pad_1058[0x1070 - 0x1058];
};

// The stream header a Site writes into the head of each of its two scene
// buffers: the header slot of a scene byte stream (rglIO_Stream's own).
static const unsigned long k_site_stream_header = 0x141bc48UL;
// The header of the binary scene streams a Site holds (rglIO_binary_stream's).
static const unsigned long k_site_binary_stream_header = 0x142e970UL;

typedef rglString rglString_alias __attribute__((__may_alias__));

// CRC helper; defined out of line in src/game/crc32.cpp.
class CCrc32Static
{
  public:
    static int StringCrc32(const char *str, unsigned int &crc);
};

// One element of Site::scene_entries; 0x2b8 bytes, released through its
// virtual destructor (a scene object) when the site is torn down. The
// destructor stays declared only: the release goes through the element's own
// vtable, and an inline body would make GCC null-check the vtable slot.
class Site_entry_base
{
  public:
    virtual ~Site_entry_base();
};

class Site_entry : public Site_entry_base
{
  public:
    char pad_8[0x2b8 - 0x8];
};

// One of the Site's two scene byte streams: a header slot (rewritten with the
// stream's own vtable when its buffers are set) over the shared rglIO_Stream
// buffer/position base.
struct Site_stream
{
    void *header;         // 0x00 stream vtable slot
    rglString m_a;        // 0x08 file name
    int f_a0;             // 0xa0
    bool m_auto_flush;    // 0xa4
    int m_flushed_length; // 0xa8 bytes of m_b already written out
    bool f_ac;            // 0xac
    rglString m_b;        // 0xb0 byte buffer
};

// A scene (site); 0x8328 bytes. The tail holds the scene streams (byte streams
// whose header slot is rewritten when their buffers are set) and the scene map.
struct Site : public rglSimple_game_object
{
    char pad_8[0x18 - 0x8];            // base vptr ends at 0x08
    unsigned long long scene_checksum; // 0x18 cached scene checksum (0: not computed)
    char pad_20[0x28 - 0x20];
    rglString f_28;     // 0x28 name of the scene entry
    rglString f_c0;     // 0xc0
    unsigned int flags; // 0x158 bit 0: indoors
    char pad_15c[0x160 - 0x15c];
    rglString f_160;           // 0x160
    rglString f_1f8;           // 0x1f8
    float f_290;               // 0x290
    float f_294;               // 0x294
    float f_298;               // 0x298
    float f_29c;               // 0x29c
    float f_2a0;               // 0x2a0
    rglString f_2a8;           // 0x2a8
    bool scene_objects_loaded; // 0x340 scene objects are loaded
    int f_344[16];             // 0x344
    int f_384;                 // 0x384 number of entries in f_344
    int f_388[16];             // 0x388
    int f_3c8;                 // 0x3c8 number of entries in f_388
    char pad_3cc[0x3d0 - 0x3cc];
    Site_entry *scene_entries;     // 0x3d0 begin/end/capacity of the entry vector
    Site_entry *scene_entries_end; // 0x3d8
    Site_entry *scene_entries_cap; // 0x3e0
    char pad_3e8[0x7fe8 - 0x3e8];  // 0x3e8 the scene map
    Site_stream scene_stream2;     // 0x7fe8 scene byte stream (header/m_a/m_b)
    Site_stream scene_stream1;     // 0x8130 scene byte stream (header/m_a/m_b)
    char pad_8278[0x8290 - 0x8278];
    rglString f_8290; // 0x8290

    // Serialises the site into the text form the scene files use.
    rglString get_file_string()
    {
        char buf[0x400];
        rgl_snprintf(buf, sizeof buf, "%s %s %d %s %s %f %f %f %f %f %s\n%d", f_28.char_p(), f_c0.char_p(),
                     static_cast<int>(flags), f_160.char_p(), f_1f8.char_p(), f_290, f_294, f_298, f_29c,
                     f_2a0, f_2a8.char_p(), f_384);
        rglString result(buf);
        for (int i = 0; i < f_384; i++)
        {
            result.append(' ');
            result.append(f_344[i]);
        }
        result.append('\n');
        result.append(f_3c8);
        for (int i = 0; i < f_3c8; i++)
        {
            result.append(' ');
            result.append(f_388[i]);
        }
        result.append('\n');
        result.append(f_8290);
        return result;
    }

    // The CRC32 of the site's text form, cached in scene_checksum (0: not yet
    // computed).
    // WBRE_EQUIV _ZN4Site18get_scene_checksumEv: GCC 5.4 codegen only: target
    //   frames 16B larger (result rglString at rsp+0x40 vs ours +0x30, buf at
    //   +0x100 vs +0xf0), keeps the cache load in rax for the early return vs
    //   our rbx, and swaps rbp/ebx roles; same calls, order and semantics
    unsigned long long get_scene_checksum()
    {
        if (scene_checksum)
            return scene_checksum;
        rglString s = get_file_string();
        CCrc32Static::StringCrc32(s.char_p(), *reinterpret_cast<unsigned int *>(&scene_checksum));
        return scene_checksum;
    }

    // Releases the loaded scene objects and resets the two scene streams.
    void unload_scene_objects();

    // WBRE_EQUIV _ZN4SiteD1Ev: base-subobject destructor, same body as ~Site
    // WBRE_EQUIV _ZN4SiteD2Ev: complete-object destructor, same body as ~Site
    // WBRE_EQUIV _ZN4SiteD0Ev: deleting dtor; this TU has no rglString/deque dtor
    //   definitions inlined, so the stream-buffer and rglString releases go out
    //   of line and the frame differs; the released objects and order match
    virtual ~Site()
    {
        char *b = reinterpret_cast<char *>(this);
        rglString *s = reinterpret_cast<rglString *>(b + 0x8290);
        s->~rglString();
        unsigned long owned = *reinterpret_cast<unsigned long *>(b + 0x8278);
        if (owned)
            ::operator delete(reinterpret_cast<void *>(owned));
        s = reinterpret_cast<rglString *>(b + 0x81e0);
        s->~rglString();
        *reinterpret_cast<unsigned long *>(b + 0x8130) = k_site_stream_header;
        s = reinterpret_cast<rglString *>(b + 0x8138);
        s->~rglString();
        s = reinterpret_cast<rglString *>(b + 0x8098);
        s->~rglString();
        *reinterpret_cast<unsigned long *>(b + 0x7fe8) = k_site_stream_header;
        s = reinterpret_cast<rglString *>(b + 0x7ff0);
        s->~rglString();
        char *end = b + 0x7fe8;
        char *p = end;
        while (p != b + 0x3e8)
        {
            p -= 0xf8;
            reinterpret_cast<std::deque<int> *>(p + 0xa0)->~deque<int>();
            reinterpret_cast<std::deque<int> *>(p + 0x50)->~deque<int>();
            reinterpret_cast<std::deque<int> *>(p)->~deque<int>();
        }
        char *q = *reinterpret_cast<char **>(b + 0x3d8);
        char *e = *reinterpret_cast<char **>(b + 0x3d0);
        while (e != q)
        {
            e -= 0x2b8;
            ::operator delete(*reinterpret_cast<void **>(e));
        }
        ::operator delete(reinterpret_cast<void *>(e));
        f_2a8.~rglString();
        f_1f8.~rglString();
        f_160.~rglString();
        f_c0.~rglString();
        f_28.~rglString();
    }

  private:
};

// Emission anchor: the site destructor is the reconstructed one for Site.
static inline void site_destroy(Site *site)
{
    site->~Site();
}

class Map_event_entity;

class Map_event : public rglSimple_game_object
{
  public:
    virtual ~Map_event() {}
    void terminate();
    void tick(float);
    void simulate_battle();

    // Resets the event to its default state (RGL object construction hook).
    void _rgl_construct_obj();
    // Places the event on the campaign map: find its start and landing quads,
    // set the spawn timer, and warn when a ship event is not on water/land.
    void start_up();

  private:
    char pad_8[0x14 - 0x8]; // 0x08
    int f14;                // 0x14
    rglString m_18;         // 0x18
  public:
    float f_b0;  // 0xb0
    float f_b4;  // 0xb4
    rglVec2 pos; // 0xb8 map position
    float f_c0;  // 0xc0
    float f_c4;  // 0xc4
    float f_c8;  // 0xc8 ground height under the start position
    float f_cc;  // 0xcc
    float f_d0;  // 0xd0
    char pad_d4[0xd8 - 0xd4];
    rglQuad *start_quad; // 0xd8 the quad under the start position
    rglQuad *quad;       // 0xe0 map quad
  private:
    Map_event_entity *f_e8; // 0xe8
    int f_f0;               // 0xf0
  public:
    int f_f4; // 0xf4 party id associated with the event (party id for get_visible_parties)
  private:
    int f_f8; // 0xf8 rgl_cur_msec timer type
    char pad_fc[0x100 - 0xfc];
    unsigned long f_100; // 0x100 start time in rgl_cur_msec units
    float f_108;         // 0x108 spawn delay (seconds)
    int f_10c;           // 0x10c
    char pad_110[0x118 - 0x110];
    int f_118; // 0x118 rgl_cur_msec timer type
    char pad_11c[0x120 - 0x11c];
    unsigned long f_120; // 0x120 last sound time in rgl_cur_msec units
    int f_128;           // 0x128 sound id
    char pad_12c[0x130 - 0x12c];
};

// Inline copy of rglHash_vector::operator[] for the party table; the standalone
// template instance is too large for GCC's inliner, but this one-call helper
// is folded into Game::get_instance_no_by_party_id.
static inline Party &get_party_ref(rglHash_vector<Party> &v, unsigned int id)
{
    if (id >= (unsigned)v.end_id)
        rgl_error("Hash vector failed at index %d", id);
    int index;
    if (id <= 10006 && v.hash_table[id].id == id)
        index = v.hash_table[id].index;
    else
    {
        int h = id % 10007;
        int tries = 0;
        while (v.hash_table[h].id != id && tries < 1000)
        {
            h = (h + 79) % 10007;
            tries++;
        }
        if (tries < 1000)
            index = v.hash_table[h].index;
        else
            index = -1;
    }
    Party *const *chunks = v.items.chunks.data();
    return chunks[index >> 4][index & 15];
}

// Hash lookup half of rglHash_vector<Party>::is_valid (the id bound is checked by
// the caller). Out of line, as in the original TU, so callers keep their call
// sites instead of inlining the probe loop.
static __attribute__((noinline)) int game_party_is_valid(rglHash_vector<Party> &parties, unsigned int id)
{
    int h;
    if (id <= 10006 && parties.hash_table[id].id == id)
        h = id;
    else
    {
        h = id % 10007;
        int tries = 0;
        while (parties.hash_table[h].id != id && tries < 1000)
        {
            h = (h + 79) % 10007;
            tries++;
        }
        if (tries == 1000)
            return 0;
    }
    int index = parties.hash_table[h].index;
    if (index < 0)
        return 0;
    return parties.items[index].valid == 1;
}

class Troop;

extern "C" char *__strcpy_chk(char *dest, const char *src, unsigned long long size);

// One campaign-map track (the marker trail a party leaves behind); 0x5c bytes.
struct Track
{
    rglVec3 pos;  // 0x00 map position of the track
    float radius; // 0x10 track radius
    int f14;      // 0x14
    int flags;    // 0x18 track flags (member count, party kind, random bits)
    char pad_1c[0x5c - 0x1c];
};

// The target inlines rglHash_vector<Party>::operator[] at attach_party_to_party's
// first lookup (the probe and the end_id check end up inside the function) while
// its later lookups keep the call; this mirrors the operator[] body so that first
// site stays inline here too.
// The slot index rglHash_vector<Party>::operator[] resolves id to (-1 when the
// probe runs out), i.e. the index the target feeds to its chunk arithmetic.
static inline int game_party_slot_index(rglHash_vector<Party> &parties, unsigned int id)
{
    if (id <= 10006 && parties.hash_table[id].id == id)
        return parties.hash_table[id].index;
    int h = id % 10007;
    int tries = 0;
    while (parties.hash_table[h].id != id && tries < 1000)
    {
        h = (h + 79) % 10007;
        tries++;
    }
    return (tries < 1000) ? parties.hash_table[h].index : -1;
}

static inline Party &game_party_ref(rglHash_vector<Party> &parties, unsigned int id)
{
    if (id >= (unsigned)parties.end_id)
        rgl_error("Hash vector failed at index %d", id);
    int index;
    if (id <= 10006 && parties.hash_table[id].id == id)
        index = parties.hash_table[id].index;
    else
    {
        int h = id % 10007;
        int tries = 0;
        while (parties.hash_table[h].id != id && tries < 1000)
        {
            h = (h + 79) % 10007;
            tries++;
        }
        index = (tries < 1000) ? parties.hash_table[h].index : -1;
    }
    Party *const *chunks = parties.items.chunks.data();
    return chunks[index >> 4][index & 15];
}

class Game
{
  public:
    // Declared, defined out of line elsewhere. Declaring it (instead of letting
    // the compiler synthesize one inline) keeps `delete cur_game` emitting a
    // call to Game::~Game rather than inlining a generated destructor.
    ~Game();
    // Positions the tooltip overlay at pos and fills it with the troop's name
    // and buying price; defined inline in troop.h.
    void setup_slot_troop_overlay(const Troop &troop, const rglVec2 &pos, int price);
    // Runs a game script command; the script writes its result back through
    // basic_game's scratch register, which the caller reads back. Declared,
    // defined out of line elsewhere.
    bool run_game_script(int command, int a, int b);
    // Same, with six script parameters; defined inline in game_script.h.
    bool run_game_script_6_vals(int command, int a, int b, int c, int d, int e, int f);
    // Removes a party from its leader's follower list and clears its
    // attachment in the campaign.
    // WBRE_EQUIV _ZN4Game12detach_partyEi: the target inlines the
    // rglHash_vector validity lookup and std::vector<int>::erase; standalone
    // this TU keeps the lookup as an out-of-line static helper and the vector
    // erase as a call, so only relocations and register allocation differ.
    __attribute__((noinline)) void detach_party(int id)
    {
        Party &party = parties[id];
        if ((unsigned)id < (unsigned)parties.end_id && parties.is_valid(id))
        {
            int parent = parties[id].f2a8;
            if ((unsigned)parent < (unsigned)parties.end_id && parties.is_valid(parent))
            {
                bool done = false;
                std::vector<int>::iterator dst = parties[parties[id].f2a8].attached_parties.begin();
                do
                {
                    if (dst >= parties[parties[id].f2a8].attached_parties.end())
                        break;
                    if (*dst == id)
                    {
                        parties[parties[id].f2a8].attached_parties.erase(dst);
                        done = true;
                    }
                    dst++;
                } while (!done);
                parties[parties[id].f2a8].flag_288 = 1;
                parties[id].flag_2ac = 0;
                parties[id].flag_288 = 1;
                parties[id].f2a8 = -1;
            }
        }
        (void)party;
    }
    // The map quad under a position, or the containing one when the stored
    // quad is stale; defined out of line.
    rglQuad *get_quad_at_point(const rglVec2 &pos, rglQuad *quad);
    // Attaches party_a to party_b: re-parents it when it is not already
    // attached to party_b (detaching it from its current leader first) and
    // lists it among party_b's followers.
    // WBRE_EQUIV _ZN4Game21attach_party_to_partyEii: identical lookups, branches and stores; the target inlines the first rglHash_vector<Party>::operator[] probe and calls it for the rest (and keeps std::vector<int>::push_back's slow path as a call), so only codegen differs
    __attribute__((noinline)) void attach_party_to_party(int party_a, int party_b)
    {
        Party &party = game_party_ref(parties, party_a);
        if (party.f2a8 != party_b)
        {
            if (parties[party_a].f2a8 >= 0)
                detach_party(party_a);
            parties[party_a].f2a8 = party_b;
            parties[party_b].attached_parties.push_back(party_a);
            parties[party_b].flag_288 = 1;
        }
    }
    // Collects party_no and, recursively, every party attached to it into
    // out (at most 128 entries); count is the running index in out.
    // WBRE_EQUIV _ZN4Game28get_all_attached_parties_auxEiPiRi: identical bound/validity checks, stores and recursion over attached_parties; the target keeps rglHash_vector<Party>::is_valid and operator[] as calls while standalone GCC inlines both (and the probe's modulo) into the body, so only codegen differs
    void get_all_attached_parties_aux(int party_no, int *out, int &count)
    {
        if ((unsigned)party_no >= (unsigned)parties.end_id)
            return;
        if (!parties.is_valid(party_no) || count >= 0x80)
            return;
        out[count] = party_no;
        count++;
        for (size_t i = 0; i < parties[party_no].attached_parties.size(); i++)
            get_all_attached_parties_aux(parties[party_no].attached_parties[i], out, count);
    }
    // Combined strength of a party and of every party attached to it; defined
    // inline in game_party_strength.h (it reads the campaign options).
    float get_total_party_strength(int party_no);
    // Adds a track at pos with the given radius for party_no; its frame (the
    // animated sprite sheet cell) is derived by get_track_frame. Defined
    // inline below the class.
    void add_track(int party_no, const rglVec3 &pos, const float &radius);
    void get_track_frame(Track &track);
    // Marks every party of `faction` (by its party id) as needing a label
    // refresh; defined inline below the class.
    void update_party_labels_of_faction(int faction);
    // Moves every member of party_a into party_b and (when party_b is the
    // player's party) re-seeds the member appearance table, then removes
    // party_a. remove_party is defined out of line elsewhere; party_join_party
    // is defined inline in game_party_join.h.
    void remove_party(int party_no);
    void party_join_party(int party_a, int party_b, bool flip_hero_flag);
    // Animates the campaign-map water meshes; defined inline in
    // game_update_water.h.
    void update_water();
    // Ground height under pos within scene's grid; defined inline in
    // game_height.h. Returns 1 when a containing quad was found.
    int get_height_at_point(rglScene *scene, const rglVec2 &pos, float &height);
    // The body part under pos whose quad winds all one way around pos (the
    // campaign-map scene's own grid); defined inline in game_height.h.
    static rglBody_part *find_quad_at_point(rglVec2 const *pos);
    // Random point within radius of pos (out), searched up to 50000 times;
    // defined inline in game_height.h. Returns the region-flags outcome.
    int get_random_point_near_pos(rglVec2 pos, float radius, rglVec2 &out, bool flag);

    // Detaches a party from its current attachment, then re-attaches it to
    // one of the special parties (main/first/second) or sets its flag.
    void quick_attach_party_to_current_battle(int party_no, int target)
    {
        if (field_141b8 == party_no || field_141bc == party_no || main_party == party_no)
            return;
        if (flag_141c4 == 0)
            return;
        Party &party = parties[party_no];
        if (party.f2a8 >= 0)
            detach_party(party_no);
        if (target == 0)
            attach_party_to_party(party_no, main_party);
        else if (target == 1)
            attach_party_to_party(party_no, field_141b8);
        else if (target == 2)
            attach_party_to_party(party_no, field_141bc);
        parties[party_no].flag_2ac = 1;
    }

    // Clear the wounded count of every hero stack in a party.
    // WBRE_EQUIV _ZN4Game22process_wounded_heroesEi: target calls rglHash_vector::is_valid's split-off lookup (0xebaf00, shared with other callers in its TU); standalone it is fully inlined
    __attribute__((noinline)) void process_wounded_heroes(int party_no)
    {
        if (parties.is_valid(party_no))
        {
            Party &party = parties[party_no];
            for (int i = 0; i < party.num_stacks; i++)
            {
                Party_stack &stack = party.stacks[i];
                if ((troop_kinds[stack.troop].flags & 0x10) && stack.cap != 0)
                    stack.cap = 0;
            }
        }
    }

    // Clamps the upgradeable member count of every stack to its current
    // strength, then removes the empty stacks from the end of the party (the
    // main party also shifts its member-seed grid) and re-derives the party's
    // aggregate state.
    // WBRE_EQUIV _ZN4Game12process_deadEi: the target calls the split-off
    // hash lookup (0xebaf00) for is_valid; standalone GCC inlines it, so only
    // code size and the validity-lookup instructions differ.
    void process_dead(int party_no)
    {
        if ((unsigned)party_no >= (unsigned)parties.end_id)
            return;
        if (!parties.is_valid(party_no))
            return;
        Party &party = parties[party_no];
        for (int i = 0; i < party.num_stacks; i++)
        {
            Party_stack &stack = party.stacks[i];
            if (stack.num_upgradeable > stack.cur)
                stack.num_upgradeable = stack.cur;
        }
        for (int i = party.num_stacks - 1; i >= 0; i--)
        {
            if (party.stacks[i].cur <= 0)
                party.remove_stack(i, party_no == main_party ? &member_seeds : 0);
        }
        party.check_sanity();
    }

    // Frees at least `needed` inventory slots of a troop: random non-quest
    // items are dropped when there are not enough empty slots, the inventory is
    // compacted, then the remaining items are ordered by kind and modifier
    // price (most valuable first).
    // WBRE_WIP _ZN4Game22ensure_inventory_spaceEii: fails fuzz --runs 1500 --seed 0x3c6ef372fe94f82a (run #253): stop mismatch: target=steps vs ours=ret; was EQUIV: identical slots,
    // random-drop, compaction and selection-sort logic; GCC 5.4 keeps the
    // skill level/index in different registers and lays out the loops with a
    // different induction-variable schedule.
    void ensure_inventory_space(int troop_no, int needed)
    {
        Troop_kind &troop = troop_kinds[troop_no];
        unsigned long long flags = troop.flags;
        int slots;
        if (flags & 0x10)
        {
            int level = troop.get_skill_level(12);
            int max = skills[12].max_level;
            if (level > max)
                level = max;
            slots = (level >= 0 && level <= 10) ? k_hero_inv_slots[level] : 0x60;
            if (slots <= 0)
                slots = 0x60;
        }
        else
            slots = 0x5a;
        int empty = 0;
        for (int i = 0; i < slots; i++)
            if (troop.inv[i].item_id == -1)
                empty++;
        if (empty < needed)
        {
            bool rand_used = false;
            int tries = 0;
            unsigned int seed = vc_rand_seed;
            do
            {
                int index = 0;
                if (slots > 1)
                {
                    rand_used = true;
                    seed = seed * 0x343fd + 0x269ec3;
                    index = (int)((seed >> 16) & 0x7fff) % slots;
                }
                Item &item = troop.inv[index];
                if (item.item_id != -1 && !(item_kinds[item.item_id].properties & 0x1000))
                {
                    item.item_id = -1;
                    empty++;
                }
                tries++;
            } while (tries < 200 && empty < needed);
            if (rand_used)
                vc_rand_seed = seed;
        }
        if (flags & 0x10)
        {
            int level = troop.get_skill_level(12);
            int max = skills[12].max_level;
            if (level > max)
                level = max;
            slots = (level >= 0 && level <= 10) ? k_hero_inv_slots[level] : 0x60;
            if (slots <= 0)
                slots = 0x60;
        }
        else
            slots = 0x5a;
        int first_empty = 0;
        while (first_empty < slots && troop.inv[first_empty].item_id != -1)
            first_empty++;
        int count = first_empty;
        for (int i = first_empty + 1; i < slots; i++)
        {
            if (troop.inv[i].item_id != -1)
            {
                troop.inv[count] = troop.inv[i];
                troop.inv[i].item_id = -1;
                count++;
            }
        }
        for (int i = 0; i + 1 < count; i++)
        {
            int best = i;
            for (int j = i + 1; j < count; j++)
            {
                int best_id = troop.inv[best].item_id;
                int cur_id = troop.inv[j].item_id;
                if (cur_id > best_id)
                {
                    best = j;
                    continue;
                }
                if (cur_id == best_id)
                {
                    float best_price = item_modifiers[troop.inv[best].kind].price;
                    float cur_price = item_modifiers[troop.inv[j].kind].price;
                    if (best_price < cur_price)
                        best = j;
                }
            }
            Item tmp = troop.inv[i];
            troop.inv[i] = troop.inv[best];
            troop.inv[best] = tmp;
        }
    }

    // Adds count troops of the given kind to a party and returns how many
    // troops that party gained. Newly created members of the main party get a
    // fresh random appearance seed in the per-member table.
    // WBRE_EQUIV _ZN4Game19add_troops_to_partyEiiib: codegen only; GCC 5.4 here puts this/param_1 in r15/r14 (target r14/r15) and orders the last<0 clamp after the first<last compare
    int add_troops_to_party(int param_1, int param_2, int param_3, bool param_4)
    {
        int old = count_troops_in_party(param_2, param_1, param_4);
        int pos = get_party_ref(parties, param_1).add_member(param_2, param_3, param_4, 0, false);
        if (param_1 == main_party && (unsigned)pos < 0x20)
        {
            int cur = parties[param_1].stacks[pos].cur;
            int first = cur - param_3;
            if (first < 0)
                first = 0;
            int last = cur;
            if (last > 0x1f)
                last = 0x1f;
            if (last < 0)
                last = 0;
            if (first <= 0x1f && first < last)
            {
                int *row = member_seeds[pos];
                unsigned int seed = vc_rand_seed;
                for (int i = first; i < last; i++)
                {
                    seed = seed * 0x343fd + 0x269ec3;
                    row[i] = (seed >> 16) & 0x7fff;
                }
                vc_rand_seed = seed;
            }
        }
        return count_troops_in_party(param_2, param_1, param_4) - old;
    }

    // Counts the troops of the given kind in a party.
    // WBRE_EQUIV _ZN4Game21count_troops_in_partyEiib: same inline party lookups, stack filter and count; GCC 5.4 lays out the kind branch blocks and assigns saved registers differently
    __attribute__((noinline)) int count_troops_in_party(int troop, int party_no, bool kind)
    {
        int total = 0;
        int i = 0;
        while (get_party_ref(parties, party_no).num_stacks > i)
        {
            Party &party = get_party_ref(parties, party_no);
            if (party.stacks[i].troop == troop)
            {
                if (!kind)
                {
                    if (!(parties[party_no].stacks[i].flags & 1))
                        total += parties[party_no].stacks[i].cur;
                }
                else
                {
                    if (parties[party_no].stacks[i].flags & 1)
                        total += parties[party_no].stacks[i].cur;
                }
            }
            i++;
        }
        return total;
    }

    // Relative strength of two parties, in the [-20, 20] range: the ratio of
    // the two sides' effective members, scaled by how large the forces are,
    // then adjusted by each side's leader skill.
    // WBRE_EQUIV _ZN4Game24compute_number_advantageEiii: same counts, clamping and skill adjustment; GCC 5.4 merges the size clamp into branchless SSE min/max and assigns saved registers differently
    int compute_number_advantage(int party_a, int party_b, int party_c)
    {
        int members = 0;
        int wounded = 0;
        int prisoners = 0;
        int heroes = 0;
        float strength_b = 0.0f;
        if ((unsigned)party_b < (unsigned)parties.end_id && game_party_is_valid(parties, party_b))
        {
            get_total_counts_in_party_aux(party_b, members, wounded, prisoners, heroes);
            strength_b = (float)(members - wounded);
        }
        float strength_a = 0.0f;
        if ((unsigned)party_a < (unsigned)parties.end_id && game_party_is_valid(parties, party_a))
            strength_a = (float)parties[party_a].count_members(0x110);
        float strength_c = 0.0f;
        if (party_c >= 0 && (unsigned)party_c < (unsigned)parties.end_id &&
            game_party_is_valid(parties, party_c))
        {
            get_total_counts_in_party_aux(party_c, members, wounded, prisoners, heroes);
            strength_c = (float)(members - wounded);
        }

        float ratio = (strength_c + strength_a) / strength_b;
        if (ratio >= 1.0f)
            ratio = ratio - 1.0f;
        else
            ratio = 1.0f - 1.0f / ratio;

        float size = (strength_c + strength_a + strength_b) / 50.0f;
        float scale = size;
        if (size < 0.5f)
            scale = 0.5f;
        else if (scale > 1.0f)
            scale = 1.0f;

        float value = ratio * scale;
        float base = floorf(value);
        int result = (int)base;
        if (!(value - base <= 0.5f))
            result++;

        if ((unsigned)party_a < (unsigned)parties.end_id && game_party_is_valid(parties, party_a))
            result += parties[party_a].get_skill_level(0xf) / 2;
        if ((unsigned)party_b < (unsigned)parties.end_id && game_party_is_valid(parties, party_b))
            result -= parties[party_b].get_skill_level(0xf) / 2;
        if (result > 20)
            result = 20;
        if (result < -20)
            result = -20;
        return result;
    }

    // Removes up to count troops of the given kind from a party's matching
    // stack (the last matching stack wins) and returns how many were removed.
    // The matching stack is the one whose kind bit agrees with hero_only; the
    // wounded count is reduced by the removed number when adjust_wounded, else
    // it is capped at what is left. An emptied stack is removed (shifting the
    // player's member-seed rows down for the player's own party).
    // WBRE_EQUIV _ZN4Game24remove_troops_from_partyEiiibb: identical per-stack scan (two inline
    // parties[party_no] lookups for num_stacks and stacks[i].troop, an out-of-line one for the
    // kind-bit test), the min(cur,count) clamp, the wounded/upgradeable updates and the
    // remove_stack/flag_288 tail; GCC 5.4 keeps stack_no in a register where the target spills it
    // and turns the kind-bit selection into cmovs instead of the target's duplicated branches.
    __attribute__((noinline)) int remove_troops_from_party(int party_no, int troop, int count, bool hero_only,
                                                           bool adjust_wounded)
    {
        int stack_no = -1;
        for (int i = 0; i < game_party_ref(parties, party_no).num_stacks; i++)
        {
            Party_stack &stack = game_party_ref(parties, party_no).stacks[i];
            if (stack.troop == troop &&
                (((char *)&parties[party_no].stacks[i].flags)[0] & 1 ? hero_only : !hero_only))
                stack_no = i;
        }
        if (stack_no < 0)
            return 0;
        Party_stack &stack = parties[party_no].stacks[stack_no];
        int cur = stack.cur;
        int removed = (cur <= count) ? cur : count;
        stack.cur = cur - removed;
        if (adjust_wounded)
        {
            stack.cap -= removed;
            if (stack.cap < 0)
                stack.cap = 0;
        }
        else if (cur < stack.cap)
            stack.cap = cur;
        if (cur < stack.num_upgradeable)
            stack.num_upgradeable = cur;
        Party &party = parties[party_no];
        if (cur - removed <= 0)
            party.remove_stack(stack_no, party_no == main_party ? &member_seeds : 0);
        party.flag_288 = 1;
        return removed;
    }

    // The terrain material of the given kind; each kind looks its material up
    // once and caches the pointer. Unknown kinds get the default material.
    // Defined inline in game_terrain_material.h: its guard keeps the
    // get_default_material call out of line, as in the target.
    rglMaterial *get_terrain_material(int type);

    // Creates a party from party template 3 holding a single hero of the given
    // troop kind and returns its id; pos is only forwarded to the template call.
    int create_party_from_template(rglVec2 pos, int template_no);
    // Attaches the party party_no to the campaign-map scene; defined elsewhere
    // (weak, reconstructed separately).
    void add_party_to_scene(int party_no);
    // WBRE_EQUIV _ZN4Game17create_hero_partyEi7rglVec3: identical template call, hero-name
    // selection (data text or the untranslated name), three inline parties[party_no] lookups
    // (name + hero flag, f214, add_member) and the same stores; only block layout and register
    // allocation differ (48 bytes).
    int create_hero_party(int troop_no, rglVec3 pos)
    {
        int party_no = create_party_from_template(*(rglVec2 const *)&pos, 3);
        Troop_kind &troop = troop_kinds[troop_no];
        const rglString *name = (const rglString *)((char *)&troop + 8);
        if (*(char *)&troop == 0)
        {
            const rglString *data_name =
                language_manager.get_data_text(*(const rglString *)((char *)&troop + 0x1d0));
            if (data_name)
                name = data_name;
        }
        Party &party = game_party_ref(parties, party_no);
        party.str_10 = *name;
        party.f_a8 = 1;
        game_party_ref(parties, party_no).f214 = troop.f_284;
        game_party_ref(parties, party_no).add_member(troop_no, 1, 0, 0, false);
        return party_no;
    }

    // Adds the six template stacks of party template template_no to the party
    // party_no; defined inline in game_party_template.h.
    void party_add_template(int party_no, int template_no, int param_3);

    // Accumulates a party's member, wounded, prisoner and hero counts; walks
    // the parties attached to it too. Defined inline in game_party_counts.h.
    void get_total_counts_in_party_aux(int party_no, int &num_members, int &num_wounded, int &num_prisoners,
                                       int &num_heroes);

    // A party-instance hash: combines the party id, the troop in one of its
    // stacks, and two caller-supplied terms with fixed constants.
    int get_instance_no_by_party_id(int party_id, int stack_no, int a, int b)
    {
        int hash = -0x1bf;
        if (party_id >= 0)
            hash = get_party_ref(parties, party_id).stacks[stack_no].troop * 0x1bf;
        return party_id * 0x7bb7 + hash + a + b + 0x45db;
    }

    // A troop's level in a skill: the stored level, plus the game script's
    // modifier when asked for, clamped to the skill's maximum.
    int troop_get_skill_level(const int &troop_no, const int &skill, bool use_script)
    {
        int level = troop_kinds[troop_no].get_skill_level(skill);
        if (use_script)
        {
            basic_game.scratch = 0;
            run_game_script(0x1b, troop_no, skill);
            level += (int)basic_game.scratch;
        }
        int result = 0;
        if (level >= 0)
        {
            int max = skills[skill].max_level;
            if (level > max)
                level = max;
            result = level;
        }
        return result;
    }

    // Split a shared experience award among the stacks of a party: each stack
    // gets xp proportional to its member count (the first hero counts as ten
    // shares, later heroes as three), then tell the player on the main party.
    // WBRE_EQUIV _ZN4Game23add_experience_to_partyEif: identical stack share
    // accounting, rounding and message; GCC 5.4 keeps the stack pointer in an
    // index/offset pair and orders the 0.5 rounding compare the other way
    // (cmova vs the target's cmovae with swapped operands).
    void add_experience_to_party(int party_id, float xp)
    {
        if ((unsigned)party_id >= (unsigned)parties.end_id)
            return;
        if (!game_party_is_valid(parties, party_id))
            return;
        Party &party = parties[party_id];
        int n = party.num_stacks;
        if (n <= 0)
            return;
        if (party.stacks[0].flags & 1)
            return;
        int total = 0;
        int count = 0;
        int i = 0;
        do
        {
            const Party_stack &stack = party.stacks[i];
            if (!(troop_kinds[stack.troop].flags & 0x10))
                total += stack.cur;
            else if (count == 0)
                total = (int)((float)total + 10.0f);
            else
                total = (int)((float)total + 3.0f);
            count++;
            if (count == n)
                break;
            i++;
            if (party.stacks[i].flags & 1)
                break;
        } while (true);
        if (total > 0)
        {
            float per = xp / (float)total;
            for (i = 0; i < n; i++)
            {
                const Party_stack &stack = party.stacks[i];
                if (!(troop_kinds[stack.troop].flags & 0x10))
                    party.add_experience_to_stack(i, (int)((float)stack.cur * per));
                else if (i == 0)
                    add_xp_to_troop(stack.troop, (int)(10.0f * per));
                else
                    add_xp_to_troop(stack.troop, (int)(3.0f * per));
                if (i + 1 >= n)
                    break;
                if (party.stacks[i + 1].flags & 1)
                    break;
            }
        }
        float fl = floorf(xp);
        int shown = (int)fl;
        if (xp - fl > 0.5f)
            shown++;
        if (shown == 0)
            return;
        if (party_id != main_party)
            return;
        char buf[512];
        rgl_snprintf(
            buf, sizeof buf,
            language_manager.get_text(rglString("ui_shared_number_experience_within_party")).char_p(), shown);
        rgl_window_manager.post_qued_msg_line(rglString(buf), -1);
    }

    // Serialises the campaign state to a stream. Returns false.
    bool save_state_of_game(rglIO_Stream &stream)
    {
        stream << field_14490;
        stream << field_14498;
        stream << field_1449c;
        stream << field_144a0;
        stream << field_144a4;
        stream << field_144a8;
        stream << field_14558;
        stream << field_144ac;
        stream << field_144b0;
        stream << field_144b4;
        stream << field_144b8;
        stream << field_14250;
        stream << field_14308;
        stream << field_14460;
        stream << field_141cc;
        stream << field_141b8;
        stream << field_141bc;
        stream << field_14464;
        stream << field_1446c;
        stream << field_14470;
        stream << field_14474;
        stream << field_14458;
        stream << field_1445c;
        rglString name = field_144c0;
        name.replace_spaces_with_underscores();
        if (name.length == 0)
            stream << "-1";
        else
            stream << name;
        stream << field_197b4;
        stream << field_197b8;
        stream << field_197bc;
        stream << field_197c0;
        stream << field_197c4;
        stream << field_197c8;
        stream << field_142f0;
        stream << field_14448;
        stream << field_14454;
        stream << field_14450;
        stream << field_1444c;
        for (int i = 0; i < 9; i++)
            stream << party_groups[i];
        return false;
    }

    // Add an item of the given kind and modifier to the player's inventory.
    // When the inventory is full, a unique item already there is displaced and
    // the displaced item is added recursively; failure to find a slot for a
    // unique item is reported.
    // WBRE_EQUIV _ZN4Game28add_item_to_player_inventoryEii: same empty-slot,
    // unique-displacement and recursive re-add logic; GCC 5.4 hoists the
    // item-kind uniqueness load above the empty-slot scan (the target leaves it
    // after the loop) and narrows the skill-word load to 16 bits.
    void add_item_to_player_inventory(int item_id, int modifier)
    {
        Troop_kind &troop = troop_kinds[player_troop];
        bool hero = (troop.flags & 0x10) != 0;
        int slots;
        if (hero)
        {
            int level = troop.get_skill_level(12);
            int max = skills[12].max_level;
            if (level > max)
                level = max;
            slots = (level >= 0 && level <= 10) ? k_hero_inv_slots[level] : 0x60;
        }
        else
            slots = 0x5a;
        if (slots > 0)
        {
            for (int i = 0; i < slots; i++)
            {
                if (troop.inv[i].item_id == -1)
                {
                    troop.inv[i].assign_item_kind(item_id);
                    troop.inv[i].set_modifier(modifier);
                    if (report_gold)
                    {
                        const Item_kind &kind = item_kinds[item_id];
                        const rglString *name = language_manager.get_data_text(kind.name);
                        const rglString &shown = name ? *name : kind.untranslated_name;
                        char *item_name = shown.char_p();
                        char buf[512];
                        rgl_snprintf(buf, sizeof buf,
                                     language_manager.get_text(rglString("ui_got_item_value")).char_p(),
                                     item_name);
                        rgl_window_manager.post_qued_msg_line(rglString(buf), 0xff80ff80);
                    }
                    return;
                }
            }
        }
        if (!(item_kinds[item_id].properties & 0x1000))
            return;
        if (hero)
        {
            int level = troop.get_skill_level(12);
            int max = skills[12].max_level;
            if (level > max)
                level = max;
            slots = (level >= 0 && level <= 10) ? k_hero_inv_slots[level] : 0x60;
            if (slots <= 0)
            {
                rgl_error("All items in inventory are unique!");
                return;
            }
        }
        else
            slots = 0x5a;
        for (int i = 0; i < slots; i++)
        {
            if (!(item_kinds[troop.inv[i].item_id].properties & 0x1000))
            {
                if (i != -1)
                {
                    int displaced = troop.inv[i + 1].item_id;
                    troop.inv[i].assign_item_kind(item_id);
                    troop.inv[i].set_modifier(0);
                    add_item_to_player_inventory(displaced, modifier);
                    return;
                }
                break;
            }
        }
        rgl_error("All items in inventory are unique!");
    }

    // Give xp to the player's troop, then split xp / heroes among the main
    // party's hero stacks (one non-hero stack is skipped).
    // WBRE_EQUIV _ZN4Game16add_xp_as_rewardEi: same basic-block structure; GCC 5.4 allocates registers differently (r13/r14 for the Party, pre-bumps the reward loop counter before idiv) - pure codegen diff [demoted: flaky insufficient coverage 1/17]
    void add_xp_as_reward(int xp)
    {
        add_xp_to_troop(player_troop, xp);
        Party &party = parties[main_party];
        int n = party.num_stacks;
        if (n > 0 && (party.stacks[0].flags & 1) == 0)
        {
            int i = 0;
            do
                i++;
            while (i < n && (party.stacks[i].flags & 1) == 0);
            n = i;
            if (n > 1)
            {
                int heroes = 0;
                for (i = 1; i < n; i++)
                    if (troop_kinds[party.stacks[i].troop].flags & 0x10)
                        heroes++;
                if (heroes != 0)
                    for (i = 1; i < n; i++)
                        if (troop_kinds[party.stacks[i].troop].flags & 0x10)
                            add_xp_to_troop(party.stacks[i].troop, xp / heroes);
            }
        }
    }

    // Prefixes the global mod_dir with the selected module's directory (the
    // Steam Workshop path when the module came from Steam, otherwise
    // "Modules/<name>/") and copies mod_dir plus `file_name` into a static
    // buffer which it returns.
    // Kept out of line: the callers (load_map_data and friends) call it.
    __attribute__((noinline)) char *mod_direct(const char *file_name)
    {
        extern bool is_selected_module_from_steam;
        extern rglString mod_dir;
        rglString get_path_of_workshop_item(rglString name);
        if (is_selected_module_from_steam)
        {
            mod_dir = get_path_of_workshop_item(field_a8);
            mod_dir.append(rglString("/"));
        }
        else
        {
            mod_dir = "";
            mod_dir.append(rglString("Modules/"));
            mod_dir.append(field_a8);
            mod_dir.append(rglString("/"));
        }
        static char directed_file_name[0x100];
        directed_file_name[0] = 0;
        __strcpy_chk(directed_file_name, mod_dir.char_p(), 0x100);
        strcat(directed_file_name, file_name);
        return directed_file_name;
    }

    // Loads the campaign-map mesh from the module's map.txt: the vertex and
    // face tables are read in and the manifold's face graph rebuilt. The mesh
    // is owned by basic_game.map_data and built only once.
    // WBRE_EQUIV _ZN4Game13load_map_dataEv: same 0x90 allocation and zeroing, empty open-list make_heap, mod_direct("map.txt")/open, the f_150 guard, the vertex (x/y/z then f_20 = -1) and face (flags, f_68, vertex_count, indices) reads, recompute and the stream teardown; only register allocation, block layout and the devirtualisation of the stream reads differ (the target keeps every rglIO_text_stream::operator>> a direct call, some of ours dispatch through vtable slots 0xb0/0x88).
    void load_map_data()
    {
        if (basic_game.field_78c0 != 0)
            return;
        rglManifold *map = new rglManifold;
        std::make_heap(map->open.begin(), map->open.end(), std::less<que_element>());
        map->f_68 = 0;
        map->f_6c = 0;
        map->f_70 = 0;
        map->f_78 = 0;
        map->f_7c = 0;
        map->f_80 = 0;
        map->stamp = 0;
        basic_game.map_data = map;

        rglInput_text_file_stream stream;
        stream.open(mod_direct("map.txt"));
        if (stream.f_150)
            return;
        int vertex_count;
        stream >> vertex_count;
        map->vertices.resize(vertex_count);
        for (int i = 0; i < vertex_count; i++)
        {
            rglManifold_vertex &v = map->vertices[i];
            stream >> v.pos.x >> v.pos.y >> v.pos.z;
            v.f_20 = -1.0f;
        }
        int face_count;
        stream >> face_count;
        map->faces.resize(face_count);
        for (int i = 0; i < face_count; i++)
        {
            rglManifold_face &f = map->faces[i];
            stream >> f.flags >> f.f_68 >> f.vertex_count;
            for (int j = 0; j < f.vertex_count; j++)
                stream >> f.vertices[j];
        }
        map->recompute();
        stream.f_150 = true;
    }

    // Blends the stance value (0 = neutral, positive = aggressive, negative =
    // cautious) into a colour, dimmed and tinted green when `dim` is set.
    // WBRE_EQUIV _ZN4Game21get_color_from_stanceEfi: identical blend formulas, operands and order; the target keeps the rglVec3 in a stack slot (reloading it for each component and storing the 1.0 defaults up front) while GCC 5.4 keeps it in xmm registers and drops the dead default stores - pure codegen difference.
    unsigned int get_color_from_stance(float stance, int dim)
    {
        rglVec3 col;
        col.x = 1.0f;
        col.y = 1.0f;
        col.z = 1.0f;
        if (stance >= -0.0001f)
        {
            if (stance > 0.0001f)
            {
                float inv = 1.0f - stance;
                col.x = inv * 0.75f + stance * 0.5f;
                col.y = inv * 0.95f + stance;
                col.z = inv * 0.65f + stance * 0.2f;
            }
        }
        else
        {
            float neg = -stance;
            col.x = neg * 0.95f + (stance + 1.0f) * 0.95f;
            col.y = neg * 0.0f + (stance + 1.0f) * 0.65f;
            col.z = col.y;
        }
        if (dim == 0)
        {
            col.y = col.y * 0.65f + 0.2f;
            col.x = col.x * 0.65f + 0.2f;
            col.z = 0.2f + 0.7f * (col.z * 0.65f);
        }
        col.w = 1.0f;
        return rgl_vec4_to_argb(col);
    }

    // WBRE_EQUIV _ZN4Game32update_average_difficulty_ratingEv: identical slider chain, operand order and running-average arithmetic; the target branches on field_778 to pick the 0.75/1.0 scale and schedules the float chain differently - pure codegen difference.
    // Folds the option-slider difficulty into a running average of the
    // difficulty rating over time.
    void update_average_difficulty_rating()
    {
        extern unsigned long rgl_cur_msec[];
        float scale = field_778 != 0 ? 0.75f : 1.0f;
        float value = (rgl_config.m_at_0x84 - 0.5f) * 0.15f + 1.0f;
        value *= scale;
        value *= 1.0f - (float)rgl_config.m_at_0x48 * 0.09f;
        value *= 1.0f - (float)rgl_config.m_at_0x4c * 0.15f;
        float wpn = (float)(rgl_config.m_at_0x54 - 2) * 0.15f + 1.0f;
        float pow_ = (float)(rgl_config.m_at_0x58 - 2) * 0.2f + 1.0f;
        value *= wpn;
        value *= pow_;
        if (rgl_config.m_at_0x7c == 1)
            value *= 1.2f;
        float old_total = field_144b8;
        float now = (float)(long)rgl_cur_msec[0] / 100000.0f;
        float dt = now - field_144bc;
        field_144bc = now;
        float w = ((float)rgl_config.lance_difficulty * 0.05f + 0.95f) * value;
        w *= (float)rgl_config.m_at_0x50 * 0.05f + 0.9f;
        float old_avg = field_144b4;
        int rating = (int)(w * 100.01f);
        float total = dt + old_total;
        field_144b8 = total;
        field_144b4 = ((float)rating * dt + old_avg * old_total) / total;
    }

    // Mark a quest as succeeded (the success flag and the "succeeded" bit),
    // show its name in the message log and play the success sound.
    void succeed_quest(int quest_no)
    {
        Quest &quest = quests[quest_no];
        quest.m_398 |= 0x1400;
        rglString name = quest.m_260;
        char buf[512];
        rgl_snprintf(buf, sizeof buf,
                     language_manager.get_text(rglString("ui_quest_succeeded_value")).char_p(),
                     name.char_p());
        rgl_window_manager.post_qued_msg_line(rglString(buf), 0xff90ff28);
        rglSound_properties props;
        game_sounds.play_sound_code(4, &props, 0);
    }

    // Mark a quest as failed, show its name in the message log and play the
    // failure sound.
    void fail_quest(int quest_no)
    {
        Quest &quest = quests[quest_no];
        quest.m_398 |= 0x1800;
        rglString name = quest.m_260;
        char buf[512];
        rgl_snprintf(buf, sizeof buf, language_manager.get_text(rglString("ui_quest_failed_value")).char_p(),
                     name.char_p());
        rgl_window_manager.post_qued_msg_line(rglString(buf), 0xffd02028);
        rglSound_properties props;
        game_sounds.play_sound_code(6, &props, 0);
    }

    // Clear a quest's state, show its name in the message log and play the
    // cancellation sound.
    void cancel_quest(int quest_no)
    {
        Quest &quest = quests[quest_no];
        quest.m_398 = 0;
        rglString name = quest.m_260;
        char buf[512];
        rgl_snprintf(buf, sizeof buf,
                     language_manager.get_text(rglString("ui_quest_cancelled_value")).char_p(),
                     name.char_p());
        rgl_window_manager.post_qued_msg_line(rglString(buf), 0xffd02028);
        rglSound_properties props;
        game_sounds.play_sound_code(7, &props, 0);
    }

    // Mark a quest as completed, show its name in the message log and play the
    // completion sound.
    // WBRE_EQUIV _ZN4Game12finish_questEi: the target shares one state-update tail that masks ah,0xfe; GCC 5.4 here merges it using ah,0xfc (bit 0x200 is known clear from the state test) and inverts the early 0x800 test branch polarity
    void finish_quest(int quest_no)
    {
        Quest &quest = quests[quest_no];
        if (!(quest.m_2f8 & 2))
        {
            if ((quest.m_398 & 0x300) != 0x100)
                return;
            if (quest.m_398 & 0x800)
            {
                quest.m_398 = (quest.m_398 & ~0x100) | 0x200;
                return;
            }
        }
        else if (quest.m_398 & 0x800)
        {
            quest.m_398 = 0;
            return;
        }
        {
            rglString name = quest.m_260;
            char buf[512];
            rgl_snprintf(buf, sizeof buf,
                         language_manager.get_text(rglString("ui_quest_completed_value")).char_p(),
                         name.char_p());
            rgl_window_manager.post_qued_msg_line(rglString(buf), 0xffd0f0c8);
            rglSound_properties props;
            game_sounds.play_sound_code(3, &props, 0);
        }
        if (quest.m_2f8 & 2)
        {
            quest.m_398 = 0;
            return;
        }
        quest.m_398 = (quest.m_398 & ~0x100) | 0x200;
    }

    // Mark a quest as concluded (the concluded bit), show its name in the
    // message log and play the conclusion sound.
    void conclude_quest(int quest_no)
    {
        Quest &quest = quests[quest_no];
        quest.m_398 |= 0x1000;
        rglString name = quest.m_260;
        char buf[512];
        rgl_snprintf(buf, sizeof buf,
                     language_manager.get_text(rglString("ui_quest_concluded_value")).char_p(),
                     name.char_p());
        rgl_window_manager.post_qued_msg_line(rglString(buf), 0xffd02028);
        rglSound_properties props;
        game_sounds.play_sound_code(5, &props, 0);
    }

    // Take a quest: stamp the giver troop and the campaign start time, then -
    // while the quest is not taken yet (or is completed) - log its name and
    // play the "new quest" sound.
    // WBRE_EQUIV _ZN4Game11start_questEii: fails fuzz --runs 1500 --seed 0x9e3779b97f4a7c15 (run #432): written pages differ: target_only=['0x111248000'] ours_only=[]; was EQUIV: body byte-identical from cvtsi2ss on; the target stores m_d74 before it reads rgl_cur_msec[field_14488], so a trapping clock index leaves the quest page dirty on the target side. GCC 5.4 otherwise hoists the clock load above the store; the signal fence (no emitted code) pins the source order so the fault-visible write order matches.
    void start_quest(int quest_no, int giver_troop)
    {
        extern unsigned long rgl_cur_msec[];
        Quest &quest = quests[quest_no];
        quest.m_d74 = giver_troop;
        __atomic_signal_fence(__ATOMIC_SEQ_CST);
        quest.m_d78 = (float)(long)(rgl_cur_msec[field_14488] - field_14490) / 100000.0f;
        if ((quest.m_2f8 & 2) || (quest.m_398 & 0x100) == 0)
        {
            rglString name = quest.m_260;
            char buf[512];
            rgl_snprintf(buf, sizeof buf, language_manager.get_text(rglString("ui_new_quest_taken")).char_p(),
                         name.char_p());
            rgl_window_manager.post_message_line(rglString(buf), 0xffd0f0c8, false);
            rglSound_properties props;
            game_sounds.play_sound_code(2, &props, 0);
            quest.m_398 = 0x100;
        }
    }

    // How many instances of item_id troop_no carries: over its inventory
    // slots (a hero's count depends on its skill level, everyone else uses the
    // flat 0x5a), plus its ten equipment slots when `equipment` is set.
    // WBRE_EQUIV _ZN4Game29count_item_instances_on_troopEiib: identical slots,
    // comparisons and counting loops; the target keeps the capped skill level in
    // 64-bit registers (cmovg rax,rdx, no sign-extension before the table index)
    // while GCC 5.4 here keeps it in eax and sign-extends it.
    int count_item_instances_on_troop(int item_id, int troop_no, bool equipment)
    {
        const Troop_kind &troop = troop_kinds[troop_no];
        int slots;
        if (troop.flags & 0x10)
        {
            int level = troop.skill_words[3] & 0xf;
            int max = skills[12].max_level;
            if (level > max)
                level = max;
            slots = (level >= 0 && level <= 10) ? k_hero_inv_slots[level] : 0x60;
        }
        else
            slots = 0x5a;
        int count = 0;
        for (int i = 0; i < slots; i++)
        {
            if (troop.inv[i].item_id == item_id)
                count++;
        }
        if (equipment)
        {
            for (int i = 0; i < 10; i++)
            {
                if (troop.f_1008[i].item_id == item_id)
                    count++;
            }
        }
        return count;
    }

    // Gold amount as display text: script 20 may replace the text, otherwise
    // the "ui_value_denars" locale string is formatted with the amount.
    __attribute__((noinline)) rglString get_money_string(int amount)
    {
        basic_game.m_810 = "";
        if (!run_game_script(0x14, amount, 0))
        {
            char buf[512];
            rgl_snprintf(buf, sizeof buf, language_manager.get_text(rglString("ui_value_denars")).char_p(),
                         amount);
            basic_game.m_810 = buf;
        }
        return basic_game.m_810;
    }

    // Picks a random troop from the upgrade chain of the given troop.
    // WBRE_EQUIV _ZN4Game16get_random_troopEib: target keeps the random value in eax and the pick in edx with cmovg ecx,edx; GCC 5.4 here accumulates the LCG in edx and flips the cmov operands (pure register-allocation diff)
    int get_random_troop(int troop_no, bool unused)
    {
        int troops[34];
        troops[0] = troop_no;
        int count = 0;
        int upgrade = troop_kinds[troop_no].upgrade_troop;
        while (upgrade != 0)
        {
            troops[++count] = upgrade;
            upgrade = troop_kinds[upgrade].upgrade_troop;
        }
        int max = troop_kinds[player_troop].level / 3 + 1;
        int pick = max > 1 ? vc_rand() % max + 1 : 1;
        if (count > pick)
            count = pick;
        return troops[count];
    }

    // Join cost: script answers if it sets one, otherwise level^2/20+25 scaled by 5x+2
    // (heroes cost a flat 2). The result is the low 32 bits of basic_game.scratch.
    int get_troop_join_cost(int troop_no)
    {
        if (troop_no < 0)
            return 0;
        basic_game.scratch = 0;
        if (run_game_script(0xd, troop_no, main_party))
            return basic_game.scratch;
        basic_game.scratch = 0;
        if (run_game_script(0xb, troop_no, main_party))
            return (int)((float)(int)basic_game.scratch * 5.0f + 2.0f);
        const Troop_kind &troop = troop_kinds[troop_no];
        if (troop.flags & 0x10)
            return 2;
        int level = troop.level;
        return (int)((float)(level * level / 20 + 25) * 5.0f + 2.0f);
    }

    // Declared elsewhere (inline in a header we do not include here): the
    // full experience award of a call to add_xp_to_troop.
    void add_xp_to_troop(int troop_no, int xp);

    // Take gold from a troop (never below zero); the player is told what was lost.
    void remove_gold_from_troop(int amount, int troop_no)
    {
        Troop_kind &troop = troop_kinds[troop_no];
        int gold = troop.gold - amount;
        if (gold < 0)
            gold = 0;
        troop.gold = gold;
        if (troop_no == 0 && report_gold && amount != 0)
        {
            char buf[512];
            rgl_snprintf(buf, sizeof buf, language_manager.get_text(rglString("ui_you_lost_value")).char_p(),
                         get_money_string(amount).char_p());
            rgl_window_manager.post_message_line(rglString(buf), -1, false);
            rglSound_properties props;
            game_sounds.play_sound_code(9, &props, 0);
        }
    }

    // Give gold to a troop (never below zero). For troop 0 (the player),
    // report the gain, run game script 49, and if it leaves reg0 at zero,
    // unlock achievement 49 once the troop holds 100000 gold or more.
    void add_gold_to_troop(int amount, int troop_no)
    {
        Troop_kind &troop = troop_kinds[troop_no];
        int gold = troop.gold + amount;
        if (gold < 0)
            gold = 0;
        troop.gold = gold;
        if (troop_no == 0)
        {
            if (report_gold && amount != 0)
            {
                char buf[512];
                rgl_snprintf(buf, sizeof buf,
                             language_manager.get_text(rglString("ui_you_got_value")).char_p(),
                             get_money_string(amount).char_p());
                rgl_window_manager.post_message_line(rglString(buf), -1, false);
                rglSound_properties props;
                game_sounds.play_sound_code(10, &props, 0);
            }
            run_game_script(49, 0, 0);
            if ((int)basic_game.registers[0] == 0 && troop_kinds[troop_no].gold >= 100000)
                achievement_manager.unlock_achievement(49);
        }
    }

    // Removes up to count items of the given kind from a troop's inventory
    // (and, when equipment is set, its equipment slots) and returns their
    // total value. Defined inline here because it is weak.
    // WBRE_EQUIV _ZN4Game23remove_items_from_troopEiiib: only the operand
    // order of the inventory item-id comparison differs (target cmp [rbx],r15d,
    // here cmp r15d,[rbx]); identical code otherwise.
    int remove_items_from_troop(int troop_no, int item_id, int count, bool equipment)
    {
        Troop_kind &troop = troop_kinds[troop_no];
        int item = item_id;
        int total = 0;
        int left = count;
        int n = troop.inv_count();
        for (int i = 0; i < n && left > 0; i++)
        {
            if (troop.inv[i].item_id == item)
            {
                total += item_sort_value(troop.inv[i]);
                troop.inv[i].item_id = -1;
                left--;
            }
        }
        if (equipment)
        {
            for (int i = 0; i < 10 && left > 0; i++)
            {
                if (troop.f_1008[i].item_id == item)
                {
                    total += item_sort_value(troop.f_1008[i]);
                    troop.f_1008[i].item_id = -1;
                    left--;
                }
            }
        }
        return total;
    }

    // Wage of a troop: the game script's answer if it sets one,
    // otherwise level^2 / 20 + 25 (heroes are paid nothing).
    int get_troop_wage(int troop_no)
    {
        if (troop_no < 0)
            return 0;
        basic_game.scratch = 0;
        if (run_game_script(11, troop_no, main_party))
            return basic_game.scratch;
        const Troop_kind &troop = troop_kinds[troop_no];
        if (troop.flags & 0x10)
            return 0;
        return troop.level * troop.level / 20 + 25;
    }

    // Attaches a new "map_legend" info mesh to a strategic entity.
    // WBRE_EQUIV _ZN4Game13add_info_meshEP19rglStrategic_entity: identical statement order, field offsets and calls; only codegen differs -- GCC 5.4 swaps the callee-saved registers (mesh in rbp, entity in rbx), spills the mesh pointer into the emplace_back argument slot before the rglString ctor instead of reloading it later, and reorders the vector-growth branch (8 bytes longer)
    rglMesh *add_info_mesh(rglStrategic_entity *entity)
    {
        rglMesh *mesh = new rglMesh();
        mesh->f_15c = 2;
        mesh->material = rgl_rm.get_material(rglString("map_legend"));
        mesh->render_flags = 1;
        if (mesh->f_2c4 != 1)
        {
            mesh->f_2c4 = 1;
            mesh->sorting_key_valid = false;
        }
        if (mesh->vertex_data_id != 1)
        {
            mesh->vertex_data_id = 1;
            mesh->sorting_key_valid = false;
        }
        entity->meshes.push_back(mesh);
        entity->compute_radius();
        return mesh;
    }

    // Rebuilds the floating info text of a strategic entity's mesh: empties
    // the mesh's dynamic parts and adds `text` with rgl_default_font. When
    // `flag` is set the text is scaled by field_14444 * scale.
    // WBRE_EQUIV _ZN4Game13set_info_meshEP7rglMeshRK9rglStringbjRKf: identical logic and stack-slot layout; GCC 5.4 gives the -f negation xmm0 (target xmm1), stores the two call-argument constants 0.1/0.3 in the opposite order, and flips the vertex-group loop's cmp operands - pure codegen.
    void set_info_mesh(rglMesh *mesh, const rglString &text, bool flag, unsigned int color,
                       const float &scale)
    {
        rglVec2 size;
        size.x = 0.2f;
        size.y = 0.2f;
        float pos = 0.05f;
        float layout = 0.95f;
        unsigned int flags = 0;
        if (flag)
        {
            float f = field_14444 * scale;
            flags = 0x10;
            layout = f;
            size.x = 0.6f * f;
            size.y = 0.6f * f;
            pos = -f;
        }
        rglFont *font = rgl_default_font;
        float x = 0.1f;
        float opacity = 0.3f;
        mesh->corner_skin.resize(0);
        mesh->mesh_vertices.resize(0);
        mesh->deform_weights.resize(0);
        mesh->face_corners.resize(0);
        mesh->vertex_groups.resize(0);
        font->add_text(text, x, size, *mesh, color, pos, layout, flags, opacity);
    }

    // Price of an item after skill, faction relation and modifier scaling.
    // WBRE_EQUIV _ZN4Game14get_item_priceERK4Itemibbb: target keeps Item::max_ammo out of line; GCC 5.4 inlines it here and assigns the bools/item pointers to different callee-saved registers, so only codegen differs.
    int get_item_price(const Item &item, int troop_no, bool param_3, bool param_4, bool param_5)
    {
        if (item.item_id < 0)
            return 0;
        if (item_kinds[item.item_id].value < 1)
            return 0;
        const Party &party = parties[main_party];
        int skill = party.get_skill_level(0);
        float factor = (1.0f - (float)skill * 0.06f) * 1.25f;
        if (param_3)
            factor *= 1.9f;
        const Item_kind &kind = item_kinds[item.item_id];
        if ((unsigned char)kind.properties == 11)
        {
            int skill2 = parties[main_party].get_skill_level(0);
            factor = 0.25f - (float)skill2 * 0.01f;
        }
        float price = (float)kind.value;
        if (kind.properties & 0x2000000)
        {
            int max = item.max_ammo();
            price = price * ((float)(int)(max - item.b0) / (float)max);
        }
        if (item.item_id >= 0 && item.kind != 0)
            price *= item_modifiers[item.kind].price;
        int result;
        if (param_4)
            result = (int)price;
        else
        {
            basic_game.scratch = 100;
            if (run_game_script(param_3 ? 8 : 7, item.item_id, (int)price))
                result = (int)(price * (float)basic_game.scratch / 100.0f);
            else
            {
                if (param_5)
                    price *= kind.field_d00;
                const char *row = field_141f8 + (long)troop_kinds[troop_no].f_284 * 0xd48;
                float relation = *(const float *)(row + 0x140);
                float rf;
                if (relation < -1.0f)
                    rf = 4.0f;
                else if (relation > 1.0f)
                    rf = 0.5f;
                else if (relation < 0.0f)
                    rf = 1.0f - relation * 3.0f;
                else
                    rf = 1.0f - relation * 0.5f;
                factor = factor * rf + 1.0f;
                if (param_3)
                    factor = 1.0f / factor;
                float x = price * factor;
                float fl = floorf(x);
                result = (int)fl;
                float frac = x - fl;
                if (!(frac <= 0.5f))
                    result = (int)fl + 1;
            }
        }
        if (result < 1)
            result = 1;
        return result;
    }

    // Picks a random item kind matching one of the four requested types. The
    // chance to accept a match scales with the player troop's level against
    // the item's value and, for armor/weapons, its best relevant stat.
    // WBRE_EQUIV _ZN4Game20get_random_item_kindEiiii: identical LCG selection, property/type filter, level/value chance and armor/weapon score; GCC 5.4 folds the four type compares into setcc/or and assigns the index/params to different callee-saved registers.
    int get_random_item_kind(int type1, int type2, int type3, int type4)
    {
        while (true)
        {
            int kind;
            if (num_item_kinds < 2)
                kind = 0;
            else
            {
                vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
                kind = (int)(((vc_rand_seed >> 16) & 0x7fff) % num_item_kinds);
            }
            Item item;
            item.assign_item_kind(kind);
            const Item_kind &ik = item_kinds[kind];
            unsigned int type = (unsigned int)ik.properties & 0xff;
            float chance = 1.0f;
            int result = -1;
            if ((ik.properties & 0x10000) && !(ik.properties & 0x1000) &&
                (type1 == (int)type || type2 == (int)type || type3 == (int)type || type4 == (int)type))
            {
                result = kind;
                chance =
                    ((float)troop_kinds[player_troop].level * 30.0f + 200.0f) / ((float)ik.value + 200.0f);
                if ((unsigned int)(type - 12) > 3)
                {
                    if ((unsigned int)(type - 2) <= 2)
                    {
                        int d1 = item.strike_damage(1);
                        int d0 = item.strike_damage(0);
                        if (d1 < d0)
                            d1 = d0;
                        if (d1 <= 10)
                            chance = 0.0f;
                    }
                }
                else
                {
                    int score = item.leg_armor();
                    int head = item.head_armor();
                    if (head > score)
                        score = head;
                    int body = item.body_armor();
                    if (body > score)
                        score = body;
                    if (score < 5)
                        chance = 0.0f;
                }
            }
            vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
            float r = (float)(((vc_rand_seed >> 16) & 0x7fff) % 15817) / 15817.0f;
            if (r < chance && result != -1)
                return result;
        }
    }

    // Data members (public: script.cpp and the party methods reach them).
    // Offsets are absolute from the object start; access specifiers do not
    // change layout or codegen.
    char pad_0[0xa8];
    rglString field_a8; // 0x00a8 selected module name (mod_direct appends it)
    char pad_b0[0x1e0 - 0x140];
    rglString party_groups[9]; // 0x01e0 names of the nine party groups
    int main_party;            // 0x0738 the player's party id
    char pad_73c[0x74c - 0x73c];
    int player_troop; // 0x074c
    int field_750;    // 0x0750
    char field_754;   // 0x0754
    char field_755;   // 0x0755
    char pad_756[0x774 - 0x756];
    int field_774; // 0x0774
    int field_778; // 0x0778
    char pad_77c[0x818 - 0x77c];
    long conv_begin; // 0x0818
    long conv_end;   // 0x0820
    char pad_828[0x850 - 0x828];
    Map_event **events; // 0x0850 base of an 8-byte-stride array (leave_battle)
    char pad_858[0x870 - 0x858];
    rglHash_vector<Party> parties; // 0x0870
    char pad_14168[0x14174 - 0x14168];
    int field_14174; // 0x14174
    char pad_14178[0x141a8 - 0x14178];
    Troop_kind *troop_kinds; // 0x141a8 base of the 0x1070-stride troop table
    int field_141b0;         // 0x141b0
    char pad_141b4[0x141b8 - 0x141b4];
    int field_141b8; // 0x141b8 party id (first special party)
    int field_141bc; // 0x141bc party id (second special party)
    char pad_141c0[0x141c4 - 0x141c0];
    char flag_141c4; // 0x141c4 nonzero: battle attachments are active
    char pad_141c5[0x141c8 - 0x141c5];
    int conv_sentence_option; // 0x141c8
    int field_141cc;          // 0x141cc
    char pad_141d0[0x141e0 - 0x141d0];
    int report_gold; // 0x141e0 nonzero: the player is told of gold lost
    char pad_141e4[0x141f8 - 0x141e4];
    char *field_141f8; // 0x141f8 faction relation rows (0xd48 stride)
    int field_14200;   // 0x14200
    char pad_14204[0x14208 - 0x14204];
    Site *sites; // 0x14208
    char pad_14210[0x14218 - 0x14210];
    Quest *quests; // 0x14218 base of the 0xda0-stride quest table
    char pad_14220[0x14238 - 0x14220];
    std::vector<Track> tracks; // 0x14238 the campaign-map tracks
    rglString field_14250;     // 0x14250
    char pad_142e8[0x142f0 - 0x142e8];
    long long field_142f0; // 0x142f0
    char pad_142f8[0x14308 - 0x142f8];
    bool field_14308; // 0x14308
    char pad_14309[0x14444 - 0x14309];
    float field_14444; // 0x14444 info-mesh text scale
    float field_14448; // 0x14448
    int field_1444c;   // 0x1444c
    int field_14450;   // 0x14450
    int field_14454;   // 0x14454
    int field_14458;   // 0x14458
    int field_1445c;   // 0x1445c
    int field_14460;   // 0x14460
    int field_14464;   // 0x14464
    char pad_14468[0x1446c - 0x14468];
    int field_1446c; // 0x1446c
    int field_14470; // 0x14470
    int field_14474; // 0x14474
    char pad_14478[0x14488 - 0x14478];
    int field_14488; // 0x14488 rgl_cur_msec timer type of the campaign clock
    char pad_1448c[0x14490 - 0x1448c];
    long long field_14490; // 0x14490
    int field_14498;       // 0x14498
    int field_1449c;       // 0x1449c
    int field_144a0;       // 0x144a0
    int field_144a4;       // 0x144a4
    int field_144a8;       // 0x144a8
    float field_144ac;     // 0x144ac
    float field_144b0;     // 0x144b0
    float field_144b4;     // 0x144b4
    float field_144b8;     // 0x144b8 running total of the difficulty-rating weights
    float field_144bc;     // 0x144bc time stamp of the last update_average_difficulty_rating
    rglString field_144c0; // 0x144c0
    int field_14558;       // 0x14558
    char pad_1455c[0x164a0 - 0x1455c];
    rglMatrix_frame spawn_frame; // 0x164a0 frame Mission::spawn_troop places the new agent in
    char pad_164e0[0x164e8 - 0x164e0];
    int member_seeds[32][32]; // 0x164e8 random appearance seed per party-stack member
    char pad_174e8[0x194f4 - 0x174e8];
    int trace_scripts;                 // 0x194f4 log runs of the script named trace_script_name
    rglString trace_script_name;       // 0x194f8
    int trace_flags;                   // 0x19590 low half of a traced script run's trace argument
    char pad_19594[0x19630 - 0x19594]; // 0x19594
    int m_19630;                       // 0x19630
    int m_19634;                       // 0x19634 map-editor active flag
    char pad_19638[0x1963c - 0x19638]; // 0x19638
    int m_1963c;                       // 0x1963c map-editor realtime flag
    char pad_19640[0x19660 - 0x19640]; // 0x19640
    int m_19660;                       // 0x19660 editor list top (-1 when none)
    int m_19664;                       // 0x19664 editor list selection (-1 when none)
    int m_19668;                       // 0x19668 editor selection mirror (-1 when none)
    int m_1966c;                       // 0x1966c editor selection mirror (-1 when none)
    char pad_19670[0x197ac - 0x19670]; // 0x19670
    int m_197ac;                       // 0x197ac unsaved editor changes pending
    char pad_197b0[4];                 // 0x197b0
    int field_197b4;                   // 0x197b4
    int field_197b8;                   // 0x197b8
    int field_197bc;                   // 0x197bc
    int field_197c0;                   // 0x197c0
    int field_197c4;                   // 0x197c4
    int field_197c8;                   // 0x197c8
    char pad_197cc[0x197f0 - 0x197cc];
    int m_197f0;                       // 0x197f0
    char pad_197f4[0x198ac - 0x197f4]; // 0x197f4
    int field_198ac;                   // 0x198ac
    rglString conv_strings[5];         // 0x198b0 (5 * 0x98 = 0x2f8, ends at 0x19ba8)
    unsigned char field_19ba8;         // 0x19ba8
};

extern Game *cur_game;

// Adds a campaign-map track for party_no at pos with the given radius: the
// member/prisoner total and a random byte go into the track flags (the party's
// f234 byte lands in bits 8-15), then get_track_frame derives the animation
// cell and the track is appended to Game::tracks.
// WBRE_EQUIV _ZN4Game9add_trackEiRK7rglVec3RKf: identical count clamp, LCG reseed, flag bits (total byte,
// seed bits 16-19, party f234 byte in bits 8-15 -- the target's f234 < 0 branch only re-inserts 0xff, which
// is the same byte), get_track_frame call and push_back; only register allocation/scheduling differ.
inline void Game::add_track(int party_no, const rglVec3 &pos, const float &radius)
{
    Party &party = parties[party_no];
    Track track;
    track.pos = pos;
    track.radius = radius;
    track.f14 = 0;
    track.flags = 0;
    int num_members = 0;
    int num_wounded = 0;
    int num_prisoners = 0;
    int num_heroes = 0;
    get_total_counts_in_party_aux(party_no, num_members, num_wounded, num_prisoners, num_heroes);
    int total = num_members + num_prisoners;
    unsigned int count = total > 0xfe ? 0xffu : (unsigned int)(unsigned char)total;
    vc_rand_seed = vc_rand_seed * 0x343fd + 0x269ec3;
    track.flags = (track.flags & 0xfff0ff00u) | count | (vc_rand_seed & 0xf0000u) |
                  ((unsigned int)(unsigned char)party.f234 << 8);
    get_track_frame(track);
    tracks.push_back(track);
}

// Walks the allocated party slots; for every live slot it takes the party's id,
// looks that party up and flags it (flag_289) when its faction matches, then
// resumes the slot scan one past the looked-up party's own slot.
// WBRE_EQUIV _ZN4Game30update_party_labels_of_factionEi: identical slot scans,
// hash lookups (operator[] inlined three times by the target) and stores; the
// target merges the lookup bodies into shared blocks and reuses r8/rbp across
// them, so only block layout and register allocation differ.
inline void Game::update_party_labels_of_faction(int faction)
{
    int num_allocated = parties.items.num_allocated;
    int end = parties.end_id;
    int id = end;
    if (num_allocated >= 1)
    {
        for (int i = 0;;)
        {
            Party &party = parties.items[i];
            if (party.valid == 1)
            {
                id = party.id;
                break;
            }
            i++;
            if (i == num_allocated)
                break;
        }
    }
    for (;;)
    {
        if ((unsigned)end <= (unsigned)id)
            return;
        Party &party = parties[id];
        if (party.f214 == faction)
            parties[id].flag_289 = 1;
        int slot = game_party_slot_index(parties, (unsigned)id) + 1;
        id = end;
        if (num_allocated > slot)
        {
            for (int i = slot;;)
            {
                Party &next = parties.items[i];
                if (next.valid == 1)
                {
                    id = next.id;
                    break;
                }
                i++;
                if (num_allocated == i)
                    break;
            }
        }
    }
}

#endif // WBRE_GAME_H
