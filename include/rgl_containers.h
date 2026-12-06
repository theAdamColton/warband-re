// Reconstructed rgl container templates (the parts the script interpreter
// uses). Out-of-line members exist in the binary as weak template instances
// and are only declared here until they are reconstructed.

#ifndef WBRE_RGL_CONTAINERS_H
#define WBRE_RGL_CONTAINERS_H

#include <cstddef>
#include <cstdint>
#include <new>
#include <vector>

void rgl_error(const char *fmt, ...);

class Agent;

// Header size before the first element in a rglStable_vector chunk.
template <class T> struct rgl_chunk_traits
{
    static const int header_size = 8;
};
template <> struct rgl_chunk_traits<Agent>
{
    static const int header_size = 16;
};

// Elements per chunk of a rglStable_vector.
static const int rgl_chunk_size = 16;

// Deletes every non-null element of a vector of owned pointers and nulls the
// slot (the vector keeps its size). Always inlined into its users.
template <class T> inline void rgl_delete_elements(std::vector<T *> &v)
{
    size_t i = 0;
    while (i < v.size())
    {
        if (v[i])
        {
            delete v[i];
            v[i] = 0;
        }
        i++;
    }
}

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

    const T &operator[](unsigned int id) const
    {
        return chunks[id >> 4][id & 15];
    }

    // Whether id addresses an allocated slot that is in use.
    bool is_valid(int id) const
    {
        if (id < 0 || id >= num_allocated)
            return false;
        if (!(*this)[id].valid)
            return false;
        return true;
    }

    // Advance id to the next slot in use (or to num when there is none).
    void next(int &id);

    // Id of a slot to fill: reuses a freed id when the vector has one, else
    // allocates a fresh chunk and takes the ids it just freed for recycling.
    // The slot is marked in use and its own constructor runs on it.
    int add_new()
    {
        if (free_ids.size() == 0)
        {
            char *mem = new char[rgl_chunk_traits<T>::header_size + rgl_chunk_size * sizeof(T)];
            *(int64_t *)mem = rgl_chunk_size;
            T *chunk = (T *)(mem + rgl_chunk_traits<T>::header_size);
            new ((void *)chunk) T[rgl_chunk_size];
            chunks.push_back(chunk);
            T *e = chunk;
            for (int i = 0; i < rgl_chunk_size; i++, e++)
            {
                e->valid = 0;
                e->no = num_allocated + i;
                free_ids.push_back(num_allocated + i);
            }
            num_allocated += rgl_chunk_size;
        }
        int id = free_ids.back();
        free_ids.pop_back();
        T &slot = (*this)[id];
        int &counter = *(int *)((char *)this + 0x3c);
        slot.f_10 = counter;
        counter++;
        slot.valid = 1;
        if (num <= id)
            num = id + 1;
        slot._rgl_construct_obj();
        return id;
    }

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

    ~rglStable_vector()
    {
        for (auto it = chunks.begin(); it < chunks.end(); ++it)
        {
            T *chunk = *it;
            if (chunk)
            {
                int64_t count = *(int64_t *)((char *)chunk - 8);
                char *end = (char *)chunk + (size_t)count * sizeof(T);
                while ((char *)chunk != end)
                {
                    end -= sizeof(T);
                    typedef void (*vfn)(void *);
                    void **vtable = *(void ***)end;
                    vfn fn = reinterpret_cast<vfn>(vtable[0]);
                    fn(end);
                }
                operator delete[]((char *)chunk - rgl_chunk_traits<T>::header_size);
            }
            *it = 0;
        }
        num = 0;
        num_allocated = 0;
        char *base = (char *)this;
        *(int *)(base + 0x3c) = 0;
        *(int *)(base + 0x38) = 0;
    }
};

