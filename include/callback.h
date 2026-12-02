// CCallback: polymorphic callback dispatcher used by Steam achievement/stats
// handlers. The Run methods tail-call into a target computed from stored
// dispatch fields.

#ifndef WBRE_CALLBACK_H
#define WBRE_CALLBACK_H

#include <cstddef>
#include <cstdint>

// Steam callback payload structures.

struct UserAchievementStored_t
{
    uint32_t m_nGameID;
    int32_t m_bReserved1;
    int32_t m_eResult;
    int32_t m_bReserved2;
    int32_t m_nAchievementID;
    char m_pchDescription[128];
};

// Steam packs callback structs to 4 bytes on Linux.
#pragma pack(push, 4)
struct UserStatsReceived_t
{
    uint64_t m_nGameID;     // 0x00
    int32_t m_eResult;      // 0x08
    uint64_t m_steamIDUser; // 0x0c
};
#pragma pack(pop)

struct UserStatsStored_t
{
    int32_t m_nGameID;
    int32_t m_iStat;
    int32_t m_nValue;
};

template <class T, class U, bool V> class CCallback
{
  public:
    virtual void Run(void *a);
    virtual void Run(void *a, bool b, unsigned long long c);
    virtual size_t GetCallbackSizeBytes()
    {
        return sizeof(U);
    }

  private:
    T *m_obj;
    void *m_base;
    uint64_t m_target;
    ptrdiff_t m_off;
};

template <class T, class U, bool V> void CCallback<T, U, V>::Run(void *a)
{
    uint64_t fn = m_target;
    char *obj = (char *)m_base + m_off;
    if (fn & 1)
        fn = (uint64_t)(*(void **)((char *)(*(void ***)obj) + fn - 1));
    reinterpret_cast<void (*)(void *, void *)>(fn)(obj, a);
}

template <class T, class U, bool V> void CCallback<T, U, V>::Run(void *a, bool b, unsigned long long c)
{
    uint64_t fn = m_target;
    char *obj = (char *)m_base + m_off;
    if (fn & 1)
        fn = (uint64_t)(*(void **)((char *)(*(void ***)obj) + fn - 1));
    reinterpret_cast<void (*)(void *, void *)>(fn)(obj, a);
}

#endif
