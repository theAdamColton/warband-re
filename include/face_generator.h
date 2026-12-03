// Reconstructed Face_generator: owns a raw array of Face_instance (the skin
// table). The destructor iterates the range and calls operator delete on the
// base pointer.

#ifndef WBRE_FACE_GENERATOR_H
#define WBRE_FACE_GENERATOR_H

#include "face_instance.h"

class Face_generator
{
  public:
    char pad_0[0x18];
    Face_instance *skins; // 0x18 begin of the raw array
    Face_instance *end;   // 0x20 one past the last element
    char pad_28[0x30 - 0x28];
    unsigned int num_skins; // 0x30
};

extern Face_generator face_gen;

#endif
