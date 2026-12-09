#define PROBLEM "https://judge.yosupo.jp/problem/dynamic_sequence_range_affine_range_sum"
#include "library/template.hpp"
#include "library/acted_monoid/am_sum_affine.hpp"
#include "library/mod/modint.hpp"
#include "library/datastructure/splay_tree/splay_sequence.hpp"

using mint = modint998;

void solve() {
    INT(N, Q);
    VT(mint, A, N);
    SplaySequence_ActedMonoid<ActedMonoid_Sum_Affine<mint>> S(A);
    For(Q) {
        INT(t);
        if (t == 0) {
            INT(i, x);
            S.insert(i, mint(x));
        }
        if (t == 1) {
            INT(i);
            S.erase(i);
        }
        if (t == 2) {
            INT(l, r);
            S.reverse(l, r);
        }
        if (t == 3) {
            INT(l, r, b, c);
            S.apply(l, r, {mint(b), mint(c)});
        }
        if (t == 4) {
            INT(l, r);
            print(S.prod(l, r));
        }
    }
}

signed main() {
    solve();
    return 0;
}
