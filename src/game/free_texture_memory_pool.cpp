// Free functions: image loading memory pool (game category, defined out-of-line).

#include <map>
#include <vector>

#include "../rgl/rgl_gl_common.h"

rglCritical_section memory_pool_cs;
std::vector<unsigned char *> image_loading_memory_pool_elements;
std::map<unsigned char *, int> image_loading_memory_pool_sizes;
bool image_loading_memory_pool_ready;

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