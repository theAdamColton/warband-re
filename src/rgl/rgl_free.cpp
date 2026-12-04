// Free (non-class) runtime helper functions for the rgl engine.

#include <cstdio>
#include <cstring>
#include <ctime>
#include <vector>

#include "rgl_body_part.h"
#include "rgl_gl_common.h"
#include "rgl_string.h"

static int rgl_cur_tick_no;

void rgl_scan_folder(rglString const &, rglString const &, bool, std::vector<rglString> &)
{
    rgl_get_thread_id();
}

void rgl_scan_folder_begins_with(rglString const &, rglString const &, rglString const &, bool,
                                 std::vector<rglString> &)
{
    rgl_get_thread_id();
}

void rgl_increment_cur_tick_no()
{
    rgl_cur_tick_no++;
}

void rgl_mem_copy(void *dest, void *src, int size)
{
    memcpy(dest, src, size);
}

long rgl_file_size(FILE *file)
{
    long cur = ftell(file);
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, (int)cur, SEEK_SET);
    return (int)size;
}

pthread_t rgl_begin_thread(void *(*start)(void *), unsigned int, void *arg)
{
    pthread_t tid;
    pthread_create(&tid, NULL, start, arg);
    return tid;
}

void rgl_wait_for_thread_exit(unsigned long tid)
{
    pthread_join(tid, NULL);
    struct timespec ts;
    ts.tv_sec = 0;
    ts.tv_nsec = 10000000;
    nanosleep(&ts, NULL);
}

struct rglIntersection;
class rglBody_part;
void rgl_intersect_parts(rglBody_part const *, rglBody_part const *, int, rglIntersection *, int &);
float rgl_distance_between_parts(rglBody_part const *, rglBody_part const *);

// A composite body's part array and count (rglComposite_body members at 0x50/0x58).
struct rglBody_part_view
{
    char pad_50[0x50];
    rglBody_part *const *parts;
    int part_count;
};

// body_type is the virtual slot just after the two destructor entries. The base
// class declares the slot only as a placeholder, so call it through the vtable.
typedef int (*rglBody_type_fn)(rglBody_part const *);

static inline int rgl_get_body_type(rglBody_part const *p)
{
    void *const *vtable = *reinterpret_cast<void *const *const *>(p);
    return reinterpret_cast<rglBody_type_fn>(vtable[2])(p);
}

float rgl_distance_between_bodies(rglBody_part const *a, rglBody_part const *b)
{
    rglBody_part_view const *va = reinterpret_cast<rglBody_part_view const *>(a);
    rglBody_part_view const *vb = reinterpret_cast<rglBody_part_view const *>(b);
    float best = 100000000.0f;
    if (rgl_get_body_type(a) == 3)
    {
        if (rgl_get_body_type(b) == 3)
        {
            for (int i = 0; i < va->part_count; ++i)
            {
                for (int j = 0; j < vb->part_count; ++j)
                {
                    float d = rgl_distance_between_parts(va->parts[i], vb->parts[j]);
                    if (d < best)
                        best = d;
                }
            }
        }
        else
        {
            for (int i = 0; i < va->part_count; ++i)
            {
                float d = rgl_distance_between_parts(va->parts[i], b);
                if (d < best)
                    best = d;
            }
        }
    }
    else if (rgl_get_body_type(b) == 3)
    {
        for (int i = 0; i < vb->part_count; ++i)
        {
            float d = rgl_distance_between_parts(a, vb->parts[i]);
            if (d < best)
                best = d;
        }
    }
    else
    {
        float d = rgl_distance_between_parts(a, b);
        if (d < best)
            best = d;
    }
    return best;
}

int rgl_intersect_bodies(rglBody_part const *a, rglBody_part const *b, int count, rglIntersection *out)
{
    int found = 0;
    rgl_intersect_parts(a, b, count, out, found);
    return found;
}
