// Reconstructed Face_instance: the layout needed for ~Face_generator and
// Agent::make_voice. sizeof(Face_instance) == 0x478.

#ifndef WBRE_FACE_INSTANCE_H
#define WBRE_FACE_INSTANCE_H

class Face_instance
{
  public:
    ~Face_instance();

    char pad_0[0x440];
    int voices[14]; // 0x440 sound per voice type, -1 if none
};

#endif
