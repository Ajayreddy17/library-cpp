#ifndef AJAY_NODE_POOL
#define AJAY_NODE_POOL

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/ds/node_pool.hpp
// Node allocator: chunks of CHUNK_SIZE slots plus a free list.
// reset() invalidates every node but keeps the chunks; chunks of a destroyed pool
// go to a global cache, so multi-test-case code reuses memory.
template <class Node>
struct Node_Pool {
    union Slot {
        Node node;
        Slot* next;

        Slot() {}
        ~Slot() {}
    };
    using np = Node*;

    static constexpr int CHUNK_SIZE = 1 << 12;

    vector<unique_ptr<Slot[]>> chunks;
    int chunk_id = 0;
    int pos = 0;
    Slot* free_head = nullptr;

    ~Node_Pool() {
        auto& cache = chunk_cache();
        for (auto& p : chunks) cache.emplace_back(std::move(p));
    }

    template <class... Args>
    np create(Args&&... args) {
        Slot* s = new_slot();
        return ::new (&s->node) Node(forward<Args>(args)...);
    }

    np clone(const np x) {
        assert(x);
        Slot* s = new_slot();
        return ::new (&s->node) Node(*x);
    }

    void destroy(np x) {
        if (!x) return;
        x->~Node();
        Slot* s = reinterpret_cast<Slot*>(x);
        s->next = free_head;
        free_head = s;
    }

    // invalidate all nodes; allocated chunks are kept for reuse
    void reset() {
        free_head = nullptr;
        chunk_id = 0;
        pos = 0;
    }

    int used() const { return chunk_id * CHUNK_SIZE + pos; }

private:
    static vector<unique_ptr<Slot[]>>& chunk_cache() {
        // never destroyed, so it outlives every static Node_Pool
        static auto* cache = new vector<unique_ptr<Slot[]>>();
        return *cache;
    }

    void alloc_chunk() {
        auto& cache = chunk_cache();
        if (cache.empty()) {
            chunks.emplace_back(make_unique<Slot[]>(CHUNK_SIZE));
        } else {
            chunks.emplace_back(std::move(cache.back()));
            cache.pop_back();
        }
    }

    Slot* new_slot() {
        if (free_head) {
            Slot* s = free_head;
            free_head = free_head->next;
            return s;
        }
        if (chunk_id == len(chunks)) alloc_chunk();
        Slot* s = &chunks[chunk_id][pos++];
        if (pos == CHUNK_SIZE) {
            ++chunk_id;
            pos = 0;
        }
        return s;
    }
};
} // namespace mitsuha
#endif // AJAY_NODE_POOL
