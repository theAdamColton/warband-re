// Combat_message: the payload of an order / combat event sent over the wire.

class Combat_message
{
  public:
    void init_combat_message(const int &a, const int &b, const int &c);
    void add_message_value(const int &v);

  private:
    int x;              // 0x0
    int y;              // 0x4
    int z;              // 0x8
    int values[32];     // 0xc
    unsigned int count; // 0x8c
};

void Combat_message::init_combat_message(const int &a, const int &b, const int &c)
{
    x = a;
    y = b;
    z = c;
}

void Combat_message::add_message_value(const int &v)
{
    values[count] = v;
    count++;
}
