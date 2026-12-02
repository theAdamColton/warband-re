// neosmart event primitives: DestroyEvent, ResetEvent, WaitForEvent.

#include <assert.h>
#include <pthread.h>

namespace neosmart
{
struct neosmart_event_t_
{
    unsigned long f0_;
    pthread_cond_t cond;
    pthread_mutex_t mutex;
    unsigned char flag;
};

int UnlockedWaitForEvent(neosmart_event_t_ *e, unsigned long timeout);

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
