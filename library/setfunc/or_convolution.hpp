#ifndef AJAY_OR_CONVOLUTION
#define AJAY_OR_CONVOLUTION

#include "library/setfunc/zeta.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/setfunc/or_convolution.hpp
// C[k] = sum of A[i] B[j] over i | j = k
template <typename T>
vector<T> or_convolution(vector<T> A, vector<T> B) {
    subset_zeta(A);
    subset_zeta(B);
    For(i, len(A)) A[i] *= B[i];
    subset_mobius(A);
    return A;
}
} // namespace mitsuha
#endif // AJAY_OR_CONVOLUTION
