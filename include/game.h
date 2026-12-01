// Reconstructed campaign-map state: Game and its parties (the members the
// script interpreter reads, at their absolute offsets).

#ifndef WBRE_GAME_H
#define WBRE_GAME_H

#include "rgl_containers.h"

#include <vector>

// A map party; 0x5e10 bytes.
class Party
{
  public:
    char pad_0[0x290];                 // 0x0000
    std::vector<int> attached_parties; // 0x0290 ids of the parties attached to this one
    char pad_2a8[0x5e10 - 0x2a8];      // 0x02a8
};

class Game
{
  public:
    char pad_0[0x870];             // 0x0000
    rglHash_vector<Party> parties; // 0x0870
};

extern Game *cur_game;

#endif
