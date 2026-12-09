#ifndef AJAY_SPLAY_TREE_AS
#define AJAY_SPLAY_TREE_AS

#include "library/datastructure/splay_tree/splay_tree.hpp"

namespace mitsuha {
// Source: https://github.com/maspypy/library/blob/main/ds/splaytree/splaytree_acted_set.hpp
// values S with a lazy action A (no product); reverse is free
namespace SplayTreeNodes {
template <typename ActedSet>
struct Node_AS {
    using Monoid_A = typename ActedSet::Monoid_A;
    using A = typename ActedSet::A;
    using S = typename ActedSet::S;
    using value_type = S;
    using operator_type = A;
    using np = Node_AS *;

    np p, l, r;
    S x;
    A lazy;
    unsigned int size;
    bool rev;

    unsigned int lsize() { return (l ? l->size : 0); }
    static void new_node(np n, const S &x) {
        n->p = n->l = n->r = nullptr;
        n->x = x;
        n->lazy = Monoid_A::unit();
        n->size = 1;
        n->rev = 0;
    }

    void update() {
        size = 1;
        if (l) { size += l->size; }
        if (r) { size += r->size; }
    }

    void push() {
        if (lazy != Monoid_A::unit()) {
            if (l) { l->apply(lazy); }
            if (r) { r->apply(lazy); }
            lazy = Monoid_A::unit();
        }
        if (rev) {
            if (l) { l->rev ^= 1, swap(l->l, l->r); }
            if (r) { r->rev ^= 1, swap(r->l, r->r); }
            rev = 0;
        }
    }

    // Anything called other than update or push is assumed to be after the splay operation.
    // Therefore, it can be assumed that update and push have already been applied at that point
    S get() { return x; }
    void set(const S &xx) {
        x = xx;
        update();
    }
    void apply(const A &a) {
        x = ActedSet::act(x, a);
        lazy = Monoid_A::op(lazy, a);
    }
    void reverse() {
        swap(l, r);
        rev ^= 1;
    }
};
template <typename ActedSet>
using SplayTree_ActedSet = SplayTree<Node_AS<ActedSet>>;
} // namespace SplayTreeNodes

using SplayTreeNodes::SplayTree_ActedSet;
} // namespace mitsuha
#endif // AJAY_SPLAY_TREE_AS
