// CCallback: polymorphic callback dispatcher used by Steam achievement/stats
// handlers. The Run methods tail-call into a target computed from stored
// dispatch fields.

#ifndef WBRE_CALLBACK_H
#define WBRE_CALLBACK_H

#include <cstddef>
#include <cstdint>

extern "C" void SteamAPI_RegisterCallback(void *p, int callback_id);
extern "C" void SteamAPI_UnregisterCallback(void *p);

// Steam callback payload structures.

// Steam packs callback structs to 4 bytes on Linux.
#pragma pack(push, 4)
struct UserAchievementStored_t
{
    uint64_t m_nGameID;              // 0x00
    bool m_bGroupAchievement;        // 0x08
    char m_rgchAchievementName[128]; // 0x09
    uint32_t m_nCurProgress;         // 0x8c
    uint32_t m_nMaxProgress;         // 0x90
};

struct UserStatsReceived_t
{
    uint64_t m_nGameID;     // 0x00
    int32_t m_eResult;      // 0x08
    uint32_t m_unk;         // 0x0c
    uint32_t m_bits20 : 20; // 0x10
    uint32_t m_bits4 : 4;   // 0x10
    uint32_t m_bits8 : 8;   // 0x10
};
struct UserStatsStored_t
{
    uint64_t m_nGameID; // 0x00
    int32_t m_eResult;  // 0x08
};
#pragma pack(pop)

class CCallbackBase
{
  protected:
    CCallbackBase()
    {
        m_registered = 0;
        m_callback_id = 0;
    }

    char m_registered; // 0x08
    int m_callback_id; // 0x0c
};

template <class T, class U, bool V> class CCallback : public CCallbackBase
{
  public:
    CCallback() {}

    CCallback(T *pObj, void (T::*func)(U *), int callback_id)
    {
        m_base = pObj;
        m_registered = V ? 2 : 0;
        m_target = reinterpret_cast<uint64_t &>(func);
        m_off = 0;
        SteamAPI_RegisterCallback(this, callback_id);
    }

    virtual void Run(void *a);
    virtual void Run(void *a, bool b, unsigned long long c);
    virtual size_t GetCallbackSizeBytes()
    {
        return sizeof(U);
    }

    ~CCallback()
    {
        if (m_registered & 1)
            SteamAPI_UnregisterCallback(this);
    }

  private:
    void *m_base;      // 0x10
    uint64_t m_target; // 0x18
    ptrdiff_t m_off;   // 0x20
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
