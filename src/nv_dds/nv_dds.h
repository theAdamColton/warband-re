// This software contains source code provided by NVIDIA Corporation.
// License: http://developer.download.nvidia.com/licenses/general_license.txt
//
// NVIDIA OpenGL SDK nv_dds (altered for mb_warband_linux x86_64 GCC 5.4.0:
// standalone GL/GLEW declarations, 64-bit uint32_t DDS header fields,
// Warband load_from_file / load_from_file_in_memory declarations).
#ifndef WBRE_NV_DDS_H
#define WBRE_NV_DDS_H

#include <cassert>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <string>

typedef unsigned char BYTE;
typedef unsigned int UINT;
typedef unsigned int GLenum;
typedef unsigned char GLboolean;
typedef unsigned int GLbitfield;
typedef void GLvoid;
typedef signed char GLbyte;
typedef short GLshort;
typedef int GLint;
typedef unsigned char GLubyte;
typedef unsigned short GLushort;
typedef unsigned int GLuint;
typedef int GLsizei;
typedef float GLfloat;
typedef double GLdouble;

#define GL_TRUE 1
#define GL_FALSE 0
#define GL_UNSIGNED_BYTE 0x1401
#define GL_ALPHA 0x1906
#define GL_RGB 0x1907
#define GL_RGBA 0x1908
#define GL_LUMINANCE 0x1909
#define GL_BGR_EXT 0x80E0
#define GL_BGRA_EXT 0x80E1
#define GL_TEXTURE_1D 0x0DE0
#define GL_TEXTURE_2D 0x0DE1
#define GL_TEXTURE_3D 0x806F
#define GL_TEXTURE_RECTANGLE_NV 0x84F5
#define GL_TEXTURE_CUBE_MAP_POSITIVE_X_ARB 0x8515
#define GL_TEXTURE_CUBE_MAP_NEGATIVE_Z_ARB 0x851A
#define GL_COMPRESSED_RGB_S3TC_DXT1_EXT 0x83F0
#define GL_COMPRESSED_RGBA_S3TC_DXT1_EXT 0x83F1
#define GL_COMPRESSED_RGBA_S3TC_DXT3_EXT 0x83F2
#define GL_COMPRESSED_RGBA_S3TC_DXT5_EXT 0x83F3
#define GL_UNPACK_ALIGNMENT 0x0CF5

typedef void (*PFNGLTEXIMAGE3DEXTPROC)(GLenum, GLint, GLenum, GLsizei, GLsizei, GLsizei, GLint, GLenum,
                                       GLenum, const GLvoid *);
typedef void (*PFNGLCOMPRESSEDTEXIMAGE1DARBPROC)(GLenum, GLint, GLenum, GLsizei, GLint, GLsizei,
                                                 const GLvoid *);
typedef void (*PFNGLCOMPRESSEDTEXIMAGE2DARBPROC)(GLenum, GLint, GLenum, GLsizei, GLsizei, GLint, GLsizei,
                                                 const GLvoid *);
typedef void (*PFNGLCOMPRESSEDTEXIMAGE3DARBPROC)(GLenum, GLint, GLenum, GLsizei, GLsizei, GLsizei, GLint,
                                                 GLsizei, const GLvoid *);

extern "C"
{
    void glTexImage1D(GLenum, GLint, GLint, GLsizei, GLint, GLenum, GLenum, const GLvoid *);
    void glTexImage2D(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const GLvoid *);
    void glGetIntegerv(GLenum, GLint *);
    void glPixelStorei(GLenum, GLint);
    void (*glXGetProcAddressARB(const GLubyte *))(void);
}

#define glTexImage3D __glewTexImage3D
#define glCompressedTexImage1DARB __glewCompressedTexImage1DARB
#define glCompressedTexImage2DARB __glewCompressedTexImage2DARB
#define glCompressedTexImage3DARB __glewCompressedTexImage3DARB

