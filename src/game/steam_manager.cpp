// Steam_manager: callback stubs for the Steamworks interface.

#include "../../include/callback.h"
#include "../rgl/rgl_io.h"

struct GSClientApprove_t
{
    uint64_t m_unUniqueGameServer;
    uint64_t m_ulUserID;
};

struct GSClientDeny_t
{
    uint8_t m_data[140];
};

struct GSClientKick_t
{
    uint8_t m_data[12];
};

struct GSPolicyResponse_t
{
};

struct SteamServersConnected_t
{
};

struct SteamServersDisconnected_t
{
    uint32_t m_eExitReason;
};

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

template void CCallback<Steam_manager, GSClientApprove_t, true>::Run(void *);
template void CCallback<Steam_manager, GSClientApprove_t, true>::Run(void *, bool, unsigned long long);
template size_t CCallback<Steam_manager, GSClientApprove_t, true>::GetCallbackSizeBytes();
template void CCallback<Steam_manager, GSClientDeny_t, true>::Run(void *);
template void CCallback<Steam_manager, GSClientDeny_t, true>::Run(void *, bool, unsigned long long);
template size_t CCallback<Steam_manager, GSClientDeny_t, true>::GetCallbackSizeBytes();
template void CCallback<Steam_manager, GSClientKick_t, true>::Run(void *);
template void CCallback<Steam_manager, GSClientKick_t, true>::Run(void *, bool, unsigned long long);
template size_t CCallback<Steam_manager, GSClientKick_t, true>::GetCallbackSizeBytes();
template void CCallback<Steam_manager, GSPolicyResponse_t, true>::Run(void *);
template void CCallback<Steam_manager, GSPolicyResponse_t, true>::Run(void *, bool, unsigned long long);
template size_t CCallback<Steam_manager, GSPolicyResponse_t, true>::GetCallbackSizeBytes();
template void CCallback<Steam_manager, SteamServersConnected_t, true>::Run(void *);
template void CCallback<Steam_manager, SteamServersConnected_t, true>::Run(void *, bool, unsigned long long);
template size_t CCallback<Steam_manager, SteamServersConnected_t, true>::GetCallbackSizeBytes();
template void CCallback<Steam_manager, SteamServersDisconnected_t, true>::Run(void *);
template void CCallback<Steam_manager, SteamServersDisconnected_t, true>::Run(void *, bool,
                                                                              unsigned long long);
template size_t CCallback<Steam_manager, SteamServersDisconnected_t, true>::GetCallbackSizeBytes();
