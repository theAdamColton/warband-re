// Reconstructed multiplayer player table: the members the script interpreter
// reads, at their absolute offsets.

#ifndef WBRE_MULTIPLAYER_DATA_H
#define WBRE_MULTIPLAYER_DATA_H

// One player slot; 0x103c8 bytes.
class Network_player
{
  public:
    bool is_active() const
    {
        return status == 2;
    }

    int status;                 // 0x00000 (2 = active)
    char pad_4[0x103c8 - 0x04]; // 0x00004
};

class Multiplayer_data
{
  public:
    char pad_0[0x158];           // 0x000
    Network_player players[250]; // 0x158
};

extern Multiplayer_data multiplayer_data;

#endif
