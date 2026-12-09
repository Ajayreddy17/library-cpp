#ifndef AJAY_DYNAMIC_LAZY_SEGTREE_SPARSE
#define AJAY_DYNAMIC_LAZY_SEGTREE_SPARSE

#include "library/datastructure/node_pool.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/ds/segtree/dynamic_lazy_segtree_sparse.hpp
template <typename AM>
struct Dynamic_Lazy_SegTree_Sparse_Default_Prod {
    using MX = typename AM::Monoid_X;
    using X = typename AM::X;
    X operator()(long long, long long) const { return MX::unit(); }
};

// Lazy segtree on [L0, R0) as a treap-like tree of maximal constant pieces, keyed by the
// piece's left end and placed like Dynamic_SegTree_Sparse.
// Non-persistent: set / multiply / apply add at most 2 nodes; prod / max_right / min_left add none.
// DefaultProd: functor X(long long l, long long r), the product of an untouched [l, r).
template <typename ActedMonoid, bool PERSISTENT,
        typename DefaultProd =
                Dynamic_Lazy_SegTree_Sparse_Default_Prod<ActedMonoid>>
struct Dynamic_Lazy_SegTree_Sparse {
    using AM = ActedMonoid;
    using MX = typename AM::Monoid_X;
    using MA = typename AM::Monoid_A;
    using X = typename AM::X;
    using A = typename AM::A;
    using F = DefaultProd;
    // a node's own piece: its range, product, and the action applied to it so far
    struct Piece {
        long long l, r;
        X x;
        A own;
    };
    struct Node {
        Node *l, *r;
        Piece d;
        long long lo, hi;  // range covered by the whole subtree
        X x;               // product of the whole subtree
        A lazy;            // action not yet pushed to the children
    };
    using np = Node *;
    F default_prod;
    Node_Pool<Node> pool;
    const long long L0, R0;

    Dynamic_Lazy_SegTree_Sparse(long long L0, long long R0, F default_prod = F{})
            : default_prod(std::move(default_prod)), L0(L0), R0(R0) {
        assert(-(numeric_limits<long long>::max() / 2) <= L0 && L0 <= R0 && R0 <= (numeric_limits<long long>::max() / 2));
    }

    np new_root() { return L0 == R0 ? nullptr : make(piece(L0, R0, MA::unit())); }
    np new_node() { return new_root(); }
    np new_node(const vector<X> &dat) {
        assert(L0 == 0 && R0 == (long long)dat.size());
        auto dfs = [&](auto &dfs, long long l, long long r, long long a, long long b) -> np {
            if (a == b) return nullptr;
            long long m = l + (r - l) / 2;
            long long k = min(max(m, a), b - 1);
            np c = make(Piece{k, k + 1, dat[k], MA::unit()});
            c->l = dfs(dfs, l, m, a, k);
            c->r = dfs(dfs, m, r, k + 1, b);
            pull(c);
            return c;
        };
        return dfs(dfs, L0, R0, L0, R0);
    }
    void reset() { pool.reset(); }

    X prod(np root, long long l, long long r) {
        assert(L0 <= l && l <= r && r <= R0);
        X x = MX::unit();
        if (root && l < r) prod_rec(root, l, r, MA::unit(), x);
        return x;
    }
    X prod_all(np root) { return root ? root->x : MX::unit(); }
    X get(np root, long long i) { return prod(root, i, i + 1); }

    np apply(np root, long long l, long long r, const A &a) {
        assert(L0 <= l && l <= r && r <= R0);
        if (l == r) return root;
        assert(root);
        root = ensure(root, L0, R0, l);
        root = ensure(root, L0, R0, r);
        root = clone(root);
        apply_rec(root, l, r, a);
        return root;
    }
    np set(np root, long long i, const X &x) {
        assert(root && L0 <= i && i < R0);
        root = ensure(root, L0, R0, i);
        root = ensure(root, L0, R0, i + 1);
        root = clone(root);
        point_rec<false>(root, i, x);
        return root;
    }
    np multiply(np root, long long i, const X &x) {
        assert(root && L0 <= i && i < R0);
        root = ensure(root, L0, R0, i);
        root = ensure(root, L0, R0, i + 1);
        root = clone(root);
        point_rec<true>(root, i, x);
        return root;
    }

