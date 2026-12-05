// Reconstructed rglTGA_loader: reads a Truevision TGA file (header, raw image,
// 256-colour palette). Non-polymorphic; the layout is pinned by the access
// offsets in the disassembly.

#ifndef WBRE_RGL_TGA_LOADER_H
#define WBRE_RGL_TGA_LOADER_H

#include <string>

class rglTGA_loader
{
  public:
    rglTGA_loader();
    ~rglTGA_loader();

    int load_from_file(std::string file_name);
    int ReadHeader();
    int LoadRawData();
    int LoadTgaRLEData();
    int LoadTgaPalette();
    void FlipImg();
    void BGRtoRGB();

  private:
    short width;                 // 0x00
    short height;                // 0x02
    short bpp;                   // 0x04
    unsigned int size;           // 0x08
    unsigned char image_type;    // 0x0c
    char pad_[3];                // 0x0d
    unsigned char *data;         // 0x10
    unsigned char *palette;      // 0x18
    const unsigned char *header; // 0x20
};

#endif
