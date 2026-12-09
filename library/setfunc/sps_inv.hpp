#ifndef AJAY_SPS_INV
#define AJAY_SPS_INV

#include "library/setfunc/ranked_zeta.hpp"
#include "library/util/bit_utils.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/setfunc/sps_inv.hpp
// inverse of dp under subset convolution, dp[0] = 1
template <typename mint, int LIM>
vector<mint> sps_inv(vector<mint>& dp) {
    const int N = msb(len(dp));
    assert(len(dp) == (1 << N) && dp[0] == mint(1));
    auto RA = ranked_zeta<mint, LIM>(dp);
    array<mint, LIM + 1> g;
    For(s, 1 << N) {
        auto& f = RA[s];
        g[0] = 1;
        For(k, 1, N + 1) {
            g[k] = 0;
            For(i, k) g[k] -= g[i] * f[k - i];
        }
        RA[s] = g;
    }
    return ranked_mobius<mint, LIM>(RA);
}
} // namespace mitsuha
#endif // AJAY_SPS_INV
