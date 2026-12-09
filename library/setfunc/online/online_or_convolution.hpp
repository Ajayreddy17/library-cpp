#ifndef AJAY_ONLINE_OR_CONVOLUTION
#define AJAY_ONLINE_OR_CONVOLUTION

#include "library/setfunc/online/online_subset_zeta.hpp"
#include "library/setfunc/online/online_subset_mobius.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/setfunc/online/online_or_convolution.hpp
// or convolution with a[i], b[i] given one index at a time
template <typename T>
struct Online_Or_Convolution {
    Online_Subset_Zeta<T> X1, X2;
    Online_Subset_Mobius<T> Y;
    Online_Or_Convolution(int LOG) : X1(LOG), X2(LOG), Y(LOG) {}
    // set a[i], b[i], return (a or-conv b)[i]
    T set(int i, T ai, T bi) { return Y.set(i, X1.set(i, ai) * X2.set(i, bi)); }
    // (a or-conv b)[i] if a[i], b[i] were ai, bi, without setting them
    T assume(int i, T ai, T bi) { return Y.assume(i, X1.assume(i, ai) * X2.assume(i, bi)); }
};
} // namespace mitsuha
#endif // AJAY_ONLINE_OR_CONVOLUTION
