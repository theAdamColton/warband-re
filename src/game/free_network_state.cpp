// Free functions: network diagnostics.

#include <vector>

#include "../../include/network_player.h"
#include "../rgl/rgl_io.h"

extern char multiplayer_data[];

// Writes the state of the first player's receive buffers to the log; called
// when the network code hits an error.
void dump_current_network_state()
{
    Network_player &player = *(Network_player *)(multiplayer_data + 0x158);
    rgl_log << "\nNetwork state at error:\nNum stalled packets:" << player.field_f4a0.size();
    for (int i = 0; i < player.field_f4a0.size(); i++)
    {
        rgl_log << "\nStalled packet #" << i << "highest received packet id:" << player.stalled_packet_ids[i];
    }
    rgl_log << "\nCurrent packet highest received packet id:" << player.field_f360;
    rgl_log << "\nCurrent packet highest confirmed sent packet id:" << player.field_f364;
}