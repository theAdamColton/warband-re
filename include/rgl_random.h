// The engine's random number generator: the MSVC rand() LCG on a global seed.

#ifndef WBRE_RGL_RANDOM_H
#define WBRE_RGL_RANDOM_H

extern unsigned int vc_rand_seed;

// Next value in 0..0x7fff.
inline int vc_rand()
{
    vc_rand_seed = vc_rand_seed * 214013 + 2531011;
    return (vc_rand_seed >> 16) & 0x7fff;
}

#endif
