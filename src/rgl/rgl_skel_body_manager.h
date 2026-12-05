// Reconstructed rglSkel_body_manager: a body keeps a vector of body parts,
// each of which owns a vector of skeleton entries. An entry starts with a
// name; three owned pointers (pinned to the disassembly at 0xe8/0x100/0x118)
// are freed explicitly by its destructor; everything else is pad.

#ifndef WBRE_RGL_SKEL_BODY_MANAGER_H
#define WBRE_RGL_SKEL_BODY_MANAGER_H

#include <new>
#include <vector>

#include "rgl_string.h"

class rglSkel_body_manager
{
  public:
    struct entry
    {
        rglString m_name; // 0x00
        char pad_[0x50];  // 0x98
        void *m_at_0xe8;  // 0xe8
        char pad2_[0x10]; // 0xf0
        void *m_at_0x100; // 0x100
        char pad3_[0x10]; // 0x110
        void *m_at_0x118; // 0x118
        char pad4_[0x10]; // 0x120

        ~entry()
        {
            if (m_at_0x118)
                ::operator delete(m_at_0x118);
            if (m_at_0x100)
                ::operator delete(m_at_0x100);
            if (m_at_0xe8)
                ::operator delete(m_at_0xe8);
        }
    };

    struct body_part
    {
        rglString m_name;             // 0x00
        std::vector<entry> m_entries; // 0x98
    };

    std::vector<body_part> m_parts; // 0x00

    ~rglSkel_body_manager()
    {
        // The member vectors take care of their own elements and storage.
    }
};

#endif