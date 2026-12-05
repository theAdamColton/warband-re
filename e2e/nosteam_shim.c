/* Test-only Steam API stand-in for headless E2E runs (no Steam client).
 *
 * Preloaded by the E2E runner only; never part of libwbre.so. SteamAPI_Init
 * succeeds, callbacks are never delivered, and every interface getter returns
 * a dummy object whose every virtual method returns 0 (false / null / invalid
 * handle). The game then behaves as if Steam features are unavailable.
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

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

/* Optional E2E framebuffer capture: when WBRE_E2E_SHOT_REQ points to an existing
 * file containing a destination .ppm path, grab the OpenGL backbuffer right
 * before SDL_GL_SwapWindow and atomically write a top-down P6 PPM. */
EXPORT void SDL_GL_SwapWindow(void *window)
{
    static void (*real_swap)(void *) = 0;
    static void (*real_get_size)(void *, int *, int *) = 0;
    static void (*real_read_pixels)(int, int, int, int, unsigned int, unsigned int, void *) = 0;
    if (!real_swap)
    {
        real_swap = (void (*)(void *))dlsym(RTLD_NEXT, "SDL_GL_SwapWindow");
        real_get_size = (void (*)(void *, int *, int *))dlsym(RTLD_NEXT, "SDL_GL_GetDrawableSize");
        real_read_pixels = (void (*)(int, int, int, int, unsigned int, unsigned int, void *))dlsym(
            RTLD_DEFAULT, "glReadPixels");
    }
    const char *req_path = getenv("WBRE_E2E_SHOT_REQ");
    if (req_path && req_path[0] && access(req_path, F_OK) == 0 && real_read_pixels)
    {
        FILE *rf = fopen(req_path, "r");
        char out_path[512];
        out_path[0] = '\0';
        if (rf)
        {
            if (fgets(out_path, (int)sizeof(out_path), rf))
            {
                size_t n = strlen(out_path);
                while (n > 0 && (out_path[n - 1] == '\n' || out_path[n - 1] == '\r'))
                    out_path[--n] = '\0';
            }
            fclose(rf);
        }
        unlink(req_path);
        if (out_path[0])
        {
            int w = 640, h = 480;
            if (real_get_size)
                real_get_size(window, &w, &h);
            if (w > 0 && h > 0 && w <= 4096 && h <= 4096)
            {
                unsigned char *buf = (unsigned char *)malloc((size_t)w * (size_t)h * 3u);
                if (buf)
                {
                    real_read_pixels(0, 0, w, h, 0x1907u /*GL_RGB*/, 0x1401u /*GL_UNSIGNED_BYTE*/, buf);
                    char tmp_path[528];
                    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", out_path);
                    FILE *of = fopen(tmp_path, "wb");
                    if (of)
                    {
                        fprintf(of, "P6\n%d %d\n255\n", w, h);
                        for (int y = h - 1; y >= 0; --y)
                            fwrite(buf + (size_t)y * (size_t)w * 3u, 1, (size_t)w * 3u, of);
                        fclose(of);
                        rename(tmp_path, out_path);
                    }
                    free(buf);
                }
            }
        }
    }
    if (real_swap)
        real_swap(window);
}
