#ifndef AJAY_SETFUNC_ZETA
#define AJAY_SETFUNC_ZETA

#include "library/setfunc/bitwise_transform.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/setfunc/zeta.hpp
// A[s] = sum of A[t] over supersets t of s
template <typename T>
void superset_zeta(vector<T>& A) {
    bitwise::bitwise_transform<bitwise::trans_type::superset_zeta>(A);
}

// inverse of superset_zeta
template <typename T>
void superset_mobius(vector<T>& A) {
    bitwise::bitwise_transform<bitwise::trans_type::superset_mobius>(A);
}

// A[s] = sum of A[t] over subsets t of s
template <typename T>
void subset_zeta(vector<T>& A) {
    bitwise::bitwise_transform<bitwise::trans_type::subset_zeta>(A);
}

// inverse of subset_zeta
template <typename T>
void subset_mobius(vector<T>& A) {
    bitwise::bitwise_transform<bitwise::trans_type::subset_mobius>(A);
}
} // namespace mitsuha
#endif // AJAY_SETFUNC_ZETA
