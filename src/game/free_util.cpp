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

// Base64 alphabet; a TU-local std::string at 0x44de580 in the target, used by
// base64_encode/base64_decode. Its dynamic initializer is the second
// _M_construct call site in this TU, so GCC emits the shared out-of-line
// copy that DeleteDirectory calls (0xebafc0).
static std::string base64_alphabet("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/");

// WBRE_EQUIV _Z13base64_encodePKhj: same source/logic; GCC picks different register allocation (rbx/r12 vs rbp/r12), peels the input loop, and schedules the index computation differently
rglString base64_encode(unsigned char const *data, unsigned int len)
{
    rglString result;
    unsigned char block[3];
    int count = 0;
    unsigned char const *end = data + len;
    while (data != end)
    {
        block[count++] = *data++;
        if (count == 3)
        {
            unsigned char c[4];
            c[0] = block[0] >> 2;
            c[1] = ((block[0] & 3) << 4) | (block[1] >> 4);
            c[2] = ((block[1] & 0xf) << 2) | (block[2] >> 6);
            c[3] = block[2] & 0x3f;
            unsigned char const *p = c;
            while (p != c + 4)
                result.append(base64_alphabet[*p++]);
            count = 0;
        }
    }
    if (count != 0)
    {
        block[count] = 0;
        if (count < 2)
            block[2] = 0;
        unsigned char c[4];
        c[0] = block[0] >> 2;
        c[1] = ((block[0] & 3) << 4) | (block[1] >> 4);
        c[2] = ((block[1] & 0xf) << 2) | (block[2] >> 6);
        c[3] = block[2] & 0x3f;
        for (int i = 0; i < count; i++)
            result.append(base64_alphabet[c[i]]);
        while (count != 3)
        {
            result.append('=');
            count++;
        }
    }
    return result;
}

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

int DeleteDirectory(const std::string &path, bool)
{
    char buf[0x200] = {};
    DIR *dir = opendir(path.c_str());
    struct dirent *entry;
    while ((entry = readdir(dir)) != nullptr)
    {
        sprintf(buf, "%s/%s", path.c_str(), entry->d_name);
        if (path_is_directory(buf))
        {
            std::string sub(buf);
            DeleteDirectory(sub, true);
        }
        else
        {
            unlink(buf);
        }
    }
    closedir(dir);
    rmdir(path.c_str());
    return 0;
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

_IO_FILE *fcaseopen(const char *name, const char *mode)
{
    char buf[0x808];
    _IO_FILE *f = fopen(name, mode);
    if (!f)
    {
        if (name)
        {
            if (casepath(name, buf))
                f = fopen(buf, mode);
        }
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
