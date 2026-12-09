#ifndef AJAY_ALL_K_SUBSET
#define AJAY_ALL_K_SUBSET

#include "library/util/bit_utils.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/setfunc/all_k_subset.hpp
#ifdef LOCAL
#define AJAY_BMI2_TARGET
#else
#define AJAY_BMI2_TARGET __attribute__((target("bmi2")))
#endif
// range over the submasks of s with k set bits, ascending
template <typename UINT>
struct all_k_subset {
    static_assert(is_unsigned<UINT>::value);
    struct iter {
        const UINT n, k, s;
        UINT t;
        iter(UINT s, UINT k) : n(UINT(1) << popcount(s)), k(k), s(s), t(full_mask(k)) {}
        AJAY_BMI2_TARGET auto operator*() const { return _pdep_u64(t, s); }
        auto operator++() {
            if (k == 0) {
                t = UINT(-1);
            } else {
                UINT y = t + (-t & t);
                t = y | ((y ^ t) >> lsb(t << 2));
            }
        }
        auto operator!=(const iter) const { return t < n; }
    };
    UINT s, k;
    all_k_subset(UINT s, UINT k) : s(s), k(k) { assert(s != UINT(-1)); }
    auto begin() { return iter(s, k); }
    auto end() { return iter(0, 0); }
};
#undef AJAY_BMI2_TARGET

// range over the k-subsets of {0, ..., n - 1}, ascending
template <typename UINT>
auto all_nCk(int n, int k) {
    return all_k_subset<UINT>(full_mask(n), k);
}
} // namespace mitsuha
#endif // AJAY_ALL_K_SUBSET
