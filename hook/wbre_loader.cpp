// libwbre.so loader: patches each table entry's original entry point with a
// jump to a counting trampoline that continues into our replacement.
//
// Runs as a constructor of the preloaded library, before the executable's own
// initialisers, while the process is single-threaded. Controls (read once):
//   WBRE_ENABLE=a,b   only these entries (hex address, lo-hi range, or symbol)
//   WBRE_DISABLE=a,b  never these entries (applied after WBRE_ENABLE)
//   WBRE_HITS=path    write "addr hits symbol" per patched entry at exit/SIGTERM
//   WBRE_CRASH=path   also write the crash report there (always on stderr)
//   WBRE_QUIET=1      no startup summary on stderr
#include "wbre_table.h"

#include <dlfcn.h>
#include <execinfo.h>
#include <fcntl.h>
#include <link.h>
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>

#ifndef MAP_FIXED_NOREPLACE
#define MAP_FIXED_NOREPLACE 0x100000
#endif

extern "C"
{
    void *wbre_orig_operation_run = 0;
}

namespace
{

const unsigned long PAGE = 4096;
const unsigned int TRAMP = 32; // bytes per trampoline slot

unsigned char *g_code; // trampolines (R-X after setup)
uint64_t *g_hits;      // one counter per table entry (RW)
size_t g_region_size;
// Static, not heap: read from the crash/term handlers (async-signal-safe).
// 16384 covers every function in the binary (~14K units), so the cap is never hit.
bool g_patched[16384];
const char *g_hits_path;
const char *g_crash_path;
struct sigaction g_prev[65];

// ------------------------------------------------------- async-safe output
struct Out
{
    char buf[512];
    size_t n;
    Out() : n(0) {}
    Out &s(const char *p)
    {
        while (p && *p && n < sizeof buf)
            buf[n++] = *p++;
        return *this;
    }
    Out &hex(unsigned long v)
    {
        char t[19];
        int i = 18;
        t[i] = 0;
        do
        {
            t[--i] = "0123456789abcdef"[v & 15];
            v >>= 4;
        } while (v);
        t[--i] = 'x';
        t[--i] = '0';
        return s(t + i);
    }
    Out &dec(unsigned long v)
    {
        char t[21];
        int i = 20;
        t[i] = 0;
        do
        {
            t[--i] = static_cast<char>('0' + v % 10);
            v /= 10;
        } while (v);
        return s(t + i);
    }
    void to(int fd)
    {
        size_t off = 0;
        while (off < n)
        {
            ssize_t w = write(fd, buf + off, n - off);
            if (w <= 0)
                break;
            off += static_cast<size_t>(w);
        }
        n = 0;
    }
};

__attribute__((noreturn)) void die(const char *msg, unsigned long v = 0)
{
    Out().s("[wbre] fatal: ").s(msg).s(" ").hex(v).s("\n").to(2);
    _exit(97);
}

// ----------------------------------------------------------- env controls
bool matches_item(const wbre_hook &h, const char *item, size_t len)
{
    char tmp[256];
    if (len == 0 || len >= sizeof tmp)
        return false;
    memcpy(tmp, item, len);
    tmp[len] = 0;
    if (strcmp(tmp, h.symbol) == 0 || strcmp(tmp, h.name) == 0)
        return true;
    if (tmp[0] != '0' || (tmp[1] != 'x' && tmp[1] != 'X'))
        return false;
    char *end;
    unsigned long lo = strtoul(tmp, &end, 16);
    unsigned long hi = lo;
    if (*end == '-')
        hi = strtoul(end + 1, &end, 16);
    return *end == 0 && lo <= h.addr && h.addr <= hi;
}

bool in_list(const wbre_hook &h, const char *list)
{
    while (list && *list)
    {
        const char *comma = strchr(list, ',');
        size_t len = comma ? static_cast<size_t>(comma - list) : strlen(list);
        if (matches_item(h, list, len))
            return true;
        list = comma ? comma + 1 : 0;
    }
    return false;
}

// ------------------------------------------------------------ trampolines
int main_range(struct dl_phdr_info *info, size_t, void *data)
{
    unsigned long *r = static_cast<unsigned long *>(data);
    for (int i = 0; i < info->dlpi_phnum; i++)
    {
        const ElfW(Phdr) &p = info->dlpi_phdr[i];
        if (p.p_type != PT_LOAD)
            continue;
        unsigned long a = info->dlpi_addr + p.p_vaddr;
        if (a < r[0])
            r[0] = a;
        if (a + p.p_memsz > r[1])
            r[1] = a + p.p_memsz;
    }
    return 1; // first entry is the main program
}

void *map_at(unsigned long hint, size_t size)
{
    void *p = mmap(reinterpret_cast<void *>(hint), size, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (p == MAP_FAILED)
        return 0;
    if (reinterpret_cast<unsigned long>(p) != hint) // old kernel: flag ignored, hint not honoured
    {
        munmap(p, size);
        return 0;
    }
    return p;
}

// Reserve trampolines + counters within rel32 reach of the executable:
// below it first (never collides with the brk heap), else 1 GB above it.
void alloc_region(unsigned int n)
{
    unsigned long r[2] = {~0UL, 0};
    dl_iterate_phdr(main_range, r);
    size_t code = (n * TRAMP + PAGE - 1) / PAGE * PAGE;
    size_t cnt = (n * sizeof(uint64_t) + PAGE - 1) / PAGE * PAGE;
    g_region_size = code + cnt;
    void *p = 0;
    for (unsigned long a = (r[0] - g_region_size) & ~(PAGE - 1); !p && a >= 0x10000 && a < r[0]; a -= 0x10000)
        p = map_at(a, g_region_size);
    for (unsigned long a = (r[1] + (1UL << 30)) & ~(PAGE - 1); !p && a < r[1] + (3UL << 29); a += 1UL << 24)
        p = map_at(a, g_region_size);
    // Last resort: anywhere. Usually out of rel32 reach, so only functions of
    // >= 14 bytes can use the absolute jump; patch_entry dies on shorter ones.
    if (!p)
        p = mmap(0, g_region_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED)
        die("cannot map trampoline region");
    g_code = static_cast<unsigned char *>(p);
    g_hits = reinterpret_cast<uint64_t *>(g_code + code);
    memset(g_code, 0xcc, code);
}

bool rel32_ok(unsigned long from_end, unsigned long to)
{
    long d = static_cast<long>(to - from_end);
    return d == static_cast<int32_t>(d);
}

void put32(unsigned char *p, int32_t v)
{
    memcpy(p, &v, 4);
}

// lock inc qword [rip+counter] ; jmp qword [rip+0] ; .quad fn
void write_trampoline(unsigned int i, void *fn)
{
    unsigned char *t = g_code + i * TRAMP;
    unsigned long counter = reinterpret_cast<unsigned long>(&g_hits[i]);
    static const unsigned char inc[4] = {0xf0, 0x48, 0xff, 0x05};
    memcpy(t, inc, 4);
    put32(t + 4, static_cast<int32_t>(counter - reinterpret_cast<unsigned long>(t + 8)));
    static const unsigned char jmp[6] = {0xff, 0x25, 0, 0, 0, 0};
    memcpy(t + 8, jmp, 6);
    memcpy(t + 14, static_cast<const void *>(&fn), 8);
}

void patch_entry(const wbre_hook &h, unsigned int i)
{
    if (!g_code)
        die("patch before trampoline allocation at", h.addr);
    unsigned long tramp = reinterpret_cast<unsigned long>(g_code + i * TRAMP);
    unsigned char code[14];
    size_t len;
    if (rel32_ok(h.addr + 5, tramp))
    {
        code[0] = 0xe9;
        put32(code + 1, static_cast<int32_t>(tramp - (h.addr + 5)));
        len = 5;
    }
    else if (h.size >= 14)
    {
        static const unsigned char jmp[6] = {0xff, 0x25, 0, 0, 0, 0};
        memcpy(code, jmp, 6);
        memcpy(code + 6, &tramp, 8);
        len = 14;
    }
    else
    {
        die("trampoline out of reach for short function at", h.addr);
        return;
    }
    unsigned long lo = h.addr & ~(PAGE - 1);
    unsigned long hi = (h.addr + len + PAGE - 1) & ~(PAGE - 1);
    void *page = reinterpret_cast<void *>(lo);
    if (mprotect(page, hi - lo, PROT_READ | PROT_WRITE | PROT_EXEC) != 0)
        die("mprotect RWX failed at", h.addr);
    memcpy(reinterpret_cast<void *>(h.addr), code, len);
    if (mprotect(page, hi - lo, PROT_READ | PROT_EXEC) != 0)
        die("mprotect RX failed at", h.addr);
}

// Overwrite our copy of an unhooked function with `jmp *[rip]; .quad original`.
void patch_forward(const wbre_forward &f)
{
    unsigned char code[14] = {0xff, 0x25, 0, 0, 0, 0};
    memcpy(code + 6, &f.addr, 8);
    unsigned long at = reinterpret_cast<unsigned long>(f.fn);
    unsigned long lo = at & ~(PAGE - 1);
    unsigned long hi = (at + sizeof code + PAGE - 1) & ~(PAGE - 1);
    if (mprotect(reinterpret_cast<void *>(lo), hi - lo, PROT_READ | PROT_WRITE | PROT_EXEC) != 0)
        die("mprotect RWX failed for forward at", at);
    memcpy(reinterpret_cast<void *>(at), code, sizeof code);
    if (mprotect(reinterpret_cast<void *>(lo), hi - lo, PROT_READ | PROT_EXEC) != 0)
        die("mprotect RX failed for forward at", at);
}

// -------------------------------------------------------------- reporting
void dump_hits()
{
    if (!g_hits_path)
        return;
    int fd = open(g_hits_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0)
        return;
    for (unsigned int i = 0; i < wbre_hook_count; i++)
        if (g_patched[i])
            Out().hex(wbre_hooks[i].addr).s(" ").dec(g_hits[i]).s(" ").s(wbre_hooks[i].symbol).s("\n").to(fd);
    close(fd);
}

// Replacement whose code contains pc (sizes come from the src objects).
// Our symbols are local (version script), so dladdr can't name them.
const wbre_hook *owner_of(unsigned long pc)
{
    const wbre_hook *best = 0;
    for (unsigned int i = 0; i < wbre_hook_count; i++)
    {
        unsigned long f = reinterpret_cast<unsigned long>(wbre_hooks[i].fn);
        if (f <= pc && pc < f + wbre_hooks[i].fn_size)
            best = &wbre_hooks[i];
    }
    return best;
}

Dl_info g_self;

void describe(Out &o, unsigned long pc, const wbre_hook **culprit)
{
    unsigned long code = reinterpret_cast<unsigned long>(g_code);
    if (g_code && pc >= code && pc < code + g_region_size)
    {
        o.s(" [wbre trampoline #").dec((pc - code) / TRAMP).s("]");
        return;
    }
    Dl_info di;
    if (!dladdr(reinterpret_cast<void *>(pc), &di))
    {
        o.s(" ?");
        return;
    }
    if (di.dli_fbase == g_self.dli_fbase)
    {
        const wbre_hook *h = owner_of(pc);
        o.s(" [libwbre] ");
        if (!h)
            o.s("(loader)");
        else
        {
            o.s(h->name).s(" replacement +").hex(pc - reinterpret_cast<unsigned long>(h->fn));
            if (!*culprit)
                *culprit = h;
        }
        return;
    }
    o.s(" ").s(di.dli_fname ? strrchr(di.dli_fname, '/') ? strrchr(di.dli_fname, '/') + 1 : di.dli_fname
                            : "?");
    if (di.dli_sname)
        o.s(" ").s(di.dli_sname).s("+").hex(pc - reinterpret_cast<unsigned long>(di.dli_saddr));
}

void crash_handler(int sig, siginfo_t *si, void *uc_)
{
    int fd = g_crash_path ? open(g_crash_path, O_WRONLY | O_CREAT | O_TRUNC, 0644) : -1;
    ucontext_t *uc = static_cast<ucontext_t *>(uc_);
    unsigned long pc = static_cast<unsigned long>(uc->uc_mcontext.gregs[REG_RIP]);
    const wbre_hook *culprit = 0;
    void *frames[64];
    int n = backtrace(frames, 64);
    char lines[64][512];
    size_t lens[64];
    int count = 0;
    {
        Out f;
        f.s("  pc ").hex(pc);
        describe(f, pc, &culprit);
        memcpy(lines[count], f.buf, f.n);
        lens[count++] = f.n;
    }
    for (int i = 0; i < n && count < 64; i++)
    {
        Out f;
        unsigned long a = reinterpret_cast<unsigned long>(frames[i]);
        f.s("  #").dec(static_cast<unsigned long>(i)).s(" ").hex(a);
        describe(f, i ? a - 1 : a, &culprit); // return address -> call site
        memcpy(lines[count], f.buf, f.n);
        lens[count++] = f.n;
    }
    for (int k = 0; k < 2; k++)
    {
        int out = k ? fd : 2;
        if (out < 0)
            continue;
        Out head;
        head.s("[wbre] crash: signal ").dec(static_cast<unsigned long>(sig)).s(" at pc ").hex(pc);
        if (sig == SIGSEGV || sig == SIGBUS)
            head.s(" addr ").hex(reinterpret_cast<unsigned long>(si->si_addr));
        head.s("\n").to(out);
    }
    for (int i = 0; i < count; i++)
    {
        for (int k = 0; k < 2; k++)
        {
            int out = k ? fd : 2;
            if (out < 0)
                continue;
            Out l;
            memcpy(l.buf, lines[i], lens[i]);
            l.n = lens[i];
            l.s("\n").to(out);
        }
    }
    for (int k = 0; k < 2; k++)
    {
        int out = k ? fd : 2;
        if (out < 0)
            continue;
        Out a;
        a.s("[wbre] attribution: ").s(culprit ? culprit->name : "none (no replaced function on the stack)");
        if (culprit)
            a.s(" @ ").hex(culprit->addr);
        a.s("\n").to(out);
    }
    if (fd >= 0)
        close(fd);
    dump_hits();
    // Chain: restore the previous disposition. A synchronous fault re-faults
    // on return and reaches it with full siginfo; anything else is re-raised.
    sigaction(sig, &g_prev[sig], 0);
    if (si->si_code > 0 && sig != SIGABRT)
        return;
    raise(sig);
}

void term_handler(int sig, siginfo_t *si, void *uc)
{
    dump_hits();
    struct sigaction &p = g_prev[sig];
    if (p.sa_flags & SA_SIGINFO)
    {
        if (p.sa_sigaction)
            p.sa_sigaction(sig, si, uc);
        return;
    }
    if (p.sa_handler == SIG_IGN)
        return;
    if (p.sa_handler != SIG_DFL)
    {
        p.sa_handler(sig);
        return;
    }
    signal(sig, SIG_DFL);
    raise(sig);
}

void install(int sig, void (*fn)(int, siginfo_t *, void *))
{
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = fn;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigemptyset(&sa.sa_mask);
    sigaction(sig, &sa, &g_prev[sig]);
}

void at_exit()
{
    dump_hits();
}

char g_altstack[65536];

void anchor() {}

__attribute__((constructor)) void wbre_init()
{
    if (wbre_hook_count > sizeof g_patched)
        die("table too large", wbre_hook_count);
    dladdr(reinterpret_cast<void *>(&anchor), &g_self);
    const char *enable = getenv("WBRE_ENABLE");
    const char *disable = getenv("WBRE_DISABLE");
    g_hits_path = getenv("WBRE_HITS");
    g_crash_path = getenv("WBRE_CRASH");

    // Preloaded into some other process (a wrapper shell, a helper the game
    // spawns): stay inert rather than touch addresses that aren't the game's.
    unsigned long r[2] = {~0UL, 0};
    dl_iterate_phdr(main_range, r);
    for (unsigned int i = 0; i < wbre_hook_count; i++)
        if (wbre_hooks[i].addr < r[0] || wbre_hooks[i].addr + wbre_hooks[i].size > r[1])
            return;

    unsigned int patched = 0;
    if (wbre_hook_count)
        alloc_region(wbre_hook_count + 2); // +2 slots (64B) for Operation::run original-prologue trampoline
    for (unsigned int i = 0; i < wbre_hook_count; i++)
    {
        const wbre_hook &h = wbre_hooks[i];
        if ((enable && !in_list(h, enable)) || (disable && in_list(h, disable)))
            continue;
        size_t n = h.size < 16 ? h.size : 16;
        if (memcmp(reinterpret_cast<void *>(h.addr), h.expect, n) != 0)
            die("original bytes differ (wrong binary?) at", h.addr);
        if (strcmp(h.symbol, "_ZN9Operation3runEPxRKiRi") == 0 && h.size >= 20)
        {
            // First 20 bytes of Operation::run (push rbp .. sub rsp, 0x108d8) are position-independent.
            unsigned char *orig = g_code + wbre_hook_count * TRAMP;
            memcpy(orig, reinterpret_cast<const void *>(h.addr), 20);
            static const unsigned char jmp[6] = {0xff, 0x25, 0, 0, 0, 0};
            unsigned long cont = h.addr + 20;
            memcpy(orig + 20, jmp, 6);
            memcpy(orig + 26, &cont, 8);
            wbre_orig_operation_run = orig;
        }
        write_trampoline(i, h.fn);
        g_patched[i] = true;
        patched++;
    }
    if (g_code)
    {
        size_t code = ((wbre_hook_count + 2) * TRAMP + PAGE - 1) / PAGE * PAGE;
        if (mprotect(g_code, code, PROT_READ | PROT_EXEC) != 0)
            die("mprotect trampolines failed");
    }
    for (unsigned int i = 0; i < wbre_hook_count; i++)
        if (g_patched[i])
            patch_entry(wbre_hooks[i], i);
    if (!getenv("WBRE_NOFORWARD"))
        for (unsigned int i = 0; i < wbre_forward_count; i++)
            patch_forward(wbre_forwards[i]);

    void *warm[2];
    backtrace(warm, 2); // loads libgcc_s now, not inside the signal handler
    stack_t ss;
    ss.ss_sp = g_altstack;
    ss.ss_size = sizeof g_altstack;
    ss.ss_flags = 0;
    sigaltstack(&ss, 0);
    install(SIGSEGV, crash_handler);
    install(SIGBUS, crash_handler);
    install(SIGILL, crash_handler);
    install(SIGFPE, crash_handler);
    install(SIGABRT, crash_handler);
    install(SIGTERM, term_handler);
    atexit(at_exit);
    if (!getenv("WBRE_QUIET"))
        Out()
            .s("[wbre] patched ")
            .dec(patched)
            .s("/")
            .dec(wbre_hook_count)
            .s(" functions, trampolines at ")
            .hex(reinterpret_cast<unsigned long>(g_code))
            .s("\n")
            .to(2);
}

} // namespace
