// Fading_out_entity: a timed fade-out wrapper around a scene entity.
// Stored in an rglStable_vector (0x38 bytes each); the timer index at 0x20
// indexes rgl_cur_msec and the flags at 0x34/0x35 are the fade state.

#ifndef WBRE_FADING_OUT_ENTITY_H
#define WBRE_FADING_OUT_ENTITY_H

#include <cstddef>

extern unsigned long rgl_cur_msec[5];

class rglStrategic_entity;

class Fading_out_entity
{
  public:
    virtual ~Fading_out_entity() {}
    virtual void _rgl_construct_obj()
    {
        f_34 = 1;
        f_35 = 1;
        f_28 = rgl_cur_msec[timer_type];
    }
    void remove_from_scene();
    void set_entity(rglStrategic_entity *e, bool clear_owner);

  private:
    char pad_08[8];              // 0x08
    char pad_10[8];              // 0x10
    rglStrategic_entity *entity; // 0x18
    int timer_type;              // 0x20
    char pad_24[4];              // 0x24
    unsigned long long f_28;     // 0x28 timestamp captured at construction
    float f_30;                  // 0x30
    char f_34;                   // 0x34
    char f_35;                   // 0x35
    char pad_36[2];              // 0x36
};

#endif