    template <typename F>
    long long max_right(np root, long long L, F check) {
        assert(L0 <= L && L <= R0 && check(MX::unit()));
        X x = MX::unit();
        return max_right_rec(root, check, L, MA::unit(), x);
    }
    template <typename F>
    long long min_left(np root, long long R, F check) {
        assert(L0 <= R && R <= R0 && check(MX::unit()));
        X x = MX::unit();
        return min_left_rec(root, check, R, MA::unit(), x);
    }

private:
    np clone(np c) {
        if constexpr (PERSISTENT) {
            if (c) return pool.clone(c);
        }
        return c;
    }
    Piece piece(long long l, long long r, const A &a) {
        return {l, r, AM::act(default_prod(l, r), a, r - l), a};
    }
    np make(const Piece &d) {
        np c = pool.create();
        c->l = c->r = nullptr;
        c->d = d;
        c->lo = d.l, c->hi = d.r;
        c->x = d.x, c->lazy = MA::unit();
        return c;
    }
    void tag_own(np c, const A &a) {
        Piece &d = c->d;
        d.x = AM::act(d.x, a, d.r - d.l);
        d.own = MA::op(d.own, a);
    }
    void tag(np c, const A &a) {
        c->x = AM::act(c->x, a, c->hi - c->lo);
        tag_own(c, a);
        c->lazy = MA::op(c->lazy, a);
    }
    bool push(np c) {
        if (c->lazy == MA::unit()) return false;
        if (c->l) {
            c->l = clone(c->l);
            tag(c->l, c->lazy);
        }
        if (c->r) {
            c->r = clone(c->r);
            tag(c->r, c->lazy);
        }
        c->lazy = MA::unit();
        return true;
    }
    void pull(np c) {
        c->lo = c->l ? c->l->lo : c->d.l;
        c->hi = c->r ? c->r->hi : c->d.r;
        c->x = c->d.x;
        if (c->l) c->x = MX::op(c->l->x, c->x);
        if (c->r) c->x = MX::op(c->x, c->r->x);
    }
    // insert piece d keyed by its left end (as in Dynamic_SegTree_Sparse)
    np insert(np c, long long l, long long r, Piece d, bool owned) {
        if (!c) return make(d);
        if (!owned) c = clone(c);
        bool pushed = push(c);
        insert_here(c, l, r, std::move(d), pushed);
        pull(c);
        return c;
    }
    void insert_here(np c, long long l, long long r, Piece d, bool pushed) {
        long long m = l + (r - l) / 2;
        assert(l <= d.l && d.l < r && d.l != c->d.l);
        if (d.l < m) {
            if (c->d.l < d.l) swap(c->d, d);
            c->l = insert(c->l, l, m, std::move(d), pushed);
        } else {
            if (d.l < c->d.l) swap(c->d, d);
            c->r = insert(c->r, m, r, std::move(d), pushed);
        }
    }
    Piece split_own(np c, long long k) {
        assert(c->d.l < k && k < c->d.r);
        Piece d = piece(k, c->d.r, c->d.own);
        c->d = piece(c->d.l, k, c->d.own);
        return d;
    }
    // split the piece containing k and move its right part into out;
    // the caller puts it back with insert_here
    np cut(np c, long long l, long long r, long long k, optional<Piece> &out, bool owned) {
        assert(c);
        if (k == c->lo || k == c->hi || k == c->d.l || k == c->d.r) return c;
        if (!owned) c = clone(c);
        bool pushed = push(c);
        long long m = l + (r - l) / 2;
        if (k < c->d.l)
            c->l = cut(c->l, l, m, k, out, pushed);
        else if (c->d.r < k)
            c->r = cut(c->r, m, r, k, out, pushed);
        else
            out = split_own(c, k);
        pull(c);
        return c;
    }
    // make k a piece boundary; the path shared by cut and insert is walked once.
    // The key's position in the binary split need not match where the piece containing k sits.
    np ensure(np c, long long l, long long r, long long k, bool owned = false) {
        assert(c);
        if (k == c->lo || k == c->hi || k == c->d.l || k == c->d.r) return c;
        if (!owned) c = clone(c);
        bool pushed = push(c);
        long long m = l + (r - l) / 2;
        if (k < c->d.l) {
            if (k < m)
                c->l = ensure(c->l, l, m, k, pushed);
            else {
                optional<Piece> d;
                c->l = cut(c->l, l, m, k, d, pushed);
                if (d) insert_here(c, l, r, std::move(*d), pushed);
            }
        } else if (c->d.r < k) {
            if (m <= k)
                c->r = ensure(c->r, m, r, k, pushed);
            else {
                optional<Piece> d;
                c->r = cut(c->r, m, r, k, d, pushed);
                if (d) insert_here(c, l, r, std::move(*d), pushed);
            }
        } else {
            Piece d = split_own(c, k);
            insert_here(c, l, r, std::move(d), pushed);
        }
        pull(c);
        return c;
    }
    void apply_rec(np c, long long l, long long r, const A &a) {
        if (l <= c->lo && c->hi <= r) {
            tag(c, a);
            return;
        }
        bool pushed = push(c);
        if (c->l && l < c->l->hi && c->l->lo < r) {
            if (!pushed) c->l = clone(c->l);
            apply_rec(c->l, l, r, a);
        }
        if (l < c->d.r && c->d.l < r) {
            assert(l <= c->d.l && c->d.r <= r);
            tag_own(c, a);
        }
        if (c->r && l < c->r->hi && c->r->lo < r) {
            if (!pushed) c->r = clone(c->r);
            apply_rec(c->r, l, r, a);
        }
        pull(c);
    }
    template <bool MULTIPLY>
    void point_rec(np c, long long i, const X &x) {
        bool pushed = push(c);
        if (i < c->d.l) {
            if (!pushed) c->l = clone(c->l);
            point_rec<MULTIPLY>(c->l, i, x);
        } else if (c->d.r <= i) {
            if (!pushed) c->r = clone(c->r);
            point_rec<MULTIPLY>(c->r, i, x);
        } else {
            assert(c->d.l == i && c->d.r == i + 1);
            if constexpr (MULTIPLY)
                c->d.x = MX::op(c->d.x, x);
            else
                c->d.x = x;
            // a length-1 piece is never split, so own is not needed
            c->d.own = MA::unit();
        }
        pull(c);
    }
    X piece_prod(const Piece &d, long long l, long long r, const A &a) {
        if (l == d.l && r == d.r) return AM::act(d.x, a, r - l);
        return AM::act(default_prod(l, r), MA::op(d.own, a), r - l);
    }
    void prod_rec(np c, long long l, long long r, A a, X &x) {
        if (!c || r <= c->lo || c->hi <= l) return;
        if (l <= c->lo && c->hi <= r) {
            x = MX::op(x, AM::act(c->x, a, c->hi - c->lo));
            return;
        }
        A b = MA::op(c->lazy, a);
        prod_rec(c->l, l, r, b, x);
        long long L = max(l, c->d.l), R = min(r, c->d.r);
        if (L < R) x = MX::op(x, piece_prod(c->d, L, R, a));
        prod_rec(c->r, l, r, b, x);
    }
    template <typename F>
    long long max_right_rec(np c, const F &check, long long l, A a, X &x) {
        if (!c || c->hi <= l) return R0;
        if (l <= c->lo) {
            X y = MX::op(x, AM::act(c->x, a, c->hi - c->lo));
            if (check(y)) {
                x = y;
                return R0;
            }
        }
        A b = MA::op(c->lazy, a);
        long long k = max_right_rec(c->l, check, l, b, x);
        if (k != R0) return k;
        if (l < c->d.r) {
            long long L = max(l, c->d.l), R = c->d.r;
            X y = MX::op(x, piece_prod(c->d, L, R, a));
            if (!check(y)) {
                long long ok = L, ng = R;
                while (ng - ok > 1) {
                    long long m = ok + (ng - ok) / 2;
                    if (check(MX::op(x, piece_prod(c->d, L, m, a))))
                        ok = m;
                    else
                        ng = m;
                }
                return ok;
            }
            x = y;
        }
        return max_right_rec(c->r, check, l, b, x);
    }
    template <typename F>
    long long min_left_rec(np c, const F &check, long long r, A a, X &x) {
        if (!c || r <= c->lo) return L0;
        if (c->hi <= r) {
            X y = MX::op(AM::act(c->x, a, c->hi - c->lo), x);
            if (check(y)) {
                x = y;
                return L0;
            }
        }
        A b = MA::op(c->lazy, a);
        long long k = min_left_rec(c->r, check, r, b, x);
        if (k != L0) return k;
        if (c->d.l < r) {
            long long L = c->d.l, R = min(r, c->d.r);
            X y = MX::op(piece_prod(c->d, L, R, a), x);
            if (!check(y)) {
                long long ng = L, ok = R;
                while (ok - ng > 1) {
                    long long m = ng + (ok - ng) / 2;
                    if (check(MX::op(piece_prod(c->d, m, R, a), x)))
                        ok = m;
                    else
                        ng = m;
                }
                return ok;
            }
            x = y;
        }
        return min_left_rec(c->l, check, r, b, x);
    }
};
} // namespace mitsuha
#endif // AJAY_DYNAMIC_LAZY_SEGTREE_SPARSE
