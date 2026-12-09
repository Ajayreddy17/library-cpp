#ifndef AJAY_SPLAY_TREE_AM
#define AJAY_SPLAY_TREE_AM

#include "library/datastructure/splay_tree/splay_tree.hpp"

namespace mitsuha {
// Source: https://github.com/maspypy/library/blob/main/ds/splaytree/splaytree_acted_monoid.hpp
namespace SplayTreeNodes {
template <typename ActedMonoid>
struct Node_AM {
    using Monoid_A = typename ActedMonoid::Monoid_A;
    using Monoid_X = typename ActedMonoid::Monoid_X;
    // reverse() swaps children without reversing prod, so X must be commutative
    static_assert(Monoid_X::commute);
    using A = typename Monoid_A::value_type;
    using X = typename Monoid_X::value_type;
    using value_type = X;
    using operator_type = A;
    using np = Node_AM *;

    np p, l, r;
    X x, prod;
    A lazy;
    unsigned int size;
    bool rev;

    static void new_node(np n, const X &x) {
        n->p = n->l = n->r = nullptr;
        n->x = n->prod = x;
        n->lazy = Monoid_A::unit();
        n->size = 1;
        n->rev = 0;
    }

    void update() {
        size = 1;
        prod = x;
        if (l) {
            size += l->size;
            prod = Monoid_X::op(l->prod, prod);
        }
        if (r) {
            size += r->size;
            prod = Monoid_X::op(prod, r->prod);
        }
    }

    void push() {
        if (lazy != Monoid_A::unit()) {
            if (l) { l->apply(lazy); }
            if (r) { r->apply(lazy); }
            lazy = Monoid_A::unit();
        }
        if (rev) {
            if (l) { l->reverse(); }
            if (r) { r->reverse(); }
            rev = 0;
        }
    }

    // Anything called other than update or push is assumed to be after the splay operation. 
    // Therefore, it is safe to assume that update and push have already been applied at that point.
    X get() { return x; }
    void set(const X &xx) {
        x = xx;
        update();
    }
    void multiply(const X &xx) {
        x = Monoid_X::op(x, xx);
        update();
    }
    void apply(const A &a) {
        x = ActedMonoid::act(x, a, 1);
        prod = ActedMonoid::act(prod, a, size);
        lazy = Monoid_A::op(lazy, a);
    }
    void reverse() {
        swap(l, r);
        rev ^= 1;
    }
};
template <typename ActedMonoid>
using SplayTree_ActedMonoid = SplayTree<Node_AM<ActedMonoid>>;
} // namespace SplayTreeNodes

using SplayTreeNodes::SplayTree_ActedMonoid;
} // namespace mitsuha
#endif // AJAY_SPLAY_TREE_AM