// I5 assert-tolerance fixture. Variants shift only what each test needs:
//   -DSHIFT     same code, assert on a different line       -> ASSERT_LINE
//   -DFILE_ALT  same line, different __FILE__ path          -> ASSERT_FILE
//   -DALT_EXPR  different assert expression text            -> MISMATCH
#include <assert.h>

// One #line after the conditional: lines skipped inside #if still count.
#if defined(SHIFT)
#define WBRE_LINE 500
#elif defined(FILE_ALT)
#define WBRE_LINE 100 "/home/someone/elsewhere/asserts.cpp"
#else
#define WBRE_LINE 100
#endif
#line WBRE_LINE
int checked(int x)
{
#ifdef ALT_EXPR
    assert(0 < x);
#else
    assert(x > 0);
#endif
    return x * 3;
}

int main(int argc, char **)
{
    return checked(argc);
}
