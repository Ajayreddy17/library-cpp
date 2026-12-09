#ifndef AJAY_POWER_PROJECTION_OF_SPS
#define AJAY_POWER_PROJECTION_OF_SPS

#include "library/setfunc/subset_convolution.hpp"
#include "library/poly/convolution.hpp"
#include "library/mod/modint_common.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/setfunc/power_projection_of_sps.hpp
// transpose of the linear map a -> subset_convolution(a, s), applied to x
template <typename mint, int LIM>
vector<mint> transposed_subset_convolution(vector<mint> s, vector<mint> x) {
    reverse(x.begin(), x.end());
    x = subset_convolution<mint, LIM>(x, s);
    reverse(x.begin(), x.end());
    return x;
}

// sum_i wt[i] (s^k / k!)[i] for k = 0, ..., N; s[0] = 0
template <typename mint, int LIM>
vector<mint> power_projection_of_sps_egf(vector<mint> wt, vector<mint>& s) {
    const int N = msb(len(s));
    assert(len(s) == (1 << N) && len(wt) == (1 << N) && s[0] == mint(0));
    vector<mint> y(N + 1);
    y[0] = wt[0];
    auto& dp = wt;
    For(i, N) {
        vector<mint> newdp(1 << (N - 1 - i));
        For(j, N - i) {
            vector<mint> a = {s.begin() + (1 << j), s.begin() + (2 << j)};
            vector<mint> b = {dp.begin() + (1 << j), dp.begin() + (2 << j)};
            b = transposed_subset_convolution<mint, LIM>(a, b);
            For(k, len(b)) newdp[k] += b[k];
        }
        swap(dp, newdp);
        y[1 + i] = dp[0];
    }
    return y;
}

// sum_i wt[i] (s^k)[i] for k = 0, ..., M - 1
template <typename mint, int LIM>
vector<mint> power_projection_of_sps(vector<mint> wt, vector<mint> s, int M) {
    const int N = msb(len(s));
    assert(len(s) == (1 << N) && len(wt) == (1 << N));
    mint c = s[0];
    s[0] -= c;
    vector<mint> x = power_projection_of_sps_egf<mint, LIM>(wt, s);
    vector<mint> g(M);
    mint pow = 1;
    For(i, M) { g[i] = pow * fact_inv<mint>(i), pow *= c; }
    x = convolution<mint>(x, g);
    x.resize(M);
    For(i, M) x[i] *= fact<mint>(i);
    return x;
}
} // namespace mitsuha
#endif // AJAY_POWER_PROJECTION_OF_SPS
