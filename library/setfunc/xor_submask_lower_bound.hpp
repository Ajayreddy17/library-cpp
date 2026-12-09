#ifndef AJAY_XOR_SUBMASK_LOWER_BOUND
#define AJAY_XOR_SUBMASK_LOWER_BOUND

#include "library/util/bit_utils.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/setfunc/xor_submask_lower_bound.hpp
// smallest b ^ t >= a over submasks t of S, UINT(-1) if none
template <typename UINT>
UINT xor_submask_lower_bound(UINT a, UINT b, UINT S) {
    b &= ~S;
    if (a <= b) return b;
    unsigned int c = b | S;
    if (a > c) return -1;
    unsigned int D = (a ^ b) & ~S;
    if (D == 0) return a;
    int k = msb(D);
    if ((b >> k) & 1) {
        b |= (a & S) & ~full_mask(k + 1);
        return b;
    }
    unsigned int X = S & ~a;
    X &= ~full_mask(k + 1);
    k = lsb(X);
    b |= (a & S) & ~full_mask(k + 1);
    b |= (unsigned int)(1) << k;
    assert(a <= b);
    return b;
}
} // namespace mitsuha
#endif // AJAY_XOR_SUBMASK_LOWER_BOUND
