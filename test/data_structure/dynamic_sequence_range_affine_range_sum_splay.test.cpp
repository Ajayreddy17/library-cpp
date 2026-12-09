#define PROBLEM "https://judge.yosupo.jp/problem/dynamic_sequence_range_affine_range_sum"
#include "library/template.hpp"
#include "library/acted_monoid/am_sum_affine.hpp"
#include "library/mod/modint.hpp"
#include "library/datastructure/splay_tree/splay_tree_actedmonoid.hpp"

using mint = modint998;

void solve() {
    INT(N, Q);
    using AM = ActedMonoid_Sum_Affine<mint>;
    SplayTree_ActedMonoid<AM> X;
    VT(mint, dat, N);
    auto root = X.new_node(dat);
    For(Q) {
        INT(t);
        if (t == 0) {
            INT(i, x);
            auto [a, b] = X.split(root, i);
            root = X.merge3(a, X.new_node(mint(x)), b);
        }
        if (t == 1) {
            INT(i);
            auto [a, b, c] = X.split3(root, i, i + 1);
            root = X.merge(a, c);
        }
        if (t == 2) {
            INT(L, R);
            X.reverse(root, L, R);
        }
        if (t == 3) {
            INT(L, R, b, c);
            X.apply(root, L, R, {mint(b), mint(c)});
        }
        if (t == 4) {
            INT(L, R);
            print(X.prod(root, L, R));
        }
    }
}

signed main() {
    solve();
    return 0;
}
