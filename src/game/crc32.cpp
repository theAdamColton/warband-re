class CCrc32Static
{
  public:
    CCrc32Static();
    virtual ~CCrc32Static();

    int GetFileSizeQW(void *file, long &size);
    static int FileCrc32Filemap(const char *, unsigned int &crc);
    static int FileCrc32Assembly(const char *, unsigned int &crc);
    static int StringCrc32(const char *str, unsigned int &crc);

  private:
    static unsigned int s_arrdwCrc32Table[256];
};

unsigned int CCrc32Static::s_arrdwCrc32Table[256];

CCrc32Static::CCrc32Static() {}

CCrc32Static::~CCrc32Static() {}

int CCrc32Static::GetFileSizeQW(void *file, long &size)
{
    (void)size;
    *(long long *)file = 0;
    return 0;
}

int CCrc32Static::FileCrc32Filemap(const char *, unsigned int &crc)
{
    crc = 0;
    return 0;
}

int CCrc32Static::FileCrc32Assembly(const char *, unsigned int &crc)
{
    crc = 0;
    return 0;
}

// WBRE_EQUIV _ZN12CCrc32Static11StringCrc32EPKcRj: register allocation (byte in EAX/crc in EDX vs ours ECX/EAX) differs, 73 vs 63 bytes
int CCrc32Static::StringCrc32(const char *str, unsigned int &crc)
{
    crc = 0xffffffff;
    unsigned int b = (unsigned char)*str;
    if (!b)
    {
        crc = 0;
        return 0;
    }
    unsigned int c = 0xffffffff;
    do
    {
        c = (c >> 8) ^ s_arrdwCrc32Table[(b ^ c) & 0xff];
        str++;
        crc = c;
        b = (unsigned char)*str;
    } while (b);
    c = ~c;
    crc = c;
    return 0;
}
