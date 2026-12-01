// rglSound_manager: only the field written by set_mood is modelled, at its
// absolute offset. The leading pad stands in for the rest of the class
// (including any vtable) so the offset matches the original.
class rglSound_manager
{
  public:
    void set_mood(int mood);

  private:
    char pad_0[0x68]; // 0x0000
    int mood_;        // 0x0068
};

void rglSound_manager::set_mood(int mood)
{
    mood_ = mood;
}
