// rglAI_mesh: a mesh used by the AI system.

#ifndef WBRE_RGL_AI_MESH_H
#define WBRE_RGL_AI_MESH_H

class rglAI_mesh
{
  public:
    ~rglAI_mesh()
    {
        if (m_at_28)
            ::operator delete(m_at_28);
        if (m_at_8)
            ::operator delete(m_at_8);
    }

  private:
    char pad_0[8];
    void *m_at_8;
    char pad_10[0x28 - 0x10];
    void *m_at_28;
};

class rglAI_mesh_vertex
{
  public:
    rglAI_mesh_vertex()
    {
        clear();
    }

    void clear()
    {
        next = 0;
        f_14 = 0;
        f_18 = 0;
        f_8 = 0.f;
        f_c = 0.f;
        f_10 = 0.f;
    }

    rglAI_mesh_vertex *next; // 0x00
    float f_8;               // 0x08
    float f_c;               // 0x0c
    float f_10;              // 0x10
    bool f_14;               // 0x14
    char pad_15[3];
    int f_18; // 0x18
    char pad_1c[4];
};

#endif
