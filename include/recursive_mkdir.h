// recursive_mkdir: create a directory tree from a '/'-separated path.

#ifndef WBRE_RECURSIVE_MKDIR_H
#define WBRE_RECURSIVE_MKDIR_H

#include <cerrno>
#include <cstring>

#include <sys/stat.h>
#include <sys/types.h>

extern "C" char *__strcpy_chk(char *dest, const char *src, unsigned long long size);
extern "C" char *__strcat_chk(char *dest, const char *src, unsigned long long size);

inline int recursive_mkdir(const char *path, unsigned int mode)
{
    char path_copy[260];
    __strcpy_chk(path_copy, path, 260);

    char mkdir_buf[260] = "";
    const char *sep = "/";
    char *token = strtok(path_copy, sep);
    while (token)
    {
        __strcat_chk(mkdir_buf, sep, 260);
        __strcat_chk(mkdir_buf, token, 260);
        mkdir(mkdir_buf, mode);
        (void)strerror(errno);
        token = strtok(NULL, sep);
    }

    return 0;
}

#endif