namespace nv_dds
{
// surface description flags
const uint32_t DDSF_CAPS = 0x00000001;
const uint32_t DDSF_HEIGHT = 0x00000002;
const uint32_t DDSF_WIDTH = 0x00000004;
const uint32_t DDSF_PITCH = 0x00000008;
const uint32_t DDSF_PIXELFORMAT = 0x00001000;
const uint32_t DDSF_MIPMAPCOUNT = 0x00020000;
const uint32_t DDSF_LINEARSIZE = 0x00080000;
const uint32_t DDSF_DEPTH = 0x00800000;

// pixel format flags
const uint32_t DDSF_ALPHAPIXELS = 0x00000001;
const uint32_t DDSF_FOURCC = 0x00000004;
const uint32_t DDSF_RGB = 0x00000040;
const uint32_t DDSF_RGBA = 0x00000041;

// dwCaps1 flags
const uint32_t DDSF_COMPLEX = 0x00000008;
const uint32_t DDSF_TEXTURE = 0x00001000;
const uint32_t DDSF_MIPMAP = 0x00400000;

// dwCaps2 flags
const uint32_t DDSF_CUBEMAP = 0x00000200;
const uint32_t DDSF_CUBEMAP_POSITIVEX = 0x00000400;
const uint32_t DDSF_CUBEMAP_NEGATIVEX = 0x00000800;
const uint32_t DDSF_CUBEMAP_POSITIVEY = 0x00001000;
const uint32_t DDSF_CUBEMAP_NEGATIVEY = 0x00002000;
const uint32_t DDSF_CUBEMAP_POSITIVEZ = 0x00004000;
const uint32_t DDSF_CUBEMAP_NEGATIVEZ = 0x00008000;
const uint32_t DDSF_CUBEMAP_ALL_FACES = 0x0000FC00;
const uint32_t DDSF_VOLUME = 0x00200000;

// compressed texture types
const uint32_t FOURCC_DXT1 = 0x31545844; //(MAKEFOURCC('D','X','T','1'))
const uint32_t FOURCC_DXT3 = 0x33545844; //(MAKEFOURCC('D','X','T','3'))
const uint32_t FOURCC_DXT5 = 0x35545844; //(MAKEFOURCC('D','X','T','5'))

struct DXTColBlock
{
    uint16_t col0;
    uint16_t col1;

    uint8_t row[4];
};

struct DXT3AlphaBlock
{
    uint16_t row[4];
};

struct DXT5AlphaBlock
{
    uint8_t alpha0;
    uint8_t alpha1;

    uint8_t row[6];
};

struct DDS_PIXELFORMAT
{
    uint32_t dwSize;
    uint32_t dwFlags;
    uint32_t dwFourCC;
    uint32_t dwRGBBitCount;
    uint32_t dwRBitMask;
    uint32_t dwGBitMask;
    uint32_t dwBBitMask;
    uint32_t dwABitMask;
};

struct DDS_HEADER
{
    uint32_t dwSize;
    uint32_t dwFlags;
    uint32_t dwHeight;
    uint32_t dwWidth;
    uint32_t dwPitchOrLinearSize;
    uint32_t dwDepth;
    uint32_t dwMipMapCount;
    uint32_t dwReserved1[11];
    DDS_PIXELFORMAT ddspf;
    uint32_t dwCaps1;
    uint32_t dwCaps2;
    uint32_t dwReserved2[3];
};

enum TextureType
{
    TextureNone,
    TextureFlat, // 1D, 2D, and rectangle textures
    Texture3D,
    TextureCubemap
};

class CSurface
{
  public:
    CSurface();
    CSurface(unsigned int w, unsigned int h, unsigned int d, unsigned int imgsize,
             const unsigned char *pixels);
    CSurface(const CSurface &copy);
    CSurface &operator=(const CSurface &rhs);
    virtual ~CSurface();

    operator unsigned char *() const;

    virtual void create(unsigned int w, unsigned int h, unsigned int d, unsigned int imgsize,
                        const unsigned char *pixels);
    virtual void clear();

    inline unsigned int get_width() const
    {
        return m_width;
    }
    inline unsigned int get_height() const
    {
        return m_height;
    }
    inline unsigned int get_depth() const
    {
        return m_depth;
    }
    inline unsigned int get_size() const
    {
        return m_size;
    }

  private:
    unsigned int m_width;
    unsigned int m_height;
    unsigned int m_depth;
    unsigned int m_size;

    unsigned char *m_pixels;
};

class CTexture : public CSurface
{
    friend class CDDSImage;

  public:
    CTexture();
    CTexture(unsigned int w, unsigned int h, unsigned int d, unsigned int imgsize,
             const unsigned char *pixels);
    CTexture(const CTexture &copy);
    CTexture &operator=(const CTexture &rhs);
    ~CTexture();

    void create(unsigned int w, unsigned int h, unsigned int d, unsigned int imgsize,
                const unsigned char *pixels);
    void clear();

    inline const CSurface &get_mipmap(unsigned int index) const
    {
        assert(!m_mipmaps.empty());
        assert(index < m_mipmaps.size());

        return m_mipmaps[index];
    }

    inline void add_mipmap(const CSurface &mipmap)
    {
        m_mipmaps.push_back(mipmap);
    }

    inline unsigned int get_num_mipmaps() const
    {
        return (unsigned int)m_mipmaps.size();
    }

  protected:
    inline CSurface &get_mipmap(unsigned int index)
    {
        assert(!m_mipmaps.empty());
        assert(index < m_mipmaps.size());

        return m_mipmaps[index];
    }

  private:
    std::deque<CSurface> m_mipmaps;
};

class CDDSImage
{
  public:
    CDDSImage();
    ~CDDSImage();

