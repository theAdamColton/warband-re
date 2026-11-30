// Replacement for host.cpp's answer(): distinguishable result.
int answer(int x)
{
    return 1000 + x;
}

// tiny() is < 5 bytes: built, never hooked.
int tiny(int x)
{
    return x;
}
