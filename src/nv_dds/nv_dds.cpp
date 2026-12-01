// nv_dds (NVIDIA DDS loader, public): CSurface.
#include <cstddef>

namespace nv_dds
{
class CSurface
{
  public:
    CSurface();
    virtual ~CSurface();
    operator unsigned char *() const;

  protected:
    unsigned int m_width;
    unsigned int m_height;
    unsigned int m_depth;
    unsigned int m_size;
    unsigned char *m_pixels;
};

CSurface::CSurface() : m_width(0), m_height(0), m_depth(0), m_size(0), m_pixels(NULL) {}

CSurface::operator unsigned char *() const
{
    return m_pixels;
}
} // namespace nv_dds
