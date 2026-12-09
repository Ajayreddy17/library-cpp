#ifndef AJAY_SPLAY_SEQUENCE
#define AJAY_SPLAY_SEQUENCE

#include "library/datastructure/splay_tree/splay_tree.hpp"
#include "library/datastructure/splay_tree/splay_tree_basic.hpp"
#include "library/datastructure/splay_tree/splay_tree_monoid.hpp"
#include "library/datastructure/splay_tree/splay_tree_commutative_monoid.hpp"
#include "library/datastructure/splay_tree/splay_tree_actedmonoid.hpp"
#include "library/datastructure/splay_tree/splay_tree_actedset.hpp"

namespace mitsuha {
/*
SplaySequence<Node>: a dynamic array A[0, n) with a SegTree / LazySegTree-like interface,
built on SplayTree<Node>. It owns its root, so no `np root` is passed around.

    SplaySequence_Monoid<Monoid_Add<long long>> S(A);   // or (n, f) / empty
    S.insert(i, x);  S.erase(i);  S.prod(l, r);  S.reverse(l, r);  S.max_right(l, check);

Pick the node type by what the queries need:
    SplaySequence_Basic<S>                  values only: get / set / reverse / insert / erase
    SplaySequence_Monoid<Monoid>            + prod, multiply (any monoid; keeps the reversed product)
    SplaySequence_Commutative_Monoid<M>     + prod, multiply (commutative monoid, lighter)
    SplaySequence_ActedMonoid<AM>           + apply(l, r, a) (AM::Monoid_X must be commutative)
    SplaySequence_ActedSet<AS>              + apply(l, r, a), no product

Handles: insert / push_back / push_front return a handle (np) to the new element. It stays valid
(and keeps pointing at that element) through every operation until the element is erased.
index(h), get(h), set(h, x), multiply(h, x), erase(h) work on handles.
Handles of existing elements: auto h = S.build(A) (h[i] = handle of A[i]), S.get_all_nodes() (all, in the
current order), S.get_node(i) (of A[i]).

Indices are 0-based, ranges half-open [l, r). Every operation is amortized O(log n)
(build / get_all / clear: O(n)). All sequences with the same Node type share one node pool,
so split_off / append / split(i, j, ...) / concat(b, c, ...) can move elements between them.
*/
template <typename Node>
struct SplaySequence {
    using np = Node *;
    using X = typename Node::value_type;
    using A = typename Node::operator_type;

    np root = nullptr;

    // the shared tree (node pool + algorithms); never destroyed, so global sequences are safe
    static SplayTree<Node> &tree() {
        static auto *t = new SplayTree<Node>();
        return *t;
    }

    SplaySequence() {}
    SplaySequence(const vector<X> &v) { build(v); }
    template <typename F>
    SplaySequence(int n, F f) { build(n, f); }
    ~SplaySequence() { clear(); }
    SplaySequence(const SplaySequence &) = delete;
    SplaySequence &operator=(const SplaySequence &) = delete;
    SplaySequence(SplaySequence &&o) noexcept : root(o.root) { o.root = nullptr; }
    SplaySequence &operator=(SplaySequence &&o) noexcept {
        if (this != &o) clear(), root = o.root, o.root = nullptr;
        return *this;
    }

    // ---------------------------------------------------------------- build / size
    // A = v; returns the handles, h[i] = handle of A[i] (ignore it if not needed)
    vector<np> build(const vector<X> &v) {
        clear();
        root = tree().new_node(v);
        return get_all_nodes();
    }
    // A[i] = f(i); returns the handles
    template <typename F>
    vector<np> build(int n, F f) {
        vector<X> v(n);
        For(i, n) v[i] = f(i);
        return build(v);
    }
    // remove every element (nodes go back to the pool)
    void clear() {
        tree().free_subtree(root);
        root = nullptr;
    }
    int size() const { return (root ? (int)root->size : 0); }
    bool empty() const { return !root; }

