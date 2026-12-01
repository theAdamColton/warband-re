// Reconstructed rgl container templates (the parts the script interpreter
// uses). Out-of-line members exist in the binary as weak template instances
// and are only declared here until they are reconstructed.

#ifndef WBRE_RGL_CONTAINERS_H
#define WBRE_RGL_CONTAINERS_H

#include <vector>

// Slot vector whose elements never move: storage is a list of 16-element
// chunks, and an id addresses chunks[id >> 4][id & 15]. Elements carry an
// int `valid` flag for whether the slot is in use. 0x38 bytes.
template <class T> class rglStable_vector
{
  public:
    T &operator[](unsigned int id)
    {
        return chunks[id >> 4][id & 15];
    }

    // Whether id addresses an allocated slot that is in use.
    bool is_valid(int id)
    {
        if (id < 0 || id >= num_allocated)
            return false;
        if (!(*this)[id].valid)
            return false;
        return true;
    }

    // Advance id to the next slot in use (or to num when there is none).
    void next(int &id);

    // Id of the first slot in use (num when there is none).
    int first()
    {
        int id = 0;
        while (id < num && !(*this)[id].valid)
            id++;
        return id;
    }

    int num;                   // 0x00 one past the highest id handed out
    int num_allocated;         // 0x04 slots backed by chunks
    std::vector<int> free_ids; // 0x08
    std::vector<T *> chunks;   // 0x20 16 elements each
};

template <class T> void rglStable_vector<T>::next(int &id)
{
    id++;
    while (id < num && !(*this)[id].valid)
        id++;
}

// Id-addressed vector: a hash table from id to slot in front of the slot
// storage. Element ids are handed out by the vector; end_id is the id one past
// the last. 0x138f8 bytes.
template <class T> class rglHash_vector
{
  public:
    T &operator[](unsigned int id);

    // Id of the first element in use (end_id when there is none).
    int first();
    // Advance id to the next id in use.
    void next(int &id);

    void *hash_table[10007];   // 0x00000
    rglStable_vector<T> items; // 0x138b8
    int end_id;                // 0x138f0
};

#endif
