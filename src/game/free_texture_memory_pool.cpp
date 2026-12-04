// Free functions: image loading memory pool (game category, defined out-of-line).

#include <map>
#include <vector>

#include "../rgl/rgl_gl_common.h"

rglCritical_section memory_pool_cs;
std::vector<unsigned char *> image_loading_memory_pool_elements;
std::map<unsigned char *, int> image_loading_memory_pool_sizes;
bool image_loading_memory_pool_ready;

void release_memory_to_pool(unsigned char *ptr);

namespace
{
struct MemoryPoolLock
{
    rglCritical_section &cs;
    MemoryPoolLock(rglCritical_section &c) : cs(c)
    {
        cs.enter(true);
    }
    ~MemoryPoolLock()
    {
        cs.leave(true);
    }
};
} // namespace

unsigned char *get_memory_from_pool(int size)
{
    MemoryPoolLock lock(memory_pool_cs);

    if (!image_loading_memory_pool_ready)
    {
        image_loading_memory_pool_ready = true;
        unsigned char *a = get_memory_from_pool(0x1000000);
        unsigned char *b = get_memory_from_pool(0x2000000);
        release_memory_to_pool(a);
        release_memory_to_pool(b);
    }

    for (std::vector<unsigned char *>::iterator it = image_loading_memory_pool_elements.begin();
         it != image_loading_memory_pool_elements.end(); ++it)
    {
        unsigned char *ptr = *it;
        if (image_loading_memory_pool_sizes[ptr] > size)
        {
            image_loading_memory_pool_elements.erase(it);
            return ptr;
        }
    }

    unsigned char *ptr = new unsigned char[size];
    image_loading_memory_pool_sizes[ptr] = size;
    return ptr;
}

void clear_image_loading_memory_pool()
{
    memory_pool_cs.enter(true);

    std::vector<unsigned char *>::iterator it = image_loading_memory_pool_elements.begin();
    while (it != image_loading_memory_pool_elements.end())
    {
        if (*it)
            delete[] *it;
        ++it;
    }
    image_loading_memory_pool_elements.clear();
    image_loading_memory_pool_sizes.clear();
    image_loading_memory_pool_ready = false;

    memory_pool_cs.leave(true);
}