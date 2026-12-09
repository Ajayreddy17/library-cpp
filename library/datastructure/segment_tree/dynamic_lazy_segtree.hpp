#ifndef AJAY_DYNAMIC_LAZY_SEGTREE
#define AJAY_DYNAMIC_LAZY_SEGTREE

#include "library/datastructure/node_pool.hpp"
#include "library/util/call_with_end.hpp"

namespace mitsuha {
// Source: https://github.com/maspypy/library/blob/main/ds/segtree/dynamic_lazy_segtree.hpp
template <typename AM>
struct Dynamic_Lazy_SegTree_Default_Prod {
    using MX = typename AM::Monoid_X;
    using X = typename AM::X;
    X operator()(long long, long long) const { return MX::unit(); }
};

// Nodes are created lazily; an uncreated subtree [l, r) has value default_prod(l, r).
// About 2H new nodes per set / multiply and 4H per apply (H = log2(R0 - L0)).
// DefaultProd: functor X(long long l, long long r); pass a lambda with
//   Dynamic_Lazy_SegTree<AM, P, decltype(f)> seg(L0, R0, f);
template <typename ActedMonoid, bool PERSISTENT,
        typename DefaultProd = Dynamic_Lazy_SegTree_Default_Prod<ActedMonoid>>
struct Dynamic_Lazy_SegTree {
    using AM = ActedMonoid;
    using MX = typename AM::Monoid_X;
    using MA = typename AM::Monoid_A;
    using X = typename AM::X;
    using A = typename AM::A;
    using F = DefaultProd;
    F default_prod;

    struct Node {
        Node *l, *r;
        X x;
        A lazy;
    };

    Node_Pool<Node> pool;
    const long long L0, R0;
    using np = Node *;

    Dynamic_Lazy_SegTree(long long L0, long long R0, F default_prod = F{})
            : default_prod(std::move(default_prod)), L0(L0), R0(R0) {}

    np new_root() { return new_node(); }

    np new_node(const X x) {
        np c = pool.create();
        c->l = c->r = nullptr;
        c->x = x, c->lazy = MA::unit();
        return c;
    }

    np new_node(long long l, long long r) {
        assert(l < r);
        return new_node(default_prod(l, r));
    }
    np new_node() { return L0 == R0 ? nullptr : new_node(L0, R0); }

    np new_node(const vector<X> &dat) {
        assert(L0 == 0 && R0 == len(dat));
        auto dfs = [&](auto &dfs, long long l, long long r) -> Node * {
            if (l == r) return nullptr;
            if (r - l == 1) return new_node(dat[l]);
            long long m = (l + r) / 2;
            np l_root = dfs(dfs, l, m), r_root = dfs(dfs, m, r);
            X x = MX::op(l_root->x, r_root->x);
            np root = new_node(x);
            root->l = l_root, root->r = r_root;
            return root;
        };
        return dfs(dfs, 0, len(dat));
    }

    X prod(np root, long long l, long long r) {
        if (l == r || !root) return MX::unit();
        assert(L0 <= l && l < r && r <= R0);
        X x = MX::unit();
        prod_rec(root, L0, R0, l, r, x, MA::unit());
        return x;
    }

    X prod_all(np root) { return prod(root, L0, R0); }

    np set(np root, long long i, const X &x) {
        assert(root && L0 <= i && i < R0);
        root = clone(root);
        set_rec(root, L0, R0, i, x);
        return root;
    }

    np multiply(np root, long long i, const X &x) {
        assert(root && L0 <= i && i < R0);
        root = clone(root);
        multiply_rec(root, L0, R0, i, x);
        return root;
    }

    np apply(np root, long long l, long long r, const A &a) {
        if (l == r) return root;
        assert(root && L0 <= l && l < r && r <= R0);
        root = clone(root);
        apply_rec(root, L0, R0, l, r, a);
        return root;
    }

