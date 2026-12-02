// neosmart event primitives: CreateEvent, DestroyEvent, ResetEvent, SetEvent,
// UnlockedWaitForEvent, WaitForEvent.

#include <assert.h>
#include <pthread.h>
#include <sys/time.h>

namespace neosmart
{
struct neosmart_event_t_
{
    bool f0_;
    pthread_cond_t cond;
    pthread_mutex_t mutex;
    unsigned char flag;
};

int UnlockedWaitForEvent(neosmart_event_t_ *e, unsigned long timeout);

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
