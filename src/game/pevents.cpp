// neosmart event primitives: CreateEvent, DestroyEvent, ResetEvent, SetEvent,
// UnlockedWaitForEvent, WaitForEvent.

#include <assert.h>
#include <pthread.h>
#include <sys/time.h>

namespace neosmart
{
struct neosmart_event_t_
{
    char f0_;
    pthread_cond_t cond;
    pthread_mutex_t mutex;
    bool flag;
};

namespace
{
const unsigned long k_infinite = 0xffffffffffffffffUL;
}

// WBRE_EQUIV _ZN8neosmart20UnlockedWaitForEventEPNS_17neosmart_event_t_Em: identical except one
// phi-materialising `xor eax,eax` in the already-signalled block is scheduled after the f0_ check
// instead of before it (pure instruction-scheduling codegen diff).
int UnlockedWaitForEvent(neosmart_event_t_ *e, unsigned long timeout)
{
    int result = 0;
    struct timespec ts;
    if (!e->flag)
    {
        if (timeout == 0)
            return 0x6e;
        if (timeout != k_infinite)
        {
            struct timeval tv;
            gettimeofday(&tv, 0);
            unsigned long long total_ns = (unsigned long long)tv.tv_sec * 1000000000ULL +
                                          (unsigned long long)tv.tv_usec * 1000ULL + timeout * 1000000ULL;
            ts.tv_sec = total_ns / 1000000000ULL;
            ts.tv_nsec = total_ns % 1000000000ULL;
        }
        do
        {
            if (timeout == k_infinite)
                result = pthread_cond_wait(&e->cond, &e->mutex);
            else
                result = pthread_cond_timedwait(&e->cond, &e->mutex, &ts);
            if (result != 0)
                return result;
        } while (!e->flag);
    }
    else
    {
        result = 0;
    }
    if (e->f0_)
        e->flag = 0;
    return result;
}

int SetEvent(neosmart_event_t_ *e)
{
    int result = pthread_mutex_lock(&e->mutex);
    if (result != 0)
        __assert_fail("result == 0", "/home/taleworlds/Develop/MBExp/Program/src/pevents.cpp", 0x170,
                      "int neosmart::SetEvent(neosmart::neosmart_event_t)");
    e->flag = 1;
    if (e->f0_ != 0)
    {
        result = pthread_mutex_unlock(&e->mutex);
        if (result != 0)
            __assert_fail("result == 0", "/home/taleworlds/Develop/MBExp/Program/src/pevents.cpp", 0x1b3,
                          "int neosmart::SetEvent(neosmart::neosmart_event_t)");
        result = pthread_cond_signal(&e->cond);
        if (result != 0)
            __assert_fail("result == 0", "/home/taleworlds/Develop/MBExp/Program/src/pevents.cpp", 0x1b6,
                          "int neosmart::SetEvent(neosmart::neosmart_event_t)");
    }
    else
    {
        result = pthread_mutex_unlock(&e->mutex);
        if (result != 0)
            __assert_fail("result == 0", "/home/taleworlds/Develop/MBExp/Program/src/pevents.cpp", 0x1ee,
                          "int neosmart::SetEvent(neosmart::neosmart_event_t)");
        result = pthread_cond_broadcast(&e->cond);
        if (result != 0)
            __assert_fail("result == 0", "/home/taleworlds/Develop/MBExp/Program/src/pevents.cpp", 0x1f1,
                          "int neosmart::SetEvent(neosmart::neosmart_event_t)");
    }
    return 0;
}

neosmart_event_t_ *CreateEvent(bool manualReset, bool initialSet)
{
    neosmart_event_t_ *e = reinterpret_cast<neosmart_event_t_ *>(::operator new(0x68));
    int result = pthread_cond_init(&e->cond, nullptr);
    if (result != 0)
        __assert_fail("result == 0", "/home/taleworlds/Develop/MBExp/Program/src/pevents.cpp", 0x6b,
                      "neosmart::neosmart_event_t_* neosmart::CreateEvent(bool, bool)");
    result = pthread_mutex_init(&e->mutex, nullptr);
    if (result != 0)
        __assert_fail("result == 0", "/home/taleworlds/Develop/MBExp/Program/src/pevents.cpp", 0x6e,
                      "neosmart::neosmart_event_t_* neosmart::CreateEvent(bool, bool)");
    e->flag = 0;
    e->f0_ = !manualReset;
    if (initialSet)
    {
        result = SetEvent(e);
        if (result != 0)
            __assert_fail("result == 0", "/home/taleworlds/Develop/MBExp/Program/src/pevents.cpp", 0x76,
                          "neosmart::neosmart_event_t_* neosmart::CreateEvent(bool, bool)");
    }
    return e;
}

int DestroyEvent(neosmart_event_t_ *e)
{
    int result = pthread_cond_destroy(&e->cond);
    if (result != 0)
        __assert_fail("result == 0", "/home/taleworlds/Develop/MBExp/Program/src/pevents.cpp", 0x163,
                      "int neosmart::DestroyEvent(neosmart::neosmart_event_t)");
    result = pthread_mutex_destroy(&e->mutex);
    if (result != 0)
        __assert_fail("result == 0", "/home/taleworlds/Develop/MBExp/Program/src/pevents.cpp", 0x166,
                      "int neosmart::DestroyEvent(neosmart::neosmart_event_t)");
    delete e;
    return 0;
}

int ResetEvent(neosmart_event_t_ *e)
{
    int result = pthread_mutex_lock(&e->mutex);
    if (result != 0)
        __assert_fail("result == 0", "/home/taleworlds/Develop/MBExp/Program/src/pevents.cpp", 0x1fa,
                      "int neosmart::ResetEvent(neosmart::neosmart_event_t)");
    e->flag = 0;
    result = pthread_mutex_unlock(&e->mutex);
    if (result != 0)
        __assert_fail("result == 0", "/home/taleworlds/Develop/MBExp/Program/src/pevents.cpp", 0x1ff,
                      "int neosmart::ResetEvent(neosmart::neosmart_event_t)");
    return 0;
}

int WaitForEvent(neosmart_event_t_ *e, unsigned long timeout)
{
    int tempResult;
    if (timeout == 0)
    {
        tempResult = pthread_mutex_trylock(&e->mutex);
        if (tempResult == 0x10)
            return 0x6e;
    }
    else
    {
        tempResult = pthread_mutex_lock(&e->mutex);
    }
    if (tempResult != 0)
        __assert_fail("tempResult == 0", "/home/taleworlds/Develop/MBExp/Program/src/pevents.cpp", 0xc4,
                      "int neosmart::WaitForEvent(neosmart::neosmart_event_t, uint64_t)");
    int result = UnlockedWaitForEvent(e, timeout);
    tempResult = pthread_mutex_unlock(&e->mutex);
    if (tempResult != 0)
        __assert_fail("tempResult == 0", "/home/taleworlds/Develop/MBExp/Program/src/pevents.cpp", 0xc9,
                      "int neosmart::WaitForEvent(neosmart::neosmart_event_t, uint64_t)");
    return result;
}

} // namespace neosmart
