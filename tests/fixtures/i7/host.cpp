// I7 hermetic host: a non-PIE -rdynamic exe shaped like the game.
#include <cstdio>
#include <cstdlib>

int __attribute__((noinline)) answer(int x)
{
    return (x * 31) ^ ((x >> 3) + 17);
}

int __attribute__((noinline)) tiny(int x)
{
    return x;
}

int main(int argc, char **)
{
    int s = 0;
    for (int i = 0; i < 3; i++)
        s += answer(argc + i) + tiny(i);
    std::printf("%d\n", s);
    return 0;
}
