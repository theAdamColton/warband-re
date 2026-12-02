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

#endif
