// Steam_manager: Steamworks game-server callback handler.

#ifndef WBRE_STEAM_MANAGER_H
#define WBRE_STEAM_MANAGER_H

#include <cstdint>

#include "callback.h"

struct GSClientApprove_t
{
    enum
    {
        k_iCallback = 0xc9
    };

    uint64_t m_unUniqueGameServer;
    uint64_t m_ulUserID;
};

struct GSClientDeny_t
{
    enum
    {
        k_iCallback = 0xca
    };

    uint64_t m_unUniqueGameServer; // 0
    uint32_t m_eDenyReason;        // 8
    char pad_0c[140 - 0x0c];       // 12
} __attribute__((packed));

struct GSClientKick_t
{
    enum
    {
        k_iCallback = 0xcb
    };

    uint64_t m_unUniqueGameServer;
    uint8_t m_data[4];
} __attribute__((packed));

struct GSPolicyResponse_t
{
    enum
    {
        k_iCallback = 0x73
    };
};

struct SteamServersConnected_t
{
    enum
    {
        k_iCallback = 0x65
    };
};

struct SteamServersDisconnected_t
{
    enum
    {
        k_iCallback = 0x67
    };

    uint32_t m_eExitReason;
};

class Steam_manager
{
  public:
    Steam_manager();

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
