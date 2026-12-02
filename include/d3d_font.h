#ifndef WBRE_D3D_FONT_H
#define WBRE_D3D_FONT_H

class CD3DFont
{
    int _m0;

  public:
    void BeginRendering(bool const &b);
    void EndRendering();
    bool RestoreDeviceObjects();
};

#endif
