// Agent: only the member touched by get_currently_being_used_item_id is
// modelled, at its absolute offset. The leading pad stands in for the rest of
// the class (including its vtable) so the offset matches the original.
class Agent
{
  public:
    int get_currently_being_used_item_id() const;

  private:
    char pad_0[0x28]; // 0x0000
    int used_item_id; // 0x0028
};

int Agent::get_currently_being_used_item_id() const
{
    return used_item_id;
}
