// Free functions: utility stubs.

#include <cmath>
#include <cerrno>
#include <dirent.h>
#include <stdio.h>
#include <string>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#include <vector>

#include "../rgl/rgl_string.h"

extern "C" unsigned int SDL_GetTicks();

extern int script_error_flag; // 0x44df094
extern int casepath(const char *src, char *dst);

static unsigned char kbhit_initialized; // 0x44de560

void SAFE_RELEASE_Imp(void **);
void DXUtil_Trace(char *, ...);
void get_directories(std::string &, std::vector<std::string> &);
void get_agents(int *, int &, unsigned int);

void SAFE_RELEASE_Imp(void **) {}

void DXUtil_Trace(char *, ...) {}

void get_directories(std::string &, std::vector<std::string> &) {}

void get_agents(int *, int &, unsigned int) {}

unsigned int get_time()
{
    return SDL_GetTicks();
}

void putch(int c)
{
    putc(c, stdout);
}

FILE *TiXmlFOpen(const char *filename, const char *mode)
{
    return fopen(filename, mode);
}

void start_new_operation_block()
{
    script_error_flag = 0;
}

bool path_is_directory(const char *path)
{
    DIR *dir = opendir(path);
    if (!dir)
        return false;
    struct dirent *entry = readdir(dir);
    if (entry && entry->d_type == DT_DIR)
    {
        closedir(dir);
        return true;
    }
    closedir(dir);
    return false;
}

void casechdir(const char *path)
{
    char buf[0x808];
    if (path != nullptr && casepath(path, buf) != 0)
        chdir(buf);
    else
        errno = ENOENT;
}

float get_rotational_nearest(const float &a, const float &b, const float &c)
{
    float db = fabsf(b - a);
    if (db > 3.1415927f)
        db = 6.2831855f - db;
    float dc = fabsf(c - a);
    if (dc > 3.1415927f)
        dc = 6.2831855f - dc;
    return db < dc ? b : c;
}

extern "C" _IO_FILE *fcaseopen(const char *name, const char *mode)
{
    char buf[0x808];
    _IO_FILE *f = fopen(name, mode);
    if (!f && name)
    {
        if (casepath(name, buf))
            f = fopen(buf, mode);
    }
    return f;
}

int kbhit()
{
    if (!kbhit_initialized)
    {
        struct termios t;
        tcgetattr(0, &t);
        t.c_lflag &= ~ICANON;
        tcsetattr(0, 0, &t);
        setbuf(stdin, nullptr);
        kbhit_initialized = 1;
    }
    int count;
    ioctl(0, FIONREAD, &count);
    return count;
}

bool is_item_from_workshop(rglString name)
{
    rglString workshop("(Steam Workshop)");
    return name.search_string(workshop, 0) != -1;
}
