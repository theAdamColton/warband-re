// Small free runtime helpers and the D3D device-reset flag.

bool rgl_need_to_reset_device;

bool get_rgl_need_to_reset_device()
{
    return rgl_need_to_reset_device;
}

void set_rgl_need_to_reset_device(bool b)
{
    rgl_need_to_reset_device = b;
}

bool is_white_space(unsigned char c)
{
    return c < 0x21;
}
