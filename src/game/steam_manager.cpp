// Steam_manager: callback stubs for the Steamworks interface.

#include "../rgl/rgl_io.h"

struct GSClientApprove_t;
struct SteamServersConnected_t;
struct SteamServersDisconnected_t;

class Steam_manager
{
  public:
    void OnGSClientApprove(GSClientApprove_t *p);
    void OnSteamServersConnected(SteamServersConnected_t *p);
    void OnSteamServersDisconnected(SteamServersDisconnected_t *p);
};

void Steam_manager::OnGSClientApprove(GSClientApprove_t *p) {}

void Steam_manager::OnSteamServersConnected(SteamServersConnected_t *p)
{
    rgl_log << "Server connected to Steam successfully.\n";
}

void Steam_manager::OnSteamServersDisconnected(SteamServersDisconnected_t *p)
{
    rgl_log << "Server got logged out of Steam.\n";
}