    // ---------------------------------------------------------------- by index
    X get(int i) {
        check_index(i);
        return tree().get(root, i);
    }
    vector<X> get_all() { return tree().get_all(root); }
    // A[i] = x
    void set(int i, const X &x) {
        check_index(i);
        tree().set(root, i, x);
    }
    // A[i] = op(A[i], x)
    void multiply(int i, const X &x) {
        check_index(i);
        tree().multiply(root, i, x);
    }
    // op(A[l], ..., A[r - 1]); unit if l == r
    X prod(int l, int r) {
        check_range(l, r);
        return tree().prod(root, l, r);
    }
    X prod_all() { return tree().prod(root); }
    // A[i] = act(A[i], a) for i in [l, r)
    void apply(int l, int r, const A &a) {
        check_range(l, r);
        tree().apply(root, l, r, a);
    }
    void apply_all(const A &a) { tree().apply(root, a); }
    // reverse A[l, r)
    void reverse(int l, int r) {
        check_range(l, r);
        tree().reverse(root, l, r);
    }
    void reverse_all() { tree().reverse(root); }

    // ---------------------------------------------------------------- insert / erase
    // insert x before position i (i = size(): at the end); returns its handle
    np insert(int i, const X &x) {
        assert(0 <= i && i <= size() && "insert: position out of range [0, size()]");
        np c = tree().new_node(x);
        auto [a, b] = tree().split(root, i);
        root = tree().merge3(a, c, b);
        return c;
    }
    np push_back(const X &x) { return insert(size(), x); }
    np push_front(const X &x) { return insert(0, x); }
    // remove A[i], return its value
    X erase(int i) {
        check_index(i);
        auto [a, b, c] = tree().split3(root, i, i + 1);
        X x = b->get();
        tree().free_subtree(b);
        root = tree().merge(a, c);
        return x;
    }
    // remove A[l, r)
    void erase(int l, int r) {
        check_range(l, r);
        auto [a, b, c] = tree().split3(root, l, r);
        tree().free_subtree(b);
        root = tree().merge(a, c);
    }
    X pop_back() { return erase(size() - 1); }
    X pop_front() { return erase(0); }

    // handles of all elements in the current order: res[i] = handle of A[i], O(n)
    vector<np> get_all_nodes() {
        vector<np> res, st;
        res.reserve(size());
        np c = root;
        while (c || len(st)) {
            while (c) {
                c->push(); // a pending reversal decides which child comes first
                st.emplace_back(c);
                c = c->l;
            }
            c = POP(st);
            res.emplace_back(c);
            c = c->r;
        }
        return res;
    }
    // handle of A[i]
    np get_node(int i) {
        check_index(i);
        tree().splay_kth(root, i);
        return root;
    }
    // current position of the element h
    int index(np h) {
        bring_to_root(h);
        return (h->l ? h->l->size : 0);
    }
    X get(np h) {
        bring_to_root(h);
        return h->get();
    }
    void set(np h, const X &x) {
        bring_to_root(h);
        h->set(x);
    }
    void multiply(np h, const X &x) {
        bring_to_root(h);
        h->multiply(x);
    }
    // remove the element h (h becomes invalid), return its value
    X erase(np h) {
        bring_to_root(h);
        auto [a, b, c] = tree().split_L_root_R(h);
        X x = b->get();
        tree().free_subtree(b);
        root = tree().merge(a, c);
        return x;
    }

    // ---------------------------------------------------------------- binary search
    // Like SegTree::max_right: the largest r in [l, n] with check(prod(l, r)).
    // check(unit) must be true and check monotone (true ... true false ... false).
    template <typename F>
    int max_right(int l, F check) {
        assert(0 <= l && l <= size() && "max_right: l out of range [0, size()]");
        assert(check(Node::Monoid_X::unit()) && "max_right: check(unit()) must be true");
        auto [a, b] = tree().split(root, l);
        auto [c, d] = tree().split_max_right_prod(b, check);
        int r = l + (int)tree().get_size(c);
        root = tree().merge3(a, c, d);
        return r;
    }
    // Like SegTree::min_left: the smallest l in [0, r] with check(prod(l, r)).
    template <typename F>
    int min_left(int r, F check) {
        assert(0 <= r && r <= size() && "min_left: r out of range [0, size()]");
        assert(check(Node::Monoid_X::unit()) && "min_left: check(unit()) must be true");
        auto [a, b] = tree().split(root, r);
        auto [c, d] = tree().split_min_left_prod(a, check);
        int l = r - (int)tree().get_size(d);
        root = tree().merge3(c, d, b);
        return l;
    }
    // Per element, like std::partition_point: the first i with !check(A[i]),
    // assuming check is true on a prefix and false after it (e.g. A sorted, check = (x < v)).
    // Insert into a sorted sequence: S.insert(S.partition_point([&](auto& y) { return y < x; }), x);
    template <typename F>
    int partition_point(F check) {
        auto [a, b] = tree().split_max_right(root, [&](auto &x) -> bool { return check(x); });
        int k = (int)tree().get_size(a);
        root = tree().merge(a, b);
        return k;
    }

