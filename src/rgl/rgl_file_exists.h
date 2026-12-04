// Returns whether a named file exists. With `check_stat` true it stats the
// path (reporting true unless the only error is ENOENT); otherwise it opens
// the path case-insensitively and closes it, reporting whether the open
// succeeded.

#ifndef WBRE_RGL_FILE_EXISTS_H
#define WBRE_RGL_FILE_EXISTS_H

#include <cerrno>
#include <cstdio>
#include <sys/stat.h>

extern "C" _IO_FILE *fcaseopen(const char *name, const char *mode);

inline bool rgl_file_exists(const char *name, bool check_stat)
{
    if (check_stat)
    {
        struct stat st;
        if (stat(name, &st) == -1)
            return errno != ENOENT;
        return true;
    }
    _IO_FILE *f = fcaseopen(name, "r");
    if (f == 0)
        return false;
    fclose(f);
    return true;
}

#endif
