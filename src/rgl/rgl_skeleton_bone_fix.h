// Reconstructed rglSkeleton_bone_fix: a per-bone correction record kept in a
// std::vector<rglSkeleton_bone_fix>. The leading rglString is a name; three
// owned pointers (pinned to the disassembly at 0xe8/0x100/0x118) are freed
// explicitly in the destructor; everything else is pad.

#ifndef WBRE_RGL_SKELETON_BONE_FIX_H
#define WBRE_RGL_SKELETON_BONE_FIX_H

#include <new>

#include "rgl_string.h"

struct rglSkeleton_bone_fix
{
    rglString m_name; // 0x00
    char pad_[0xb8];  // 0x30
    void *m_at_0xe8;  // 0xe8
    char pad2_[0x10]; // 0xf0
    void *m_at_0x100; // 0x100
    char pad3_[0x10]; // 0x108
    void *m_at_0x118; // 0x118

    ~rglSkeleton_bone_fix()
    {
        if (m_at_0x118)
            ::operator delete(m_at_0x118);
        if (m_at_0x100)
            ::operator delete(m_at_0x100);
        if (m_at_0xe8)
            ::operator delete(m_at_0xe8);
    }
};

#endif
