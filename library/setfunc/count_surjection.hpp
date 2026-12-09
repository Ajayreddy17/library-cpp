#ifndef AJAY_COUNT_SURJECTION
#define AJAY_COUNT_SURJECTION

#include "library/mod/modint_common.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/setfunc/count_surjection.hpp
// number of surjections from an n-set onto an m-set
template <typename mint>
mint count_surjection(long long n, long long m) {
    if (n < m) return 0;
    mint res = 0;
    For(i, m + 1) {
        mint sgn = ((m - i) & 1 ? -1 : 1);
        res += mint(i).pow(n) * C<mint>(m, i) * sgn;
    }
    return res;
}
} // namespace mitsuha
#endif // AJAY_COUNT_SURJECTION
