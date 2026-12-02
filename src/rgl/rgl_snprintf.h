// rgl_snprintf: snprintf that always NUL-terminates on encoding errors.
// Weak in the target (inline in a header); variadic, so never inlined.

#ifndef WBRE_RGL_SNPRINTF_H
#define WBRE_RGL_SNPRINTF_H

#include <cstdarg>
#include <cstdio>

inline int rgl_snprintf(char *buf, unsigned long size, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int r = vsnprintf(buf, size, fmt, ap);
    va_end(ap);
    if (r < 0)
        buf[size - 1] = 0;
    return r;
}

#endif
