#ifndef AJAY_AND_CONVOLUTION
#define AJAY_AND_CONVOLUTION

#include "library/setfunc/zeta.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/setfunc/and_convolution.hpp
// C[k] = sum of A[i] B[j] over i & j = k
template <typename T>
vector<T> and_convolution(vector<T> A, vector<T> B) {
    superset_zeta(A);
    superset_zeta(B);
    For(i, len(A)) A[i] *= B[i];
    superset_mobius(A);
    return A;
}
} // namespace mitsuha
#endif // AJAY_AND_CONVOLUTION
