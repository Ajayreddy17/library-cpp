#define PROBLEM "https://judge.yosupo.jp/problem/range_reverse_range_sum"
#include "library/template.hpp"
#include "library/monoid/monoid_add.hpp"
#include "library/datastructure/splay_tree/splay_tree_commutative_monoid.hpp"

void solve() {
    LL(N, Q);
    VT(long long, A, N);
    SplayTree_Commutative_Monoid<Monoid_Add<long long>> ST;
    auto root = ST.new_node(A);
    For(Q) {
        LL(t, L, R);
        if (t == 0) {
            ST.reverse(root, L, R);
        } else {
            print(ST.prod(root, L, R));
        }
    }
}

signed main() {
    solve();
    return 0;
}
