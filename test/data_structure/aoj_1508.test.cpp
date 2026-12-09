#define PROBLEM "https://judge.u-aizu.ac.jp/onlinejudge/description.jsp?id=1508"
#include "library/template.hpp"
#include "library/monoid/monoid_min.hpp"
#include "library/datastructure/splay_tree/splay_tree_monoid.hpp"

// 0: cyclic shift of A[l, r] to the right, 1: min of A[l, r], 2: A[idx] = x
void solve() {
    LL(N, Q);
    VT(int, A, N);
    SplayTree_Monoid<Monoid_Min<int>> ST;
    auto root = ST.new_node(A);
    For(Q) {
        LL(t);
        if (t == 0) {
            LL(l, r);
            auto [a, b, c, d] = ST.split4(root, l, r, r + 1);
            root = ST.merge4(a, c, b, d);
        }
        if (t == 1) {
            LL(l, r);
            ++r;
            print(ST.prod(root, l, r));
        }
        if (t == 2) {
            LL(idx, x);
            ST.set(root, idx, x);
        }
    }
}

signed main() {
    solve();
    return 0;
}
