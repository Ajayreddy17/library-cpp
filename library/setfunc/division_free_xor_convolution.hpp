#ifndef AJAY_DIVISION_FREE_XOR_CONVOLUTION
#define AJAY_DIVISION_FREE_XOR_CONVOLUTION

#include "library/poly/convolution.hpp"
#include "library/util/bit_utils.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/setfunc/division_free_xor_convolution.hpp
// xor convolution without dividing by len(a) (any commutative ring), https://uoj.ac/contest/103/problem/1015
template <typename T>
vector<T> division_free_xor_convolution(vector<T> a, vector<T> b) {
    int K = msb(len(a));
    int n = len(a);
    for (int i = 1; i != n; i <<= 1) {
        for (int j = 0; j != n; j += i << 1) {
            for (int k = 0; k != i; k++) {
                a[j + k] -= a[i + j + k];
                b[j + k] -= b[i + j + k];
            }
        }
    }
    vector<vector<T>> A(1 << K), B(1 << K);
    For(s, n) {
        int k = popcount(s);
        A[s].resize(k + 1);
        B[s].resize(k + 1);
        A[s][k] += a[s];
        B[s][k] += b[s];
    }
    for (int i = 1; i != n; i <<= 1) {
        for (int j = 0; j != n; j += i << 1) {
            for (int k = 0; k != i; k++) {
                int m = len(A[j + k]);
                For(d, m) A[i + j + k][d] += A[j + k][d];
                For(d, m) B[i + j + k][d] += B[j + k][d];
            }
        }
    }
    For(s, n) { A[s] = convolution(A[s], B[s]); }
    for (int i = 1; i != n; i <<= 1) {
        for (int j = 0; j != n; j += i << 1) {
            for (int k = 0; k != i; k++) {
                int m = len(A[j + k]);
                For(d, m) { A[i + j + k][d] -= A[j + k][d]; }
            }
        }
    }
    For(s, n) {
        int m = popcount(s);
        T x = 0;
        Frr(i, m, len(A[s])) { x = x + x + A[s][i]; }
        a[s] = x;
    }
    for (int i = 1; i != n; i <<= 1) {
        for (int j = 0; j != n; j += i << 1) {
            for (int k = 0; k != i; k++) {
                a[j + k] += a[i + j + k];
            }
        }
    }
    return a;
}
} // namespace mitsuha
#endif // AJAY_DIVISION_FREE_XOR_CONVOLUTION