    void create_textureFlat(unsigned int format, unsigned int components, const CTexture &baseImage);
    void create_texture3D(unsigned int format, unsigned int components, const CTexture &baseImage);
    void create_textureCubemap(unsigned int format, unsigned int components, const CTexture &positiveX,
                               const CTexture &negativeX, const CTexture &positiveY,
                               const CTexture &negativeY, const CTexture &positiveZ,
                               const CTexture &negativeZ);

    void clear();
    bool load_from_file(std::string filename, bool flipImage = true);
    bool load_from_file_in_memory(BYTE *pSrcData, UINT SrcDataSize, bool flipImage = true);
    bool save(std::string filename, bool flipImage = true);

    bool upload_texture1D();
    bool upload_texture2D(unsigned int imageIndex = 0, GLenum target = GL_TEXTURE_2D);
    bool upload_texture3D();
    bool upload_textureRectangle();
    bool upload_textureCubemap();

    inline operator unsigned char *()
    {
        assert(m_valid);
        assert(!m_images.empty());

        return m_images[0];
    }

    inline unsigned int get_width()
    {
        assert(m_valid);
        assert(!m_images.empty());

        return m_images[0].get_width();
    }

    inline unsigned int get_height()
    {
        assert(m_valid);
        assert(!m_images.empty());

        return m_images[0].get_height();
    }

    inline unsigned int get_depth()
    {
        assert(m_valid);
        assert(!m_images.empty());

        return m_images[0].get_depth();
    }

    inline unsigned int get_size()
    {
        assert(m_valid);
        assert(!m_images.empty());

        return m_images[0].get_size();
    }

    inline unsigned int get_num_mipmaps()
    {
        assert(m_valid);
        assert(!m_images.empty());

        return m_images[0].get_num_mipmaps();
    }

    inline const CSurface &get_mipmap(unsigned int index) const
    {
        assert(m_valid);
        assert(!m_images.empty());
        assert(index < m_images[0].get_num_mipmaps());

        return m_images[0].get_mipmap(index);
    }

    inline const CTexture &get_cubemap_face(unsigned int face) const
    {
        assert(m_valid);
        assert(!m_images.empty());
        assert(m_images.size() == 6);
        assert(m_type == TextureCubemap);
        assert(face < 6);

        return m_images[face];
    }

    inline unsigned int get_components()
    {
        return m_components;
    }
    inline unsigned int get_format()
    {
        return m_format;
    }
    inline TextureType get_type()
    {
        return m_type;
    }

    inline bool is_compressed()
    {
        if ((m_format == GL_COMPRESSED_RGBA_S3TC_DXT1_EXT) ||
            (m_format == GL_COMPRESSED_RGBA_S3TC_DXT3_EXT) || (m_format == GL_COMPRESSED_RGBA_S3TC_DXT5_EXT))
            return true;
        else
            return false;
    }

    inline bool is_cubemap()
    {
        return (m_type == TextureCubemap);
    }
    inline bool is_volume()
    {
        return (m_type == Texture3D);
    }
    inline bool is_valid()
    {
        return m_valid;
    }

    inline bool is_dword_aligned()
    {
        assert(m_valid);

        int dwordLineSize = get_dword_aligned_linesize(get_width(), m_components * 8);
        int curLineSize = get_width() * m_components;

        return (dwordLineSize == curLineSize);
    }

  private:
    unsigned int clamp_size(unsigned int size);
    unsigned int size_dxtc(unsigned int width, unsigned int height);
    unsigned int size_rgb(unsigned int width, unsigned int height);
    inline void swap_endian(void *val);

    // calculates 4-byte aligned width of image
    inline unsigned int get_dword_aligned_linesize(unsigned int width, unsigned int bpp)
    {
        return ((width * bpp + 31) & -32) >> 3;
    }

    void flip(CSurface &surface);
    void flip_texture(CTexture &texture);

    void swap(void *byte1, void *byte2, unsigned int size);
    void flip_blocks_dxtc1(DXTColBlock *line, unsigned int numBlocks);
    void flip_blocks_dxtc3(DXTColBlock *line, unsigned int numBlocks);
    void flip_blocks_dxtc5(DXTColBlock *line, unsigned int numBlocks);
    void flip_dxt5_alpha(DXT5AlphaBlock *block);

    void write_texture(const CTexture &texture, FILE *fp);

    unsigned int m_format;
    unsigned int m_components;
    TextureType m_type;
    bool m_valid;

    std::deque<CTexture> m_images;

#ifndef MACOS
    static PFNGLTEXIMAGE3DEXTPROC glTexImage3D;
    static PFNGLCOMPRESSEDTEXIMAGE1DARBPROC glCompressedTexImage1DARB;
    static PFNGLCOMPRESSEDTEXIMAGE2DARBPROC glCompressedTexImage2DARB;
    static PFNGLCOMPRESSEDTEXIMAGE3DARBPROC glCompressedTexImage3DARB;
#endif
};
} // namespace nv_dds

#endif
