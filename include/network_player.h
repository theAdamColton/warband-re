// Reconstructed Network_player: a large per-client multiplayer record. Only
// the two 9-int arrays that the reconstructed methods touch are named; the
// rest of the object is opaque padding sized to keep those arrays at their
// absolute offsets (bought_item_ids @ 0xf3a4, item_slot_picked @ 0xf3c8).
//
// The class is reconstructed non-polymorphic: none of the byte-matched methods
// touches a vtable, so no vtable/type layout beyond these offsets is required.
// The remaining t300 methods (set_active_state, the add_event_to_send family,
// item_is_default) are declared but left undefined - they reach into
// multiplayer/network state that is not reconstructable here.

#ifndef WBRE_NETWORK_PLAYER_H
#define WBRE_NETWORK_PLAYER_H

struct MPL_event; // forward decl for the (undefined) add_event_to_send family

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

  private:
    char pad[0xf3a4];
    int bought_item_ids[9];  // 0xf3a4
    int item_slot_picked[9]; // 0xf3c8
    char pad_tail[0x14];     // through 0xf400
};

#endif
