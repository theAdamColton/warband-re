// Reconstructed Client_network: multiplayer client-side network state.

#ifndef WBRE_CLIENT_NETWORK_H
#define WBRE_CLIENT_NETWORK_H

class Client_network
{
  public:
    void apply_player_movement_data();
    void disconnect_player_immediate(int const &player_no);
};

extern int client_network_0x40f33f8;

#endif
