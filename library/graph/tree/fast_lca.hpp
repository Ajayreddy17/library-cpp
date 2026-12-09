#ifndef AJAY_FAST_LCA
#define AJAY_FAST_LCA

#include "library/graph/tree.hpp"
#include "library/monoid/monoid_min.hpp"
#include "library/datastructure/sparse_table/sparse_table.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/graph/fast_lca.hpp
template <typename TREE>
struct Fast_Lca {
    TREE& tree;
    // seg[i] = LID of the parent of V[i + 1]; for LID[a] < LID[b],
    // min over [LID[a], LID[b]) is LID[lca(a, b)]
    Sparse_Table<Monoid_Min<int>> seg;

    Fast_Lca(TREE& tree) : tree(tree) {
        seg.build(tree.N - 1, [&](int i) -> int { return tree.LID[tree.parent[tree.V[i + 1]]]; });
    }

    int dist(int a, int b) {
        int c = lca(a, b);
        return tree.depth[a] + tree.depth[b] - 2 * tree.depth[c];
    }

    using WT = typename TREE::WT;
    WT dist_weighted(int a, int b) {
        int c = lca(a, b);
        return tree.depth_weighted[a] + tree.depth_weighted[b] - WT(2) * tree.depth_weighted[c];
    }

    int lca(int a, int b) {
        if (a == b) return a;
        int l = tree.LID[a], r = tree.LID[b];
        if (l > r) swap(l, r);
        return tree.V[seg.prod(l, r)];
    }
};
} // namespace mitsuha
#endif // AJAY_FAST_LCA