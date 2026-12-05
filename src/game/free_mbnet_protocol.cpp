// Free functions: the outgoing mbnet command pump. Every player slot owns a
// queue of Network_buffers (0x608 bytes each) plus a keep-alive ping that the
// host sends for the local slot once the previous sample is half a second old.

#include <sys/uio.h>

#include "../../include/basic_game.h"
#include "../../include/multiplayer_data.h"

enum TIMER_COMMAND
{
    TIMER_RESET,
    TIMER_START,
    TIMER_STOP,
    TIMER_ADVANCE,
    TIMER_GETABSOLUTETIME,
    TIMER_GETAPPTIME,
    TIMER_GETELAPSEDTIME
};

double DXUtil_Timer(TIMER_COMMAND);

class Network_manager
{
  public:
    char pad_0[0x59]; // 0x000
    bool connected;   // 0x059
    char pad_5a[0x2fc - 0x5a];
    int total_bytes_sent; // 0x2fc bytes handed to mbnet_socket_send
};

extern Network_manager network_manager;

struct MBNetAddressInfo
{
    unsigned int addr;
    unsigned short port;
    char pad[10];
};

class Network_buffer
{
  public:
    Network_buffer() {}
    Network_buffer(Network_buffer const &, unsigned int const &, unsigned short const &);
    ~Network_buffer()
    {
        if (data_)
            operator delete(data_);
    }

    int f0_;            // 0x000
    int capacity_bits_; // 0x004
    unsigned char inline_[0x5e0];
    void *data_;         // 0x5e8
    unsigned char *ptr_; // 0x5f0
    int num_bits_;       // 0x5f8
    int write_bit_;      // 0x5fc
    void *f6_;           // 0x600
};

extern "C" int mbnet_socket_send(int fd, const MBNetAddressInfo *dest, struct iovec *iov);

// Copies `src` into a scratch buffer headed with the slot's command id and
// port, sends it to the slot's address and folds the byte count into the two
// statistics; the scratch buffer releases its storage here.
#define WBRE_SEND_SLOT_BUFFER(SRC)                                                                           \
    do                                                                                                       \
    {                                                                                                        \
        Network_buffer buffer(SRC, *(unsigned int const *)(player + 0x54),                                   \
                              *(unsigned short const *)(player + 0x50));                                     \
        struct iovec iov;                                                                                    \
        iov.iov_base = buffer.ptr_;                                                                          \
        int bits = buffer.num_bits_;                                                                         \
        iov.iov_len = (bits >> 3) + ((bits & 7) != 0);                                                       \
        if (mbnet_socket_send(*socket, (MBNetAddressInfo *)(player + 0x58), &iov) < 0)                       \
            failed = -1;                                                                                     \
        else                                                                                                 \
        {                                                                                                    \
            network_manager.total_bytes_sent += iov.iov_len;                                                 \
            *(int *)(player + 0xf55c) += iov.iov_len;                                                        \
            *(double *)(player + 0xf4d8) = now;                                                              \
        }                                                                                                    \
    } while (0)

// WBRE_EQUIV mbnet_protocol_send_outgoing_commands: same control flow, calls and field offsets, but GCC
// lays the cold keep-alive block out after the loop bottom (the target puts it before), keeps its slot
// counters in the opposite stack slots and picks the inverted polarity on the two inner-loop conditions
// (block placement / register allocation only).
extern "C" int mbnet_protocol_send_outgoing_commands(int *socket)
{
    double now = DXUtil_Timer(TIMER_GETAPPTIME);
    int failed = 0;

    for (int i = 0; i < 250; i++)
    {
        char *player = (char *)&multiplayer_data.players[i];
        int status = *(int *)player;

        if (status != 0)
        {
            int queued = *(int *)(player + 0x7900);
            if (queued == 0)
            {
                bool ping = false;
                if (basic_game.mode == 1)
                    ping = multiplayer_data.field_54 == 0 && network_manager.connected &&
                           multiplayer_data.local_player_slot > 0 && i == 0;
                else
                    ping = status == 2 && i != 0;
                if (ping && now - 0.5 > *(double *)(player + 0xf4d8))
                {
                    // The half-second keep-alive: an all-zero 16-bit header.
                    Network_buffer header;
                    header.f0_ = 0;
                    header.capacity_bits_ = 0x2ee0;
                    header.data_ = 0;
                    header.ptr_ = header.inline_;
                    header.f6_ = 0;
                    *(unsigned int *)header.inline_ = 0;
                    header.write_bit_ = 0x10;
                    header.num_bits_ = 0x10;
                    WBRE_SEND_SLOT_BUFFER(header);
                    if (header.data_)
                        operator delete(header.data_);
                }
            }
            else if (queued > 0)
            {
                Network_buffer *src = (Network_buffer *)(player + 0x60);
                for (int j = 0; j < *(int *)(player + 0x7900); j++, src++)
                {
                    WBRE_SEND_SLOT_BUFFER(*src);
                }
            }
        }

        *(int *)(player + 0x7900) = 0;
    }

    return failed;
}