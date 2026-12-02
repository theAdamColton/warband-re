class CCrc32Static
{
  public:
    CCrc32Static();
    virtual ~CCrc32Static();

    int GetFileSizeQW(void *file, long &size);
    static int FileCrc32Filemap(const char *, unsigned int &crc);
    static int FileCrc32Assembly(const char *, unsigned int &crc);
};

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
