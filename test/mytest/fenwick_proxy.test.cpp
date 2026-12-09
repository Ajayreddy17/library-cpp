#define PROBLEM "https://judge.yosupo.jp/problem/aplusb"
#include "library/template.hpp"

#include "library/random/base.hpp"
#include "library/mod/modint.hpp"
#include "library/monoid/monoid_add.hpp"
#include "library/monoid/monoid_xor.hpp"
#include "library/datastructure/fenwick_tree/fenwicktree.hpp"

// ft[i] proxy: modint compiles without %=, every operator matches a plain array,
// and = / -= follow the group (xor), not arithmetic
using mint = modint998;

void test_modint() {
    int n = 50;
    vector<mint> A(n);
    FenwickTree<Monoid_Add<mint>> ft(n);
    For(1000) {
        int i = RNG(0, n), op = RNG(0, 6);
        mint x = RNG(0, 1000);
        if (op == 0) A[i] = x, ft[i] = x;
        if (op == 1) A[i] += x, ft[i] += x;
        if (op == 2) A[i] -= x, ft[i] -= x;
        if (op == 3) A[i] *= x, ft[i] *= x;
        if (op == 4 && x != 0) A[i] /= x, ft[i] /= x;
        if (op == 5) A[i] += 1, ++ft[i];
        int j = RNG(0, n);
        assert(mint(ft[j]) == A[j]);
    }
}

void test_ll() {
    int n = 50;
    vector<long long> A(n);
    FenwickTree<Monoid_Add<long long>> ft(n);
    For(1000) {
        int i = RNG(0, n), j = RNG(0, n), op = RNG(0, 8);
        long long x = RNG(1, 100);
        if (op == 0) A[i] = x, ft[i] = x;
        if (op == 1) A[i] += x, ft[i] += x;
        if (op == 2) A[i] -= x, ft[i] -= x;
        if (op == 3) A[i] *= x, ft[i] *= x;
        if (op == 4) A[i] /= x, ft[i] /= x;
        if (op == 5) A[i] %= x, ft[i] %= x;
        if (op == 6) --A[i], --ft[i];
        if (op == 7) A[i] = A[j], ft[i] = ft[j];
        For(k, n) assert(ft[k] == A[k]);
        assert(ft.prod(0, n) == accumulate(A.begin(), A.end(), 0LL));
    }
}

void test_xor() {
    int n = 50;
    vector<int> A(n);
    FenwickTree<Monoid_Xor<int>> ft(n);
    For(1000) {
        int i = RNG(0, n), x = RNG(0, 1 << 20), op = RNG(0, 3);
        if (op == 0) A[i] = x, ft[i] = x;
        if (op == 1) A[i] ^= x, ft[i] += x; // += is op: xor
        if (op == 2) A[i] ^= x, ft[i] -= x; // -= is op with the inverse: xor too
        For(k, n) assert(ft[k] == A[k]);
    }
}

void test() {
    test_modint();
    test_ll();
    test_xor();
}

void solve() {
    int a, b;
    cin >> a >> b;
    cout << a + b << "\n";
}

signed main() {
    test();
    solve();
    return 0;
}
