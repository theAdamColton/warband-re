/* Test-only Steam API stand-in for headless E2E runs (no Steam client).
 *
 * Preloaded by the E2E runner only; never part of libwbre.so. SteamAPI_Init
 * succeeds, callbacks are never delivered, and every interface getter returns
 * a dummy object whose every virtual method returns 0 (false / null / invalid
 * handle). The game then behaves as if Steam features are unavailable.
 */
#include <stdint.h>

/* Every interface getter returns one dummy object whose vtable slots all
   return 0. The largest Steam interfaces of this SDK era have well under
   100 virtual methods; 256 is deliberate headroom. Don't shrink it. */
#define NSLOTS 256

static uint64_t ret_zero(void)
{
    return 0;
}

static void *vtable[NSLOTS];
static struct
{
    void **vptr;
    char pad[256];
} dummy;

__attribute__((constructor)) static void init(void)
{
    for (int i = 0; i < NSLOTS; i++)
        vtable[i] = (void *)ret_zero;
    dummy.vptr = vtable;
}

#define EXPORT __attribute__((visibility("default")))

EXPORT int SteamAPI_RestartAppIfNecessary(uint32_t app)
{
    (void)app;
    return 0;
}
EXPORT int SteamAPI_Init(void)
{
    return 1;
}
EXPORT int SteamAPI_IsSteamRunning(void)
{
    return 1;
}
EXPORT void SteamAPI_Shutdown(void) {}
EXPORT void SteamAPI_RunCallbacks(void) {}
EXPORT void SteamAPI_RegisterCallback(void *cb, int id)
{
    (void)cb;
    (void)id;
}
EXPORT void SteamAPI_UnregisterCallback(void *cb)
{
    (void)cb;
}
EXPORT int SteamGameServer_Init(uint32_t ip, uint16_t a, uint16_t b, uint16_t c, int mode, const char *ver)
{
    (void)ip, (void)a, (void)b, (void)c, (void)mode, (void)ver;
    return 0;
}
EXPORT void SteamGameServer_Shutdown(void) {}
EXPORT void SteamGameServer_RunCallbacks(void) {}
EXPORT void *SteamClient(void)
{
    return &dummy;
}
EXPORT void *SteamUser(void)
{
    return &dummy;
}
EXPORT void *SteamUserStats(void)
{
    return &dummy;
}
EXPORT void *SteamUtils(void)
{
    return &dummy;
}
/* Null on purpose: SteamGameServer_Init() returns 0 (no game server), and
   null is what the real API returns then, so the game takes its normal
   no-server path instead of calling into a fake server object. */
EXPORT void *SteamGameServer(void)
{
    return 0;
}
