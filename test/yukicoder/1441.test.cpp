#define PROBLEM "https://yukicoder.me/problems/no/1441"
#include "library/template.hpp"
#include "library/monoid/monoid_add.hpp"
#include "library/datastructure/splay_tree/splay_tree_monoid.hpp"

// 1: replace A[l, r) by its sum (one element), 2: sum of A[l, r)
void solve() {
    LL(N, Q);
    VT(long long, A, N);
    SplayTree_Monoid<Monoid_Add<long long>> ST;
    auto root = ST.new_node(A);
    For(Q) {
        LL(t, l, r);
        --l;
        if (t == 1) {
            // the node whose subtree is [l, r) becomes a leaf holding the sum
            ST.goto_between(root, l, r);
            root->l = nullptr;
            root->r = nullptr;
            root->x = root->prod;
            root->update();
            ST.splay(root, true);
        }
        if (t == 2) { print(ST.prod(root, l, r)); }
    }
}

signed main() {
    solve();
    return 0;
}
