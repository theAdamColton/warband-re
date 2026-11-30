// Server_network (multiplayer server).

class Server_network
{
  public:
    void add_auth_code(const int &code);

  private:
    char pad_0[0x50];
    int auth_codes[10]; // 0x50: ring buffer
    int auth_code_pos;  // 0x78
};

void Server_network::add_auth_code(const int &code)
{
    auth_codes[auth_code_pos] = code;
    auth_code_pos++;
    if (auth_code_pos >= 10)
        auth_code_pos = 0;
}
