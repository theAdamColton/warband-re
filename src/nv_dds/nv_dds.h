// Reconstructed nv_dds module types (NVidia DDS loader).
// Byte-identity target: mb_warband_linux, GCC 5.4.0.
#ifndef NV_DDS_H
#define NV_DDS_H

#include <cstddef>
#include <cstdio>
#include <deque>
#include <string>

namespace nv_dds
{
// 1-byte unit types used for in-place DXT block flips.
typedef unsigned char DXTColBlock;
typedef unsigned char DXT5AlphaBlock;

// Polymorphic surface: width/height/depth/size + pixel buffer.
class CSurface
{
  public:
    CSurface();
    CSurface(unsigned int width, unsigned int height, unsigned int depth, unsigned int image_size,
             const unsigned char *pixels);
    CSurface(const CSurface &source);
    CSurface &operator=(const CSurface &source);
    operator unsigned char *() const;
    virtual ~CSurface();
    virtual void create(unsigned int width, unsigned int height, unsigned int depth, unsigned int image_size,
                        const unsigned char *pixels);
    virtual void clear();

  private:
    unsigned int m_width;
    unsigned int m_height;
    unsigned int m_depth;
    unsigned int m_size;
    unsigned char *m_pixels;
};

// Texture: a surface plus a deque of its mipmap levels.
class CTexture : public CSurface
{
  public:
    CTexture();
    CTexture(const CTexture &source);
    CTexture &operator=(const CTexture &source);
    virtual ~CTexture();
    virtual void create(unsigned int width, unsigned int height, unsigned int depth, unsigned int image_size,
                        const unsigned char *pixels);
    virtual void clear();

  private:
    std::deque<CSurface> m_mipmaps;
};

// DDS image: a collection of textures (mipmaps) with format/components.
class CDDSImage
{
  public:
    CDDSImage();
    ~CDDSImage();
    int size_rgb(unsigned int width, unsigned int height);
    int size_dxtc(unsigned int width, unsigned int height);
    bool load_from_file(const std::string &filename, bool flip);
    bool load_from_file_in_memory(const unsigned char *memory, int length, bool flip);
    bool save(std::string const &dest_filename);
    void clear();
    void upload_textureCubemap();
    bool create_texture1D();
    bool create_texture2D();
    bool create_texture3D();
    bool create_textureCube();
    bool create_textureFlat();
    void flip_blocks_dxtc1(DXTColBlock *p, unsigned int count);
    void flip_blocks_dxtc3(DXTColBlock *p, unsigned int count);
    void flip_blocks_dxtc5(DXTColBlock *p, unsigned int count);
    void swap(void *a, void *b, unsigned int size);
    void flip_dxt5_alpha(DXT5AlphaBlock *p);
    bool upload_texture2D(unsigned int level, unsigned int format);
    bool upload_texture1D(unsigned int level, unsigned int format);
    bool upload_texture3D(unsigned int level, unsigned int format);
    void upload_textureRectangle();
    bool write_texture(CTexture const &texture, FILE *out);

  private:
    unsigned int m_format;
    unsigned int m_components;
    unsigned int m_depth;
    bool m_valid;
    std::deque<CTexture> m_images;
};

// Inline (weak) sizing helpers.
inline int CDDSImage::size_rgb(unsigned int width, unsigned int height)
{
    return m_components * width * height;
}

inline int CDDSImage::size_dxtc(unsigned int width, unsigned int height)
{
    return ((width + 3) / 4) * ((height + 3) / 4) * ((m_format != 0x83f1) * 8 + 8);
}
} // namespace nv_dds

#endif
