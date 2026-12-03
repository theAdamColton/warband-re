// Presentation_container: embedded container for presentation widgets.

#ifndef WBRE_PRESENTATION_CONTAINER_H
#define WBRE_PRESENTATION_CONTAINER_H

class Presentation_container
{
  public:
    void tick(float const &dt);
    void init(void *popup, int window_id, void *vec);

    void *m_0;      // 0x00
    void *m_8;      // 0x08
    void *m_10;     // 0x10
    int m_18;       // 0x18
    char pad_1c[4]; // 0x1c
    int m_20;       // 0x20
    char pad_24[4]; // 0x24
    long m_28;      // 0x28
    float m_30;     // 0x30
    char pad_34[4]; // 0x34
};

#endif