// Id-addressed vector: a hash table from id to slot in front of the slot
// storage. Element ids are handed out by the vector; end_id is the id one past
// the last. 0x138f8 bytes.
template <class T> class rglHash_vector
{
  public:
    // Element for id; an id the table does not hold addresses slot -1.
    T &operator[](unsigned int id);

    // Id of the first element in use (end_id when there is none).
    int first()
    {
        if (items.num_allocated <= 0)
            return end_id;
        unsigned int id = 0;
        unsigned int count = (unsigned int)items.num_allocated;
        T *p = items.chunks[0];
        if (p->valid == 1)
            return p->id;
        for (;;)
        {
            ++id;
            if (count == id)
                return end_id;
            p = items.chunks[id >> 4] + (id & 15);
            if (p->valid == 1)
                return p->id;
        }
    }
    // Allocates a new chunk of 16 slots; defined elsewhere (weak, reconstructed
    // separately).
    void add_new_chunk();
    // Advance id to the next id in use.
    void next(int &id);

    // Destroys the chunk storage element by element and frees the chunk
    // array; the slot vectors only release their storage (the target does
    // not reset the counters, unlike rglStable_vector's destructor).
    ~rglHash_vector()
    {
        for (auto it = items.chunks.begin(); it < items.chunks.end(); ++it)
        {
            T *chunk = *it;
            if (chunk)
            {
                int64_t count = *(int64_t *)((char *)chunk - 8);
                char *end = (char *)chunk + (size_t)count * sizeof(T);
                while ((char *)chunk != end)
                {
                    end -= sizeof(T);
                    typedef void (*vfn)(void *);
                    void **vtable = *(void ***)end;
                    vfn fn = reinterpret_cast<vfn>(vtable[0]);
                    fn(end);
                }
                operator delete[]((char *)chunk - rgl_chunk_traits<T>::header_size);
            }
            *it = 0;
        }
    }

    // Whether id is a live element: looked up in the hash table (direct slot,
    // then id % 10007 probed in steps of 79, at most 1000 times).
    int is_valid(unsigned int id)
    {
        if (id >= (unsigned int)end_id)
            return 0;
        int h;
        if (id <= 10006 && hash_table[id].id == id)
            h = id;
        else
        {
            h = id % 10007;
            int tries = 0;
            while (hash_table[h].id != id && tries < 1000)
            {
                h = (h + 79) % 10007;
                tries++;
            }
            if (tries == 1000)
                return 0;
        }
        int index = hash_table[h].index;
        if (index < 0)
            return 0;
        return items[index].valid == 1;
    }

    struct Hash_entry
    {
        unsigned int id; // 0x0
        int index;       // 0x4 slot in items, -1 if none
    };
    Hash_entry hash_table[10007]; // 0x00000
    // Slot storage: layout-identical to rglStable_vector<T>, but the hash
    // vector's destructor destroys the chunks itself without the counter
    // resets, so it cannot reuse that class's destructor.
    struct Items
    {
        int num;                   // 0x138b8 one past the highest id handed out
        int num_allocated;         // 0x138bc slots backed by chunks
        std::vector<int> free_ids; // 0x138c0
        std::vector<T *> chunks;   // 0x138d8 16 elements each

        T &operator[](unsigned int id)
        {
            return chunks[id >> 4][id & 15];
        }
    };
    Items items; // 0x138b8
    int end_id;  // 0x138f0
};

// Not declared inline: callers keep the call (it is too big for the
// non-inline auto-inlining limit).
#ifndef WBRE_NO_HASH_VECTOR_OP_DEF
template <class T> T &rglHash_vector<T>::operator[](unsigned int id)
{
    if (id >= (unsigned int)end_id)
        rgl_error("Hash vector failed at index %d", id);
    int index;
    if (id <= 10006 && hash_table[id].id == id)
        index = hash_table[id].index;
    else
    {
        int h = id % 10007;
        int tries = 0;
        while (hash_table[h].id != id && tries < 1000)
        {
            h = (h + 79) % 10007;
            tries++;
        }
        if (tries < 1000)
            index = hash_table[h].index;
        else
            index = -1;
    }
    T *const *chunks = items.chunks.data();
    return chunks[index >> 4][index & 15];
}
#endif // WBRE_NO_HASH_VECTOR_OP_DEF

// Callers that must keep the out-of-line call to next() define this before
// including the header (the target TU emits a call, not an inline copy).
#ifndef WBRE_NO_HASH_VECTOR_NEXT_DEF
template <class T> void rglHash_vector<T>::next(int &id)
{
    unsigned int uid = id;
    int start;
    if (uid <= 10006u && hash_table[uid].id == id)
        start = hash_table[uid].index + 1;
    else
    {
        int h = uid % 10007;
        if (hash_table[h].id == id)
            start = hash_table[h].index + 1;
        else
        {
            int tries = 0;
            start = 0;
            while (tries != 1000)
            {
                h = (h + 79) % 10007;
                tries++;
                if (hash_table[h].id == id)
                {
                    start = (tries == 1000) ? 0 : hash_table[h].index + 1;
                    break;
                }
            }
        }
    }
    int i = start;
    for (; i < items.num_allocated; i++)
    {
        T &slot = items.chunks[(unsigned)i >> 4][i & 15];
        if (slot.valid == 1)
        {
            id = slot.id;
            return;
        }
    }
    id = end_id;
}
#endif // WBRE_NO_HASH_VECTOR_NEXT_DEF

#endif
