#ifndef AJAY_HASHSET
#define AJAY_HASHSET

#include "library/util/call_with_end.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/ds/hashset.hpp
template <typename KEY>
struct HashSet {
    static_assert(is_same_v<KEY, uint32_t> || is_same_v<KEY, uint64_t>);

    // n = expected number of keys (it grows when full)
    HashSet(uint32_t n = 0) { build(n); }
    void build(uint32_t n) {
        uint32_t k = 8;
        while (k < n * 2) k *= 2;
        cap = k / 2, mask = k - 1;
        key.resize(k), used.assign(k, 0);
    }

    // removes all keys but keeps the table size; build(0) to shrink
    void clear() {
        used.assign(len(used), 0);
        cap = (mask + 1) / 2;
    }
    int size() { return len(used) / 2 - cap; }

    int index(const KEY& k) {
        int i = 0;
        for (i = hash(k); used[i] && key[i] != k; i = (i + 1) & mask) {
        }
        return i;
    }

    // contains k
    bool operator[](const KEY& k) {
        int i = index(k);
        return used[i];
    }

    void insert(const KEY& k) {
        int i = index(k);
        if (used[i]) return;
        if (cap == 0) {
            extend();
            i = index(k);
        }
        used[i] = true;
        key[i] = k;
        --cap;
    }

    // f(key) or f(key, end), in table order
    template <typename F>
    void enumerate_all(F f) {
        bool end = false;
        For(i, len(used)) {
            if (used[i]) call_with_end(f, end, key[i]);
            if (end) break;
        }
    }

private:
    uint32_t cap, mask;
    vector<KEY> key;
    vector<bool> used;

    uint32_t hash(KEY x) {
        static const uint64_t FIXED_RANDOM =
                std::chrono::steady_clock::now().time_since_epoch().count();
        x += FIXED_RANDOM;
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9;
        x = (x ^ (x >> 27)) * 0x94d049bb133111eb;
        return (x ^ (x >> 31)) & mask;
    }

    void extend() {
        vector<KEY> dat;
        dat.reserve(len(used) / 2 - cap);
        For(i, len(used)) {
            if (used[i]) dat.emplace_back(key[i]);
        }
        build(2 * len(dat));
        for (auto& a : dat) (*this).insert(a);
    }
};
} // namespace mitsuha
#endif // AJAY_HASHSET
