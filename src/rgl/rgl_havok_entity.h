// Common Havok entity base used by both the physics manager header and the
// fuller Havok stub header.

#ifndef WBRE_RGL_HAVOK_ENTITY_H
#define WBRE_RGL_HAVOK_ENTITY_H

class hkpEntity
{
  public:
    bool isActive() const;
    void activate();
};

#endif
