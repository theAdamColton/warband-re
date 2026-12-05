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

// A function compiled into libwbre but not hooked (WBRE_WIP, or reaching unresolved symbols): calls to our
// copy from hooked code must run the target's original, so our copy is patched to jump there.
struct wbre_forward
{
    unsigned long addr;   // entry of the original function in the target
    void *fn;             // our (unused) copy, overwritten with a jump to addr
    unsigned int fn_size; // bytes available for the jump
    const char *symbol;
};

extern const wbre_hook wbre_hooks[];
extern const unsigned int wbre_hook_count;
extern const wbre_forward wbre_forwards[];
extern const unsigned int wbre_forward_count;

#endif
