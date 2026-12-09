#ifndef AJAY_ENUMERATE_BITS
#define AJAY_ENUMERATE_BITS

#include "library/util/call_with_end.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/enumerate/bits.hpp
template <typename F>
void enumerate_bits_32(unsigned int s, F f) {
    while (s) {
        int i = __builtin_ctz(s);
        f(i);
        s ^= 1 << i;
    }
}

template <typename F>
void enumerate_bits_64(unsigned long long s, F f) {
    while (s) {
        int i = __builtin_ctzll(s);
        f(i);
        s ^= 1ULL << i;
    }
}

template <typename BS, typename F>
void enumerate_bits_bitset(BS& b, int L, int R, F f) {
    if (L >= (int)b.size()) return;
    int p = (b[L] ? L : b._Find_next(L));
    bool end = false;
    while (p < R) {
        call_with_end(f, end, p);
        if (end) break;
        p = b._Find_next(p);
    }
}

// f(i) or f(i, end) for each set bit i of s, ascending
template <typename UINT, typename F>
inline void enumerate_all_bit(UINT s, F&& f) {
    static_assert(is_unsigned<UINT>::value);
    bool end = false;
    while (s) {
        call_with_end(f, end, int(__builtin_ctzll(s)));
        if (end) break;
        s &= s - 1;
    }
}

// f(t) or f(t, end) for each nonempty submask t of s, descending; then t = 0 if inc_empty
template <typename UINT, bool inc_empty, typename F>
inline void enumerate_all_subset(UINT s, F&& f) {
    static_assert(is_unsigned<UINT>::value);
    bool end = false;
    for (UINT t = s; t; t = (t - 1) & s) {
        call_with_end(f, end, t);
        if (end) return;
    }
    if constexpr (inc_empty) call_with_end(f, end, UINT(0));
}
} // namespace mitsuha
#endif // AJAY_ENUMERATE_BITS