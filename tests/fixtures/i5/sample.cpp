// I5 comparator fixture. Linked as the "target"; recompiled with -D
// mutations to prove each class of difference is caught.
#include <cstdio>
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

__attribute__((noinline)) int helper_a(int x) { return x * 3 + 1; }
__attribute__((noinline)) int helper_b(int x) { return x * 5 - 2; }

static int table[8] = {1, 2, 3, 5, 8, 13, 21, 34};

int leaf_add(int a, int b) { return a + b * K; }                    // pure bytes
int call_one(int x) { return CALLEE(x) + 1; }                        // call reloc
void say(void) { std::puts(MSG); }                                   // .rodata.str + PLT
double scaled(double v) { return v * SCALE; }                        // .rodata.cst8
int bump(void) { return ++g_counter; }                               // named global
int lookup(unsigned i) { return table[i & 7]; }                      // local data
int pick(int s) {                                                    // jump table
    switch (s) {
    case 0: return helper_a(s);
    case 1: return helper_b(s) + 4;
    case 2: return 77;
    case 3: return g_counter;
    case 4: return 11;
    case 5: return helper_a(s + 9);
    default: return -1;
    }
}
int copy_name(char* dst) { std::strcpy(dst, MSG); return (int)std::strlen(dst); }

int main(int argc, char**) {
    say();
    return leaf_add(argc, 2) + call_one(argc) + (int)scaled(argc) + bump() + lookup(argc) + pick(argc)
        + copy_name(new char[64]);
}
