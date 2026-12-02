// Free (non-class) runtime helper functions for the rgl engine.

#include <cstdio>
#include <cstring>
#include <ctime>
#include <vector>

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

int rgl_intersect_bodies(rglBody_part const *a, rglBody_part const *b, int count, rglIntersection *out)
{
    int found = 0;
    rgl_intersect_parts(a, b, count, out, found);
    return found;
}
