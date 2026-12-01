// Network_manager: only the flag written by disconnect() is modelled, at its
// absolute offset. The leading pad stands in for the rest of the class
// (including its vtable) so the offset matches the original.
class Network_manager
{
  public:
    void disconnect();

  private:
    char pad_0[0x59]; // 0x0000
    bool connected;   // 0x0059
};

void Network_manager::disconnect()
{
    connected = false;
}
