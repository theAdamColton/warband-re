// Common Havok entity base used by both the physics manager header and the
// fuller Havok stub header.

#ifndef WBRE_RGL_HAVOK_ENTITY_H
#define WBRE_RGL_HAVOK_ENTITY_H

class hkpEntity
{
  public:
    // The binary's isActive() leaves a raw byte in al and every caller tests it
    // with setne, so it is declared as a byte rather than a canonical bool.
    signed char isActive() const;
    void activate();
};

#endif