    template <typename F>
    long long max_right(np root, long long L, F check) {
        assert(L0 <= L && L <= R0 && check(MX::unit()));
        if (L == R0) return R0;
        assert(root);
        X x = MX::unit();
        return max_right_rec(root, check, L0, R0, L, x, MA::unit());
    }

    template <typename F>
    long long min_left(np root, long long R, F check) {
        assert(L0 <= R && R <= R0 && check(MX::unit()));
        if (R == L0) return L0;
        assert(root);
        X x = MX::unit();
        return min_left_rec(root, check, L0, R0, R, x, MA::unit());
    }

    // f(idx, val) or f(idx, val, end) for every created leaf, idx ascending
    template <typename F>
    void enumerate(np root, F f) {
        bool end = false;
        auto dfs = [&](auto &dfs, np c, long long l, long long r, A a) -> void {
            if (!c) return;
            if (r - l == 1) {
                call_with_end(f, end, l, AM::act(c->x, a, 1));
                return;
            }
            long long m = (l + r) / 2;
            a = MA::op(c->lazy, a);
            dfs(dfs, c->l, l, m, a);
            if (end) return;
            dfs(dfs, c->r, m, r, a);
            if (end) return;
        };
        dfs(dfs, root, L0, R0, MA::unit());
    }

    void reset() { pool.reset(); }

    // returns root with [l, r) overwritten by apply(other[l, r), a) (persistent only)
    np copy_interval(np root, np other, long long l, long long r, A a) {
        static_assert(PERSISTENT);
        assert(L0 <= l && l <= r && r <= R0);
        if (l == r) return root;
        assert(root);
        if (root == other) return apply(root, l, r, a);
        root = clone(root);
        copy_interval_rec(root, other, L0, R0, l, r, a);
        return root;
    }

 private:
    np clone(np c) {
        if (!c || !PERSISTENT) return c;
        return pool.clone(c);
    }

    np own(np c, long long l, long long r) { return c ? clone(c) : new_node(l, r); }

    X value(np c, long long l, long long r) { return c ? c->x : default_prod(l, r); }

    void tag(np c, const A &a, long long len) {
        c->x = AM::act(c->x, a, len);
        c->lazy = MA::op(c->lazy, a);
    }

    // c is writable; returns whether both children are now writable too
    bool push(np c, long long l, long long m, long long r) {
        assert(r - l >= 2);
        if (c->lazy == MA::unit()) return false;
        c->l = own(c->l, l, m);
        c->r = own(c->r, m, r);
        tag(c->l, c->lazy, m - l);
        tag(c->r, c->lazy, r - m);
        c->lazy = MA::unit();
        return true;
    }

    void pull(np c, long long l, long long m, long long r) {
        c->x = MX::op(value(c->l, l, m), value(c->r, m, r));
    }

    void copy_interval_rec(np c, np d, long long l, long long r, long long ql, long long qr, A a) {
        // c[ql, qr) <- apply(d[ql, qr), a)
        // c is already writable (cloned)
        if (ql <= l && r <= qr) {
            if (d) {
                c->x = d->x;
                c->lazy = d->lazy;
                c->l = d->l, c->r = d->r;
            } else {
                c->x = default_prod(l, r);
                c->lazy = MA::unit();
                c->l = c->r = nullptr;
            }
            tag(c, a, r - l);
            return;
        }
        long long m = (l + r) / 2;
        bool pushed = push(c, l, m, r);
        if (d) a = MA::op(d->lazy, a);
        if (ql < m) {
            if (!pushed) c->l = own(c->l, l, m);
            copy_interval_rec(c->l, d ? d->l : nullptr, l, m, ql, qr, a);
        }
        if (m < qr) {
            if (!pushed) c->r = own(c->r, m, r);
            copy_interval_rec(c->r, d ? d->r : nullptr, m, r, ql, qr, a);
        }
        pull(c, l, m, r);
    }

