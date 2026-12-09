#ifndef AJAY_ONLINE_SUBSET_ZETA
#define AJAY_ONLINE_SUBSET_ZETA

#include "library/enumerate/bits.hpp"
#include "library/util/bit_utils.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/setfunc/online/online_subset_zeta.hpp
// subset zeta with a[0], a[1], ... given one at a time
template <typename T>
struct Online_Subset_Zeta {
    int n;
    int p = 0;
    vector<T> A;
    Online_Subset_Zeta(int LOG) : n(LOG), A(1 << n) {}

    // set a[i] (i = number set so far), return zeta(a)[i]
    T set(int i, T a) {
        assert(p == i);
        T ans = assume(i, 0) + a;
        A[p++] = a;
        int K = lsb(p);
        for (int k = 0; k < K; ++k)
            for (int j = p - (1 << k); j < p; ++j) A[j] += A[j - (1 << k)];
        return ans;
    }

    // zeta(a)[i] if a[i] were ai, without setting it
    T assume(int i, T ai) {
        assert(p == i);
        T ans = ai;
        enumerate_all_bit<unsigned int>(i, [&](int j) -> void { ans += A[i - (1 << j)]; });
        return ans;
    }
};
} // namespace mitsuha
#endif // AJAY_ONLINE_SUBSET_ZETA
