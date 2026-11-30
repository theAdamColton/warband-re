// rglSound.

class rglSound
{
  public:
    float get_volume() const;

  private:
    int id;    // 0x0
    int flags; // 0x4: bits 8-11 volume (0 = default 10)
};

float rglSound::get_volume() const
{
    int v = (flags & 0xf00) >> 8;
    if (v == 0)
        v = 10;
    return v * (1.0f / 15.0f);
}