    // c is already writable (cloned)
    void set_rec(np c, long long l, long long r, long long i, const X &x) {
        if (r - l == 1) {
            c->x = x;
            c->lazy = MA::unit();
            return;
        }
        long long m = (l + r) / 2;
        bool pushed = push(c, l, m, r);
        if (i < m) {
            if (!pushed) c->l = own(c->l, l, m);
            set_rec(c->l, l, m, i, x);
        } else {
            if (!pushed) c->r = own(c->r, m, r);
            set_rec(c->r, m, r, i, x);
        }
        pull(c, l, m, r);
    }

    void multiply_rec(np c, long long l, long long r, long long i, const X &x) {
        if (r - l == 1) {
            c->x = MX::op(c->x, x);
            c->lazy = MA::unit();
            return;
        }
        long long m = (l + r) / 2;
        bool pushed = push(c, l, m, r);
        if (i < m) {
            if (!pushed) c->l = own(c->l, l, m);
            multiply_rec(c->l, l, m, i, x);
        } else {
            if (!pushed) c->r = own(c->r, m, r);
            multiply_rec(c->r, m, r, i, x);
        }
        pull(c, l, m, r);
    }

    void apply_rec(np c, long long l, long long r, long long ql, long long qr, const A &a) {
        if (ql <= l && r <= qr) {
            tag(c, a, r - l);
            return;
        }
        long long m = (l + r) / 2;
        bool pushed = push(c, l, m, r);
        if (ql < m) {
            if (!pushed) c->l = own(c->l, l, m);
            apply_rec(c->l, l, m, ql, qr, a);
        }
        if (m < qr) {
            if (!pushed) c->r = own(c->r, m, r);
            apply_rec(c->r, m, r, ql, qr, a);
        }
        pull(c, l, m, r);
    }

    void prod_rec(np c, long long l, long long r, long long ql, long long qr, X &x, A a) {
        if (!c) {
            long long L = max(l, ql), R = min(r, qr);
            x = MX::op(x, AM::act(default_prod(L, R), a, R - L));
            return;
        }
        if (ql <= l && r <= qr) {
            x = MX::op(x, AM::act(c->x, a, r - l));
            return;
        }
        long long m = (l + r) / 2;
        a = MA::op(c->lazy, a);
        if (ql < m) prod_rec(c->l, l, m, ql, qr, x, a);
        if (m < qr) prod_rec(c->r, m, r, ql, qr, x, a);
    }

    template <typename F>
    long long max_right_rec(np c, const F &check, long long l, long long r, long long ql, X &x, A a) {
        if (r <= ql) return r;
        if (ql <= l) {
            X y = MX::op(x, AM::act(value(c, l, r), a, r - l));
            if (check(y)) {
                x = y;
                return r;
            }
        }
        if (r - l == 1) return l;
        long long m = (l + r) / 2;
        if (c) a = MA::op(c->lazy, a);
        if (ql < m) {
            long long k = max_right_rec(c ? c->l : nullptr, check, l, m, ql, x, a);
            if (k < m) return k;
        }
        return max_right_rec(c ? c->r : nullptr, check, m, r, ql, x, a);
    }

    template <typename F>
    long long min_left_rec(np c, const F &check, long long l, long long r, long long qr, X &x, A a) {
        if (qr <= l) return l;
        if (r <= qr) {
            X y = MX::op(AM::act(value(c, l, r), a, r - l), x);
            if (check(y)) {
                x = y;
                return l;
            }
        }
        if (r - l == 1) return r;
        long long m = (l + r) / 2;
        if (c) a = MA::op(c->lazy, a);
        if (m < qr) {
            long long k = min_left_rec(c ? c->r : nullptr, check, m, r, qr, x, a);
            if (m < k) return k;
        }
        return min_left_rec(c ? c->l : nullptr, check, l, m, qr, x, a);
    }
};
} // namespace mitsuha
#endif // AJAY_DYNAMIC_LAZY_SEGTREE
