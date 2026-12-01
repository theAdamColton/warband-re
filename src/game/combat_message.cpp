// Combat_message: the payload of an order / combat event sent over the wire.
// init_combat_message just copies the three parameters into the members.

class Combat_message
{
  public:
    void init_combat_message(const int &a, const int &b, const int &c);

  private:
    int x; // 0x0
    int y; // 0x4
    int z; // 0x8
};

void Combat_message::init_combat_message(const int &a, const int &b, const int &c)
{
    x = a;
    y = b;
    z = c;
}
