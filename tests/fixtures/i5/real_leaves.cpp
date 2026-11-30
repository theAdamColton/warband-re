// I5 known-good leaves against the real binary: small functions rewritten
// from the disassembly. Enum values are the public Direct3D 9 / OpenGL ones.
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <vector>

enum _D3DBLEND
{
    D3DBLEND_ZERO = 1,
    D3DBLEND_ONE,
    D3DBLEND_SRCCOLOR,
    D3DBLEND_INVSRCCOLOR,
    D3DBLEND_SRCALPHA,
    D3DBLEND_INVSRCALPHA,
    D3DBLEND_DESTALPHA,
    D3DBLEND_INVDESTALPHA,
    D3DBLEND_DESTCOLOR,
    D3DBLEND_INVDESTCOLOR,
    D3DBLEND_SRCALPHASAT,
    D3DBLEND_BOTHSRCALPHA,
    D3DBLEND_BOTHINVSRCALPHA,
    D3DBLEND_BLENDFACTOR,
    D3DBLEND_INVBLENDFACTOR
};
enum _D3DBLENDOP
{
    D3DBLENDOP_ADD = 1,
    D3DBLENDOP_SUBTRACT,
    D3DBLENDOP_REVSUBTRACT,
    D3DBLENDOP_MIN,
    D3DBLENDOP_MAX
};

int d3d_blend_op_to_gl_blend_op(_D3DBLENDOP op)
{
    switch (op)
    {
    case D3DBLENDOP_SUBTRACT:
        return 0x800A; // GL_FUNC_SUBTRACT
    case D3DBLENDOP_REVSUBTRACT:
        return 0x800B; // GL_FUNC_REVERSE_SUBTRACT
    case D3DBLENDOP_MIN:
        return 0x8007; // GL_MIN
    case D3DBLENDOP_MAX:
        return 0x8008; // GL_MAX
    default:
        return 0x8006; // GL_FUNC_ADD
    }
}

int d3d_blend_to_gl_blend(_D3DBLEND b)
{
    switch (b)
    {
    case D3DBLEND_ZERO:
        return 0; // GL_ZERO
    case D3DBLEND_ONE:
        return 1; // GL_ONE
    case D3DBLEND_SRCCOLOR:
        return 0x300;
    case D3DBLEND_INVSRCCOLOR:
        return 0x301;
    case D3DBLEND_SRCALPHA:
        return 0x302;
    case D3DBLEND_INVSRCALPHA:
        return 0x303;
    case D3DBLEND_DESTALPHA:
        return 0x304;
    case D3DBLEND_INVDESTALPHA:
        return 0x305;
    case D3DBLEND_DESTCOLOR:
        return 0x306;
    case D3DBLEND_INVDESTCOLOR:
        return 0x307;
    case D3DBLEND_SRCALPHASAT:
        return 0x308;
    case D3DBLEND_BLENDFACTOR:
        return 0x8001; // GL_CONSTANT_COLOR
    case D3DBLEND_INVBLENDFACTOR:
        return 0x8002; // GL_ONE_MINUS_CONSTANT_COLOR
    default:
        return 1;
    }
}

extern int change_fullscreen_size_requested;
extern bool rgl_need_to_reset_device;

void change_fullscreen_size()
{
    change_fullscreen_size_requested = 0;
    rgl_need_to_reset_device = true;
}

struct screen_size;
std::vector<screen_size *> get_available_screen_sizes_list(bool)
{
    return std::vector<screen_size *>();
}

struct MBNetAddress;
int mbnet_socket_create_tcp(const MBNetAddress *)
{
    return socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
}

unsigned long rgl_get_thread_id()
{
    return pthread_self();
}
