// Replacement table shared by the loader and the generated hooks_table.cpp.
#ifndef WBRE_TABLE_H
#define WBRE_TABLE_H

struct wbre_hook
{
    unsigned long addr;       // entry of the original function in the target
    unsigned int size;        // its size (bytes available for the patch)
    void *fn;                 // our replacement
    unsigned int fn_size;     // its size, for crash attribution
    const char *name;         // demangled name, for logs
    const char *symbol;       // mangled name, for WBRE_ENABLE/WBRE_DISABLE
    unsigned char expect[16]; // original first bytes (min(size, 16)), checked before patching
};

extern const wbre_hook wbre_hooks[];
extern const unsigned int wbre_hook_count;

#endif
