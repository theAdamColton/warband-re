// CCrc32Static: file CRC helper. This stub returns 0 and clears the 64-bit
// value the first (void*) argument points at.

class CCrc32Static
{
  public:
    int GetFileSizeQW(void *file, long &size);
};

int CCrc32Static::GetFileSizeQW(void *file, long &size)
{
    (void)size;
    *(long long *)file = 0;
    return 0;
}
