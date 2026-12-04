// Steam_manager: Steamworks game-server callback handler.

#ifndef WBRE_STEAM_MANAGER_H
#define WBRE_STEAM_MANAGER_H

#include <cstdint>

#include "callback.h"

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
    uint64_t m_unUniqueGameServer;
    uint8_t m_data[4];
} __attribute__((packed));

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
    CCallback<Steam_manager, SteamServersConnected_t, true> cb_connected;
    CCallback<Steam_manager, SteamServersDisconnected_t, true> cb_disconnected;
    CCallback<Steam_manager, GSPolicyResponse_t, true> cb_policy;
    CCallback<Steam_manager, GSClientApprove_t, true> cb_approve;
    CCallback<Steam_manager, GSClientDeny_t, true> cb_deny;
    CCallback<Steam_manager, GSClientKick_t, true> cb_kick;

    inline ~Steam_manager() {}

    void OnGSClientApprove(GSClientApprove_t *p);
    void OnGSClientDeny(GSClientDeny_t *p);
    void OnGSClientKick(GSClientKick_t *p);
    void OnPolicyResponse(GSPolicyResponse_t *p);
    void OnSteamServersConnected(SteamServersConnected_t *p);
    void OnSteamServersDisconnected(SteamServersDisconnected_t *p);
};

#endif
