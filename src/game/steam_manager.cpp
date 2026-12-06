// Steam_manager: callback stubs for the Steamworks interface.

#include "../../include/steam_manager.h"

#include "../../include/multiplayer_data.h"
#include "../rgl/rgl_gl_common.h"
#include "../rgl/rgl_io.h"

#include <vector>

class ISteamGameServer
{
  public:
    virtual ~ISteamGameServer() {}
    virtual void f0() = 0;
    virtual void f1() = 0;
    virtual void f2() = 0;
    virtual void f3() = 0;
    virtual void f4() = 0;
    virtual void f5() = 0;
    virtual void f6() = 0;
    virtual bool BIsSecure() = 0;
};
extern "C" ISteamGameServer *SteamGameServer();

Steam_manager steam_manager;

Steam_manager::Steam_manager()
    : cb_connected(this, &Steam_manager::OnSteamServersConnected, SteamServersConnected_t::k_iCallback),
      cb_disconnected(this, &Steam_manager::OnSteamServersDisconnected,
                      SteamServersDisconnected_t::k_iCallback),
      cb_policy(this, &Steam_manager::OnPolicyResponse, GSPolicyResponse_t::k_iCallback),
      cb_approve(this, &Steam_manager::OnGSClientApprove, GSClientApprove_t::k_iCallback),
      cb_deny(this, &Steam_manager::OnGSClientDeny, GSClientDeny_t::k_iCallback),
      cb_kick(this, &Steam_manager::OnGSClientKick, GSClientKick_t::k_iCallback)
{
}

class Network_manager
{
  public:
    char pad_0[0x60];
    rglCritical_section crit_;
};
extern Network_manager network_manager;

std::vector<int> steam_kicked_clients;

void Steam_manager::OnGSClientApprove(GSClientApprove_t *p) {}

// WBRE_EQUIV _ZN13Steam_manager14OnGSClientDenyEP14GSClientDeny_t: fails gate --seed 0x9e3779b97f4a7c15 (run #68): call #1 differs: target=_ZNSt6vectorIiSaIiEE19_M_emplace_back_auxIJRKiEEEvDpOT_(argument differs); was EQUIV: register allocation, frame layout (push rbx vs sub rsp), loop counter base (1-based vs 0-based), dead-code begin-pointer advance in target, and exception handling codegen differ; semantics identical
void Steam_manager::OnGSClientDeny(GSClientDeny_t *p)
{
    int matched = 0;
    char past = 0;
    char *base = (char *)&multiplayer_data;
    int i = 0;
    for (;;)
    {
        if (*(int *)(base + 0x158) == 2 && *(uint64_t *)(base + 0xfd10) == p->m_unUniqueGameServer)
        {
            if (past)
                matched = i;
            if (p->m_eDenyReason != 0xe)
            {
                network_manager.crit_.enter(true);
                if (steam_kicked_clients.empty())
                    steam_kicked_clients.push_back(matched);
                else
                    steam_kicked_clients[0] = matched;
                network_manager.crit_.leave(true);
            }
            return;
        }
        past = 1;
        i++;
        base += 0x103c8;
        if (i == 250)
            return;
    }
}

void Steam_manager::OnPolicyResponse(GSPolicyResponse_t *p)
{
    if (SteamGameServer()->BIsSecure())
        rgl_log << "Server is VAC Secure.\n";
    else
        rgl_log << "Server is not VAC Secure, disabling anti-cheat and disconnecting from Steam.\n";
}

void Steam_manager::OnSteamServersConnected(SteamServersConnected_t *p)
{
    rgl_log << "Server connected to Steam successfully.\n";
}

void Steam_manager::OnSteamServersDisconnected(SteamServersDisconnected_t *p)
{
    rgl_log << "Server got logged out of Steam.\n";
}

// WBRE_EQUIV _ZN13Steam_manager14OnGSClientKickEP14GSClientKick_t: fails gate --seed 0x9e3779b97f4a7c15 (run #68): call #1 differs: target=_ZNSt6vectorIiSaIiEE19_M_emplace_back_auxIJRKiEEEvDpOT_(argument differs); was EQUIV: register allocation (rbx vs rdi for p->m_unUniqueGameServer), branch polarity (jne vs je on past flag), and frame layout (push rbx vs sub rsp) differ; semantics identical
void Steam_manager::OnGSClientKick(GSClientKick_t *p)
{
    int matched = 0;
    char past = 0;
    char *base = (char *)&multiplayer_data;
    int i = 0;
    for (;;)
    {
        if (*(int *)(base + 0x158) == 2 && *(uint64_t *)(base + 0xfd10) == p->m_unUniqueGameServer)
        {
            if (past)
                matched = i;
            network_manager.crit_.enter(true);
            steam_kicked_clients.push_back(matched);
            network_manager.crit_.leave(true);
            return;
        }
        past = 1;
        base += 0x103c8;
        i++;
        if (i == 250)
            return;
    }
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
