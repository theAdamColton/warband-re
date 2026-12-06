// rgl_sv_error: the binary's server-error reporter. The exported symbol is
// the variadic `rgl_sv_error(char const*, ...)`, but the body consumes two
// named GP parameters (its va_list's gp_offset is 16): the object arrives in
// the format-string register and the real format arrives as the first
// variadic argument. The body re-initialises the Agent slot living at the
// address of the first argument, formats the message into a stack buffer,
// prints it to stdout twice, and terminates the process.

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <new>

#include "../../include/agent.h"
#include "../../include/rgl_window_manager.h"

// Vtables owned by the binary (exported weak); the vptr values written into
// the object below.
extern char _ZTV5Agent[];
extern char _ZTV21MyAgentPointCollector[];

// WBRE_EQUIV _Z12rgl_sv_errorPKcz: same writes/calls/final memory, but the target keeps exception landing pads (partial-destructor cleanup + Agent::~Agent + _Unwind_Resume) and uses different register allocation/scheduling (va_list built early, msg in r12 not rbp)
void rgl_sv_error(const char *fmt, ...)
{
    // The object being re-initialised (the "format" register) and the real
    // format string (the first variadic argument, read through the va_list;
    // the va_arg also leaves gp_offset at 16, exactly as the target's).
    char *a = const_cast<char *>(fmt);
    va_list ap;
    va_start(ap, fmt);
    const char *msg = va_arg(ap, const char *);
    // rgl_cur_msec[2]: the value every timer field below is seeded with.
    const unsigned long now = rgl_cur_msec[2];

#define ST_I(off, v) *(int *)(a + (off)) = (v)
#define ST_Q(off, v) *(unsigned long *)(a + (off)) = (unsigned long)(v)
#define ST_B(off, v) *(unsigned char *)(a + (off)) = (unsigned char)(v)
#define ST_F(off, v) *(float *)(a + (off)) = (v)

    ST_Q(0x00, _ZTV5Agent + 0x10); // vptr
    ST_Q(0x108, 0);                // field_108 buffer
    ST_Q(0x110, 0);
    ST_Q(0x118, 0);
    ST_I(0x140, 2); // integrate_timer_type
    ST_Q(0x148, now);
    ST_Q(0x158, 0); // offer_agents
    ST_Q(0x160, 0);
    ST_Q(0x168, 0);
    ST_Q(0x170, 0); // offer_expiry
    ST_Q(0x178, 0);
    ST_Q(0x180, 0);
    ST_Q(0x190, 0); // relation_agents
    ST_Q(0x198, 0);
    ST_Q(0x1a0, 0);
    ST_Q(0x1a8, 0); // relations
    ST_Q(0x1b0, 0);
    ST_Q(0x1b8, 0);
    ST_I(0x1c0, 2); // item_use_timer_type
    ST_Q(0x1c8, now);
    ST_I(0x1d0, -1);  // attack_dir
    ST_I(0x270, 2);   // defend_timer_type
    ST_Q(0x278, now); //
    ST_I(0x280, 2);   // attack_timer_type
    ST_Q(0x288, now); //
    ST_I(0x290, 2);
    ST_Q(0x298, now);
    ST_I(0x2b0, 2);
    ST_Q(0x2b8, now);
    ST_I(0x310, 2); // sprint_timer_type
    ST_Q(0x318, now);
    ST_Q(0x3a0, a + 0x3b0); // contact_collector_1 inline buffer
    ST_I(0x320, 2);
    ST_Q(0x328, now);
    ST_I(0x330, 2); // stun_timer_type
    ST_Q(0x5d0, a + 0x5e0);
    ST_Q(0x338, now); // stun_msec
    ST_I(0x340, 2);
    ST_Q(0x348, now);
    ST_I(0x350, 2);
    ST_Q(0x358, now);
    ST_I(0x398, 0x7f7fffee); // contact_collector_1
    ST_I(0x3a8, 0);          // m_allocated
    ST_I(0x3ac, (int)0x80000008);
    ST_Q(0x390, _ZTV21MyAgentPointCollector + 0x10);
    ST_B(0x5b0, 0);
    ST_B(0x5b1, 0);
    ST_Q(0x5b8, 0);
    ST_I(0x5c8, 0x7f7fffee); // contact_collector_2
    ST_I(0x5d8, 0);          // m_allocated
    ST_I(0x5dc, (int)0x80000008);
    ST_Q(0x5c0, _ZTV21MyAgentPointCollector + 0x10);
    ST_B(0x7e0, 0);
    ST_B(0x7e1, 0);
    ST_Q(0x7e8, 0);
    ST_I(0x990, 2); // timer_type
    ST_Q(0x998, now);
    ST_I(0xaa0, 2);
    ST_Q(0xaa8, now);
    ST_I(0xab0, 2);
    ST_Q(0xab8, now);
    ST_I(0xaf8, 2);
    ST_Q(0xb00, now);
    ST_I(0xb08, 2);
    ST_Q(0xb10, now);
    ST_I(0xb20, 2);
    ST_Q(0xb28, now);
    ST_I(0xb30, 2);
    ST_Q(0xb38, now);
    // Zero the leading qword of each AI path point from path_points[1]
    // through the end of the path array.
    for (char *p = a + 0x2b68; p != a + 0x8b68; p += 0x18)
        *(unsigned long *)p = 0;
    ST_I(0x8ba8, 2); // field_8ba8 timer
    ST_Q(0x8bb0, now);
    ST_I(0x8bb8, 2);
    ST_Q(0x8bc0, now);

    // Reset the control-stream deque (the member at 0x8c08): initialise a
    // temporary, zero the member and re-initialise it in place, swap the two
    // field by field, then destroy the temporary — the member keeps the
    // temporary's original fresh map and the member's previous storage is
    // abandoned.
    std::deque<Control_stream_element> tmp;
    std::deque<Control_stream_element> &cs =
        *reinterpret_cast<std::deque<Control_stream_element> *>(a + 0x8c08);
    unsigned long *tmp_fields = reinterpret_cast<unsigned long *>(&tmp);
    unsigned long *cs_fields = reinterpret_cast<unsigned long *>(&cs);
    for (int i = 0; i < 10; i++)
        cs_fields[i] = 0;
    new (&cs) std::deque<Control_stream_element>();
    for (int i = 0; i < 10; i++)
    {
        unsigned long t = tmp_fields[i];
        tmp_fields[i] = cs_fields[i];
        cs_fields[i] = t;
    }
    tmp.~deque();

    // Clear the nearby-agent cache entries' occluder (blocker) and flag
    // (field_10), and the entry count.
    for (int i = 0; i < 16; i++)
    {
        ST_Q(0x8cb0 + i * 0x38, 0);
        ST_B(0x8c90 + i * 0x38, 0);
    }
    ST_I(0x9000, 0); // num_ai_cache

    ST_F(0x9160, 1.0f); // last_blow.burst_dir
    ST_I(0x9164, 0);
    ST_I(0x9168, 0);
    ST_F(0x8b74, 0.0f); // formation_file
    ST_F(0x8b78, 0.0f); // formation_rank
    ST_I(0x9080, 2);    // input timer type
    ST_Q(0x9088, now);
    ST_Q(0x9170, *(unsigned long *)(a + 0x9160)); // last_blow.dir = burst_dir
    ST_Q(0x9178, *(unsigned long *)(a + 0x9168));
    ST_I(0x90a8, 2);
    ST_Q(0x90b0, now);
    ST_I(0x9110, 2); // client_timer_type
    ST_Q(0x9118, now);
    ST_I(0x9148, 0); // last_blow
    ST_I(0x914c, -1);
    ST_I(0x9150, 0);
    ST_I(0x9154, 0);
    ST_I(0x9158, 0);
    ST_I(0x9180, 0);
    ST_I(0x9188, 0);
    ST_I(0x9194, 0);
    ST_I(0x9198, -1);
    ST_Q(0x91a0, 0);
    ST_I(0x918c, 0);
    ST_I(0x9190, 0);
    ST_B(0x91a8, 0); // valid
    ST_I(0x91cc, 0);
    ST_I(0x9184, 1);
    ST_B(0x91a9, 0);
    ST_B(0x91aa, 0);
    ST_I(0x92d8, 2); // corpse-fade timer
    ST_Q(0x92e0, now);
    ST_B(0x92e8, 0); // field_92e8
    ST_I(0x92f0, 2);
    ST_Q(0x92f8, now);
    ST_I(0x9300, 2);
    ST_Q(0x9308, now);
    ST_I(0x9310, 2); // kick-clear timer
    ST_Q(0x9318, now);
    ST_I(0x9320, 2);
    ST_Q(0x9328, now);
    ST_I(0x9330, 2);
    ST_Q(0x9338, now);
    ST_I(0x9340, 2); // death_timer_type
    ST_Q(0x9348, now);
    ST_I(0x9350, 2);
    ST_Q(0x9358, now);
    ST_I(0x9360, 2);
    ST_Q(0x9368, now);
    ST_I(0x9370, 2);
    ST_Q(0x9378, now);
    ST_I(0x9410, 2);
    ST_Q(0x9418, now);
    ST_I(0x9420, 2);
    ST_Q(0x9428, now);
    ST_I(0x9464, 0); // grid_y
    ST_I(0x9460, 0); // grid_x
    ST_Q(0x9468, 0); // grid_node
    ST_I(0x94a0, 2);
    ST_Q(0x94a8, now);

    rgl_window_manager.set_mouse_visible(true);

    char buf[512];
    vsnprintf(buf, sizeof buf, msg, ap);
    va_end(ap);
    printf("Error: %s\n", buf);
    printf("Error: %s", buf);
    fflush(stdout);
    exit(-1);

#undef ST_I
#undef ST_Q
#undef ST_B
#undef ST_F
}