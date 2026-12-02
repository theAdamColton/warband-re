// I5 comparator fixture. Linked as the "target"; recompiled with -D
// mutations to prove each class of difference is caught.
#include <cstdio>
#include <cstdlib>
#include <cstring>

#ifndef K
#define K 7
#endif
#ifndef MSG
#define MSG "hello warband"
#endif
#ifndef CALLEE
#define CALLEE helper_a
#endif
#ifndef SCALE
#define SCALE 1.5
#endif

int g_counter = 3;

__attribute__((noinline)) int helper_a(int x)
{
    return x * 3 + 1;
}
__attribute__((noinline)) int helper_b(int x)
{
    return x * 5 - 2;
}

static int table[8] = {1, 2, 3, 5, 8, 13, 21, 34};

int leaf_add(int a, int b)
{
    return a + b * K;
} // pure bytes
int call_one(int x)
{
    return CALLEE(x) + 1;
} // call reloc
void say(void)
{
    std::puts(MSG);
} // .rodata.str + PLT
double scaled(double v)
{
    return v * SCALE;
} // .rodata.cst8
int bump(void)
{
    return ++g_counter;
} // named global
int lookup(unsigned i)
{
    return table[i & 7];
} // local data
int pick(int s)
{ // jump table
    switch (s)
    {
    case 0:
        return helper_a(s);
    case 1:
        return helper_b(s) + 4;
    case 2:
        return 77;
    case 3:
        return g_counter;
    case 4:
        return 11;
    case 5:
        return helper_a(s + 9);
    default:
        return -1;
    }
}
int copy_name(char *dst)
{
    std::strcpy(dst, MSG);
    return (int)std::strlen(dst);
}

int main(int argc, char **)
{
    say();
    return leaf_add(argc, 2) + call_one(argc) + (int)scaled(argc) + bump() + lookup(argc) + pick(argc) +
           copy_name(new char[64]);
}

// Same-section calls without relocations: GCC splits `reserve` into a guard
// plus reserve.part.0 (tail-jumped), and `twice` is a static with two callers.
#ifndef GROW
#define GROW 2
#endif
struct Buf
{
    char *data;
    unsigned cap;
};
void *grow_to(void *p, unsigned n);
void reserve(Buf *b, unsigned n)
{
    if (n == 0)
        return;
    if (b->cap < n + 1)
    {
        unsigned c = b->cap * GROW + 16;
        b->data = (char *)grow_to(b->data, c < n + 1 ? n + 1 : c);
        b->cap = c;
    }
}
void push(Buf *b, char ch)
{
    reserve(b, b->cap + 1);
    b->data[0] = ch;
}
static int twice(int x)
{
    if (x > 100)
        return helper_a(x) * 2 + helper_b(x);
    return x + K * 3;
}
int use_twice_a(int x)
{
    return twice(x) + twice(x + 1);
}
int use_twice_b(int x)
{
    return twice(x * 7);
}
void *grow_to(void *p, unsigned n)
{
    return std::realloc(p, n);
}

// Plain defined static (not a .part/.isra clone): called directly from the same section.
#ifndef STATIC_K
#define STATIC_K 3
#endif
__attribute__((noinline)) static int local_mul(int x)
{
    return x * STATIC_K + 1;
}
int use_local(int x)
{
    return local_mul(x) + local_mul(x + 2);
}
