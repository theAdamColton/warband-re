// Proximity map point list: a fixed-size bucket array plus a circular list of
// points (each holding an allocated data block).

#ifndef WBRE_RGL_PROXIMITY_MAP_H
#define WBRE_RGL_PROXIMITY_MAP_H

#include <cstddef>

template <class T> class rglProximity_map_point
{
  public:
    // Circular list node. The list head is the m_list member itself: an empty
    // list is signalled by a node pointer equal to &m_list.
    struct node
    {
        node *next; // 0x00
        int f_08;   // 0x08
        void *data; // 0x10 block of T, allocated with new[]
    };

    // WBRE_EQUIV _ZN22rglProximity_map_pointIP5AgentED1Ev: identical calls and order; only the empty-list test's cmp operand order differs (GCC folds it the other way)
    // WBRE_EQUIV _ZN22rglProximity_map_pointIP5AgentED2Ev: same body as the D1 alias
    ~rglProximity_map_point()
    {
        for (int i = 0; i < m_num; i++)
        {
            void *block = m_buckets[i];
            if (block != nullptr)
                operator delete[](block);
        }
        if (m_buckets != nullptr)
            operator delete[](m_buckets);

        node *const end = reinterpret_cast<node *>(&m_list);
        node *e = m_list;
        if (e != end)
        {
            do
            {
                if (e->data != nullptr)
                    operator delete[](e->data);
                e = e->next;
            } while (e != end);

            node *p = m_list;
            while (p != end)
            {
                node *n = p->next;
                operator delete(p);
                p = n;
            }
        }
    }

    void *f_00;       // 0x00
    int m_num;        // 0x08 number of buckets in use
    void *f_10;       // 0x10
    void *f_18;       // 0x18
    void **m_buckets; // 0x20 bucket array
    void *f_28;       // 0x28
    node *m_list;     // 0x30 circular list head
};

class Agent;

// Instantiated by the game code that owns proximity maps.
template class rglProximity_map_point<Agent *>;

#endif