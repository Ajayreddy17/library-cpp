#ifndef AJAY_ENUMERATE_PERMUTATION
#define AJAY_ENUMERATE_PERMUTATION

#include "library/util/call_with_end.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/enumerate/permutation.hpp
// f(A) or f(A, end) for every permutation A of 0..N-1, lexicographic order
template <typename F>
void enumerate_permutation(int N, F f) {
    bool end = false;
    vector<int> A(N);
    For(i, N) A[i] = i;
    do {
        call_with_end(f, end, A);
        if (end) break;
    } while (next_permutation(A.begin(), A.end()));
}
} // namespace mitsuha
#endif // AJAY_ENUMERATE_PERMUTATION
