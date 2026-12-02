// Reconstructed MyRagdollCollisionListener: multiple inheritance with two base
// interfaces (primary at offset 0, secondary at offset 0x10). The D1
// destructor is trivial. A short at offset 0xa stores an allocation-size cookie
// (0xffff = default size 0x28).

#ifndef WBRE_MY_RAGDOLL_COLLISION_LISTENER_H
#define WBRE_MY_RAGDOLL_COLLISION_LISTENER_H

// WBRE_WIP _ZN26MyRagdollCollisionListenerD0Ev: compiler-generated deleting destructor uses standard operator delete; target uses TLS-based custom allocator

class MyRagdollCollisionListener_Base1
{
  public:
    virtual ~MyRagdollCollisionListener_Base1() {}
    char pad_8[2]; // 0x08
    short m_val;   // 0x0a
    char pad_c[4]; // 0x0c
};

class MyRagdollCollisionListener_Base2
{
  public:
    virtual ~MyRagdollCollisionListener_Base2() {}
};

class MyRagdollCollisionListener : public MyRagdollCollisionListener_Base1,
                                   public MyRagdollCollisionListener_Base2
{
  public:
    inline ~MyRagdollCollisionListener() {}

  private:
    char pad_18[0x28 - 0x18]; // 0x18 to end (0x28)
};

#endif
