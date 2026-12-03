// rglList: an intrusive chunk-allocated list.

#ifndef WBRE_RGL_LIST_H
#define WBRE_RGL_LIST_H

#include <cstring>
#include <list>

#include "rgl_ai_mesh.h"

template <class T> class rglList
{
  public:
    struct pool
    {
        std::list<T *> pages; // 0x00
        int page_size;        // 0x18
        T *free;              // 0x20
    };

    T *push_back_new()
    {
        pool *p = m_pool;
        T *v;
        if (p->free)
        {
            v = p->free;
        }
        else
        {
            T *block = new T[p->page_size];
            p->pages.push_back(block);
            for (int i = 0; i < p->page_size - 1; i++)
                block[i].next = &block[i + 1];
            __builtin_memcpy(&v, &block, sizeof v);
            block[p->page_size - 1].next = 0;
        }
        p->free = v->next;
        v->clear();
        if (m_head)
        {
            m_tail->next = v;
            m_tail = v;
            ++m_count;
            return v;
        }
        m_head = v;
        m_tail = v;
        ++m_count;
        return v;
    }

  private:
    T *m_head;    // 0x00
    T *m_tail;    // 0x08
    pool *m_pool; // 0x10
    int m_count;  // 0x18
};

#endif
