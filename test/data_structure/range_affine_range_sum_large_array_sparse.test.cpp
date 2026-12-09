#define PROBLEM "https://judge.yosupo.jp/problem/range_affine_range_sum_large_array"
#include <library/template.hpp>
#include <library/mod/modint.hpp>
#include <library/acted_monoid/am_sum_affine.hpp>
#include <library/datastructure/segment_tree/dynamic_lazy_segtree_sparse.hpp>

using mint = modint998;
using AM = ActedMonoid_Sum_Affine<mint>;

void solve() {
    LL(N, Q);
    Dynamic_Lazy_SegTree_Sparse<AM, false> seg(0, N);
    using np = decltype(seg)::np;
    np root = seg.new_root();
    For(Q) {
        INT(t, l, r);
        if (t == 0) {
            mint b, c;
            read(b, c);
            root = seg.apply(root, l, r, {b, c});
        } else {
            print(seg.prod(root, l, r));
        }
    }
}

signed main() {
    solve();
    return 0;
}
