// MyAgentPointCollector: an hkpAllCdPointCollector that hands the collected
// contact points to the agent they were cast for.

#ifndef WBRE_GAME_MY_AGENT_POINT_COLLECTOR_H
#define WBRE_GAME_MY_AGENT_POINT_COLLECTOR_H

class hkpCdPoint;

class hkContainerHeapAllocator
{
  public:
    class Allocator
    {
      public:
        void bufFree(void *buffer, int size);
    };

    static Allocator s_alloc;
};

class hkpAllCdPointCollector
{
  public:
    virtual ~hkpAllCdPointCollector()
    {
        int size = m_num_points;
        m_allocated = 0;
        if (size >= 0)
        {
            hkContainerHeapAllocator::s_alloc.bufFree(m_points, size * 0x40);
        }
    }
    // The binary's collector is concrete (addCdPoint is a global out-of-line
    // function there, not pure virtual); declared-only so no weak copy is
    // emitted from this header.
    virtual void addCdPoint(const hkpCdPoint &point);

  private:
    char pad_08[8];   // 0x08
    void *m_points;   // 0x10
    int m_allocated;  // 0x18
    int m_num_points; // 0x1c
};

class MyAgentPointCollector : public hkpAllCdPointCollector
{
  public:
    // WBRE_WIP _ZN21MyAgentPointCollectorD0Ev: compiler-generated deleting destructor; the target tail-frees
    // through a TLS-resolved virtual deallocator (hkThreadManager-style) instead of the plain operator delete
    // we emit
    virtual ~MyAgentPointCollector() {}
    virtual void addCdPoint(const hkpCdPoint &point);

  private:
    char pad_20[0x210]; // 0x20
};

#endif // WBRE_GAME_MY_AGENT_POINT_COLLECTOR_H
