// Reconstructed nv_dds module functions (NVIDIA DDS loader).
// Byte-identity target: mb_warband_linux, GCC 5.4.0.
#include "nv_dds.h"

#include <cassert>
#include <cstring>

namespace nv_dds
{
// ---------------------------------------------------------------- CSurface

CSurface::CSurface() : m_width(0), m_height(0), m_depth(0), m_size(0), m_pixels(NULL) {}

CSurface::CSurface(unsigned int width, unsigned int height, unsigned int depth, unsigned int image_size,
                   const unsigned char *pixels)
    : m_width(0), m_height(0), m_depth(0), m_size(0), m_pixels(NULL)
{
    create(width, height, depth, image_size, pixels);
}

// WBRE_WIP _ZN6nv_dds8CSurfaceC1ERKS0_: source.m_size load/zero-store scheduling differs
// WBRE_WIP _ZN6nv_dds8CSurfaceC2ERKS0_: source.m_size load/zero-store scheduling differs
CSurface::CSurface(const CSurface &source)
{
    m_width = 0;
    m_height = 0;
    m_depth = 0;
    m_size = 0;
    m_pixels = NULL;
    if (source.m_size != 0)
    {
        m_size = source.m_size;
        m_width = source.m_width;
        m_height = source.m_height;
        m_depth = source.m_depth;
        m_pixels = new unsigned char[source.m_size];
        memcpy(m_pixels, source.m_pixels, source.m_size);
    }
}

// WBRE_WIP _ZN6nv_dds8CSurfaceaSERKS0_: m_size store / m_width load order differs
CSurface &CSurface::operator=(const CSurface &source)
{
    if (this != &source)
    {
        clear();
        if (source.m_size != 0)
        {
            m_size = source.m_size;
            m_width = source.m_width;
            m_height = source.m_height;
            m_depth = source.m_depth;
            m_pixels = new unsigned char[source.m_size];
            memcpy(m_pixels, source.m_pixels, source.m_size);
        }
    }
    return *this;
}

CSurface::operator unsigned char *() const
{
    return m_pixels;
}

CSurface::~CSurface()
{
    if (m_pixels != NULL)
    {
        delete[] m_pixels;
    }
}

// WBRE_WIP _ZN6nv_dds8CSurface6createEjjjjPKh: callee-saved param saves across assert calls differ
void CSurface::create(unsigned int w, unsigned int h, unsigned int d, unsigned int imgsize,
                      const unsigned char *pixels)
{
    assert(w != 0);
    assert(h != 0);
    assert(d != 0);
    assert(imgsize != 0);
    assert(pixels);
    m_width = w;
    m_height = h;
    m_depth = d;
    m_size = imgsize;
    m_pixels = const_cast<unsigned char *>(pixels);
}

// WBRE_WIP _ZN6nv_dds8CSurface5clearEv: callee-saved save of this is unconditional vs in-block
void CSurface::clear()
{
    if (m_pixels != NULL)
    {
        delete[] m_pixels;
        m_pixels = NULL;
        m_width = 0;
        m_height = 0;
        m_depth = 0;
        m_size = 0;
    }
}

// ---------------------------------------------------------------- CTexture

CTexture::CTexture() {}

// WBRE_WIP _ZN6nv_dds8CTextureC1ERKS0_: deque copy-assign inlining differs (partial TU)
// WBRE_WIP _ZN6nv_dds8CTextureC2ERKS0_: deque copy-assign inlining differs (partial TU)
CTexture::CTexture(const CTexture &source)
{
    m_mipmaps = source.m_mipmaps;
}

// WBRE_WIP _ZN6nv_dds8CTextureaSERKS0_: deque copy-assign inlined vs called differs
CTexture &CTexture::operator=(const CTexture &source)
{
    m_mipmaps = source.m_mipmaps;
    return *this;
}

// WBRE_WIP _ZN6nv_dds8CTextureD1Ev: deque map-free inlined vs called + base dtor inlining differs
// WBRE_WIP _ZN6nv_dds8CTextureD2Ev: deque map-free inlined vs called + base dtor inlining differs
CTexture::~CTexture() {}

// WBRE_WIP _ZN6nv_dds8CTexture6createEjjjjPKh: jbe long-vs-short encoding differs
void CTexture::create(unsigned int width, unsigned int height, unsigned int depth, unsigned int image_size,
                      const unsigned char *pixels)
{
    CSurface::create(width, height, depth, image_size, pixels);
    m_mipmaps.clear();
}

// WBRE_WIP _ZN6nv_dds8CTexture5clearEv: inlines CSurface::clear (WIP) + deque clear codegen differs
void CTexture::clear()
{
    CSurface::clear();
    m_mipmaps.clear();
}

// --------------------------------------------------------------- CDDSImage

void CDDSImage::upload_textureRectangle()
{
    upload_texture2D(0, 0x84f5);
}
} // namespace nv_dds
