// Network_manager: position grid index change event serialisation.
//
// This event builds a scratch Network_buffer, writes the signed grid index and
// a "wrapped" flag (set when the index is negative), then folds the buffer into
// the MPL_event. The buffer constructor starts its payload pointer at the heap
// slot so the two leading stores match the original's inline expansion.

class MPL_event;

class Network_buffer
{
  public:
    Network_buffer()
    {
        f0_ = 0;
        f1_ = 0x2ee0;
        data_ = 0;
        ptr_ = inline_;
        bit_state_ = 0;
        num_bits_ = 0;
        f6_ = 0;
    }
    ~Network_buffer()
    {
        if (data_)
            operator delete(data_);
    }
    void append_int(int const &value, int const &bits, int const &num_bits);
    void append_uint(unsigned int const &value, int const &bits, int const &num_bits);

    int f0_;
    int f1_;
    unsigned char inline_[0x5e0];
    void *data_;
    unsigned char *ptr_;
    int num_bits_;
    int bit_state_;
    void *f6_;
};

class MPL_event
{
  public:
    void append_buffer(Network_buffer const &buffer);
    long long f0_;       // 0x0
    unsigned short type; // 0x8
};

extern int g_d64;
extern int g_d60;

class Network_manager
{
  public:
    void get_position_grid_index_x_change_event(MPL_event &e, int const &a, int const &b);
    void get_position_grid_index_y_change_event(MPL_event &e, int const &a, int const &b);
    void get_position_grid_index_z_change_event(MPL_event &e, int const &a, int const &b);
};

void Network_manager::get_position_grid_index_x_change_event(MPL_event &e, int const &a, int const &b)
{
    e.type = 0x19;
    Network_buffer buffer;
    buffer.append_int(a, g_d64, g_d60);
    unsigned int value = 0;
    if (b < 0)
        value = 1;
    buffer.append_uint(value, 1, 0);
    e.append_buffer(buffer);
}

void Network_manager::get_position_grid_index_y_change_event(MPL_event &e, int const &a, int const &b)
{
    e.type = 0x1a;
    Network_buffer buffer;
    buffer.append_int(a, g_d64, g_d60);
    unsigned int value = 0;
    if (b < 0)
        value = 1;
    buffer.append_uint(value, 1, 0);
    e.append_buffer(buffer);
}

void Network_manager::get_position_grid_index_z_change_event(MPL_event &e, int const &a, int const &b)
{
    e.type = 0x1b;
    Network_buffer buffer;
    buffer.append_int(a, g_d64, g_d60);
    unsigned int value = 0;
    if (b < 0)
        value = 1;
    buffer.append_uint(value, 1, 0);
    e.append_buffer(buffer);
}
