#ifndef AJAY_HADAMARD
#define AJAY_HADAMARD

#include "library/setfunc/bitwise_transform.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/setfunc/hadamard.hpp
// A[j] = sum_i (-1)^popcount(i & j) A[i], not divided by len(A)
template <typename T>
void hadamard(vector<T>& A) {
    bitwise::bitwise_transform<bitwise::trans_type::hadamard>(A);
}
} // namespace mitsuha
#endif // AJAY_HADAMARD