    // ---------------------------------------------------------------- cut and paste
    // A[l, r) becomes A[m, r) + A[l, m)  (std::rotate)
    void rotate(int l, int m, int r) {
        assert(0 <= l && l <= m && m <= r && r <= size() && "rotate: need 0 <= l <= m <= r <= size()");
        auto [a, b, c, d] = tree().split4(root, l, m, r);
        root = tree().merge4(a, c, b, d);
    }
    // keep A[0, k) here, return A[k, n) as a new sequence
    SplaySequence split_off(int k) {
        assert(0 <= k && k <= size() && "split_off: k out of range [0, size()]");
        auto [a, b] = tree().split(root, k);
        root = a;
        SplaySequence res;
        res.root = b;
        return res;
    }
    // this = this + other; other becomes empty
    void append(SplaySequence &other) {
        if (this == &other) return;
        root = tree().merge(root, other.root);
        other.root = nullptr;
    }
    // this = other + this; other becomes empty
    void prepend(SplaySequence &other) {
        if (this == &other) return;
        root = tree().merge(other.root, root);
        other.root = nullptr;
    }
    // Cut at positions 0 <= k1 <= k2 <= ... <= km <= n:
    //   auto [a, b, c] = S.split(i, j);   // a = A[0, i), b = A[i, j), c = A[j, n)
    // returns m + 1 sequences; this becomes empty (its elements moved into the pieces).
    template <typename... Ks>
    auto split(Ks... ks) {
        constexpr int K = sizeof...(Ks);
        static_assert(K >= 1, "split needs at least one position");
        array<int, K> pos = {int(ks)...};
        For(i, K) assert(0 <= pos[i] && pos[i] <= size() && (i == 0 || pos[i - 1] <= pos[i]) && "split: need 0 <= k1 <= k2 <= ... <= size()");
        array<np, K + 1> part;
        np r = root;
        root = nullptr;
        Frr(i, K) {
            auto [a, b] = tree().split(r, pos[i]);
            part[i + 1] = b, r = a;
        }
        part[0] = r;
        return make_pieces(part, make_index_sequence<K + 1>());
    }
    // this = this + b + c + ...; the arguments become empty
    //   auto [a, b, c] = S.split(i, j);  c.concat(a, b);   // c = A[j, n) + A[0, i) + A[i, j)
    template <typename... Seqs>
    SplaySequence &concat(Seqs &...seqs) {
        (append(seqs), ...);
        return *this;
    }

private:
    template <size_t>
    using Self = SplaySequence;
    template <size_t... I>
    static tuple<Self<I>...> make_pieces(array<np, sizeof...(I)> &part, index_sequence<I...>) {
        return tuple<Self<I>...>(from_root(part[I])...);
    }
    static SplaySequence from_root(np r) {
        SplaySequence s;
        s.root = r;
        return s;
    }

    void check_index(int i) const { assert(0 <= i && i < size() && "index out of range [0, size())"); }
    void check_range(int l, int r) const { assert(0 <= l && l <= r && r <= size() && "range [l, r) needs 0 <= l <= r <= size()"); }

    // splay h to the root of this sequence; asserts that h belongs to it.
    // Walking up costs the same as the splay itself.
    void bring_to_root(np h) {
        assert(h && "null handle");
        np t = h;
        while (t->p) t = t->p;
        assert(t == root && "handle is not an element of this sequence (erased, or moved by split / concat)");
        tree().splay(h, false);
        root = h;
    }
};

template <typename S>
using SplaySequence_Basic = SplaySequence<SplayTreeNodes::Node_Basic<S>>;
template <typename Monoid>
using SplaySequence_Monoid = SplaySequence<SplayTreeNodes::Node_Monoid<Monoid>>;
template <typename Monoid>
using SplaySequence_Commutative_Monoid = SplaySequence<SplayTreeNodes::Node_CM<Monoid>>;
template <typename ActedMonoid>
using SplaySequence_ActedMonoid = SplaySequence<SplayTreeNodes::Node_AM<ActedMonoid>>;
template <typename ActedSet>
using SplaySequence_ActedSet = SplaySequence<SplayTreeNodes::Node_AS<ActedSet>>;
} // namespace mitsuha
#endif // AJAY_SPLAY_SEQUENCE
