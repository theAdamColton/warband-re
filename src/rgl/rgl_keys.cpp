// rglKeys: keyboard state. The pure int/short conversions are static helpers
// that do not touch the instance.

class rglKeys
{
  public:
    void shorts_to_int(short &a, short &b);
    void int_to_shorts(int &a, short &b, short &c);
};

void rglKeys::int_to_shorts(int &a, short &b, short &c)
{
    c = (short)a;
    a >>= 16;
    b = a;
}
