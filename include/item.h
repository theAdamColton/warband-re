// Reconstructed Item: a lightweight game object (no vtable). `item_id` (0x0)
// and `cur_ammo` (0x4) are the members this object carries; every other item
// datum is looked up through the global `item_kinds` table (a pointer to
// 0xd28-byte `Item_kind` entries) indexed by `item_id`. `kind` is the high
// byte of `cur_ammo` (offset 0x7), hence the union.
//
// `item_kinds` is a pointer (not an array): the reconstructed methods address
// it as `item_kinds[item_id].field`, which the compiler lowers to a 64-bit
// `item_id * 0xd28` scale plus a load-add of the pointer. (agent.cpp sees the
// same symbol as a char array for its byte-offset reads; the two declarations
// live in separate translation units.)

#ifndef WBRE_ITEM_H
#define WBRE_ITEM_H

// One entry of the global item-data table; 0xd28 bytes. Named fields sit at
// their absolute offsets; the rest is opaque padding.
struct Item_kind
{
    char pad_a[0xcb0];
    unsigned char type; // 0xcb0 (9 marks the class read by set_action_channel)
    unsigned char pad_cb1;
    unsigned char flags_cb2; // 0xcb2 (0x10: reload while mounted is unrestricted)
    char pad_cb3[0xcb8 - 0xcb3];
    unsigned long long properties; // 0xcb8 (bits 36..39: ranged reload kind)
    char pad_ce0[0xce8 - 0xcc0];
    int accuracy_val; // 0xce8
    char pad_b[0xcf0 - 0xcec];
    int missile_len; // 0xcf0 (Missile::missile_length casts this int to float)
    char pad_c[0xd28 - 0xcf4];
    int get_meta_mesh_for_modifier(int kind);
};

extern Item_kind *item_kinds;
extern int num_item_kinds;

class Item
{
  public:
    // global (out-of-line) methods
    int accuracy() const;
    void assign_item_kind(int kind);
    int strike_damage(int hand) const;
    int speed_rating() const;
    int horse_charge() const;
    int horse_speed() const;
    int horse_maneuver() const;

    // weak (inline) methods
    int get_meta_mesh() const;
    int max_ammo() const;
    int max_hitpoints() const;
    int head_armor() const;
    int body_armor() const;
    int leg_armor() const;
    int get_difficulty() const;
    int get_mesh_name__() const;
    int get_extra_meta_mesh(unsigned long long const &m) const;
    void refill(int new_value);
    void increase_spent_ammo(int n);

  private:
    int item_id; // 0x0
    union
    {
        int cur_ammo; // 0x4
        struct
        {
            unsigned char b0;
            unsigned char b1;
            unsigned char b2;
            unsigned char kind; // 0x7 high byte of cur_ammo
        };
    };
};

#endif
