#define PROBLEM "https://judge.yosupo.jp/problem/aplusb"
#include "library/template.hpp"
#include "library/random/base.hpp"
#include "library/mod/modint.hpp"
#include "library/monoid/monoid_add.hpp"
#include "library/monoid/monoid_add_pair.hpp"
#include "library/monoid/monoid_affine.hpp"
#include "library/monoid/monoid_assign.hpp"
#include "library/monoid/acted_set/from_monoid.hpp"
#include "library/acted_monoid/am_sum_add.hpp"
#include "library/datastructure/splay_tree/splay_tree_basic.hpp"
#include "library/datastructure/splay_tree/splay_tree_monoid.hpp"
#include "library/datastructure/splay_tree/splay_tree_commutative_monoid.hpp"
#include "library/datastructure/splay_tree/splay_tree_actedmonoid.hpp"
#include "library/datastructure/splay_tree/splay_tree_actedset.hpp"

using mint = modint998;

pair<int, int> rand_lr(int n) {
    // 0 <= l < r <= n
    int l = RNG(0, n), r = RNG(0, n);
    if (l > r) swap(l, r);
    return {l, r + 1};
}

// structural checks: parent pointers, sizes, no parent at the root
template <typename ST_t, typename np>
void check_tree(ST_t& ST, np root, int n) {
    if (!root) { assert(n == 0); return; }
    assert(!root->p && (int)root->size == n);
    vector<np> st = {root};
    while (len(st)) {
        np c = POP(st);
        unsigned int s = 1;
        if (c->l) assert(c->l->p == c), s += c->l->size, st.emplace_back(c->l);
        if (c->r) assert(c->r->p == c), s += c->r->size, st.emplace_back(c->r);
        assert(c->size == s);
    }
    assert((int)ST.get_size(root) == n);
}

// random sequence operations shared by all node types, against a vector model.
// rnd() gives a value, op(a, b) the product, apply_brute / A: lazy action.
template <typename ST_t, typename X, typename RND, typename PROD, typename EXTRA>
void run_sequence(ST_t& ST, int max_n, int iters, int Q, RND rnd, PROD prod_brute, EXTRA extra) {
    using np = typename ST_t::np;
    For(it, iters) {
        ST.reset();
        int n = RNG(0, max_n + 1);
        vector<X> A(n);
        For(i, n) A[i] = rnd();
        np root = ST.new_node(A);
        For(q, Q) {
            int t = RNG(0, 12);
            n = len(A);
            if (t == 0) {
                // insert
                int i = RNG(0, n + 1);
                X x = rnd();
                auto [a, b] = ST.split(root, i);
                root = ST.merge3(a, ST.new_node(x), b);
                A.insert(A.begin() + i, x);
            }
            if (t == 1 && n) {
                // erase, and give the node back
                int i = RNG(0, n);
                auto [a, b, c] = ST.split3(root, i, i + 1);
                assert(b && b->size == 1 && b->get() == A[i]);
                ST.free_subtree(b);
                root = ST.merge(a, c);
                A.erase(A.begin() + i);
            }
            if (t == 2 && n) {
                int i = RNG(0, n);
                assert(ST.get(root, i) == A[i]);
            }
            if (t == 3 && n) {
                int i = RNG(0, n);
                X x = rnd();
                ST.set(root, i, x), A[i] = x;
            }
            if (t == 4 && n) {
                auto [l, r] = rand_lr(n);
                ST.reverse(root, l, r);
                reverse(A.begin() + l, A.begin() + r);
            }
            if (t == 5) { assert(ST.get_all(root) == A); }
            if (t == 6 && n) {
                // cyclic shift by split4 / merge4
                int i = RNG(0, n + 1), j = RNG(0, n + 1), k = RNG(0, n + 1);
                if (i > j) swap(i, j);
                if (j > k) swap(j, k);
                if (i > j) swap(i, j);
                auto [a, b, c, d] = ST.split4(root, i, j, k);
                root = ST.merge4(a, c, b, d);
                rotate(A.begin() + i, A.begin() + j, A.begin() + k);
            }
            if (t == 7 && n) {
                // split at the root after a splay
                int i = RNG(0, n);
                ST.splay_kth(root, i);
                auto [a, b, c] = ST.split_L_root_R(root);
                assert((int)ST.get_size(a) == i && b->size == 1 && (int)ST.get_size(c) == n - i - 1);
                assert(b->get() == A[i]);
                root = ST.merge3(a, b, c);
            }
            if (t >= 8) extra(root, A, t);
            n = len(A);
            if (q % 16 == 0) check_tree(ST, root, n);
        }
        check_tree(ST, root, len(A));
        assert(ST.get_all(root) == A);
        (void)prod_brute;
    }
}

void test_basic() {
    SplayTree_Basic<int> ST;
    using np = decltype(ST)::np;
    run_sequence<decltype(ST), int>(
        ST, 30, 300, 300, [&]() -> int { return RNG(0, 100); }, 0,
        [&](np&, vector<int>&, int) {});
}

// non-commutative product: Node_Monoid keeps the reversed product too
void test_monoid_affine() {
    using Mono = Monoid_Affine<mint>;
    using X = Mono::value_type;
    SplayTree_Monoid<Mono> ST;
    using np = decltype(ST)::np;
    auto rnd = [&]() -> X { return {mint(RNG(0, 1 << 30)), mint(RNG(0, 1 << 30))}; };
    auto brute = [&](vector<X>& A, int l, int r) {
        X a = Mono::unit();
        For(i, l, r) a = Mono::op(a, A[i]);
        return a;
    };
    run_sequence<decltype(ST), X>(ST, 30, 300, 300, rnd, 0, [&](np& root, vector<X>& A, int t) {
        int n = len(A);
        if (t == 8 || t == 9) {
            auto [l, r] = rand_lr(max(n, 1));
            if (n == 0) l = r = 0;
            assert(ST.prod(root, l, r) == brute(A, l, r));
        }
        if (t == 10) assert(ST.prod(root) == brute(A, 0, n));
        if (t == 11 && n) {
            int i = RNG(0, n);
            X x = rnd();
            ST.multiply(root, i, x), A[i] = Mono::op(A[i], x);
        }
    });
}

void test_monoid_assign() {
    using Mono = Monoid_Assign<int, -1>;
    SplayTree_Monoid<Mono> ST;
    using np = decltype(ST)::np;
    run_sequence<decltype(ST), int>(ST, 20, 300, 300, [&]() -> int { return RNG(0, 100); }, 0,
                                    [&](np& root, vector<int>& A, int t) {
                                        int n = len(A);
                                        if (t <= 10 && n) {
                                            auto [l, r] = rand_lr(n);
                                            assert(ST.prod(root, l, r) == A[r - 1]);
                                        }
                                        if (t == 11 && n) {
                                            int i = RNG(0, n), x = RNG(0, 100);
                                            ST.multiply(root, i, x), A[i] = Mono::op(A[i], x);
                                        }
                                    });
}

void test_commutative_monoid() {
    using Mono = Monoid_Add<long long>;
    SplayTree_Commutative_Monoid<Mono> ST;
    using np = decltype(ST)::np;
    run_sequence<decltype(ST), long long>(
        ST, 30, 300, 300, [&]() -> long long { return RNG(0, 100); }, 0,
        [&](np& root, vector<long long>& A, int t) {
            int n = len(A);
            if (t == 8 && n) {
                auto [l, r] = rand_lr(n);
                assert(ST.prod(root, l, r) == accumulate(A.begin() + l, A.begin() + r, 0LL));
            }
            if (t == 9 && n) {
                int i = RNG(0, n), x = RNG(0, 100);
                ST.multiply(root, i, x), A[i] += x;
            }
            if (t == 10) {
                // longest prefix with sum <= S (values are >= 0)
                long long S = RNG(0, 50 * n + 1);
                auto [l, r] = ST.split_max_right_prod(root, [&](long long s) { return s <= S; });
                int k = 0;
                long long s = 0;
                while (k < n && s + A[k] <= S) s += A[k++];
                assert((int)ST.get_size(l) == k && ST.prod(l) == s);
                root = ST.merge(l, r);
            }
            if (t == 11) {
                // split by position: check(x, cnt) with cnt = 1-indexed position
                int k = RNG(0, n + 1);
                auto [l, r] = ST.split_max_right_cnt(root, [&](long long, long long cnt) { return cnt <= k; });
                assert((int)ST.get_size(l) == k);
                root = ST.merge(l, r);
            }
        });
}

void test_acted_monoid() {
    using AM = ActedMonoid_Sum_Add<long long>;
    SplayTree_ActedMonoid<AM> ST;
    using np = decltype(ST)::np;
    run_sequence<decltype(ST), long long>(
        ST, 30, 300, 300, [&]() -> long long { return RNG(-100, 100); }, 0,
        [&](np& root, vector<long long>& A, int t) {
            int n = len(A);
            if (t == 8 && n) {
                auto [l, r] = rand_lr(n);
                assert(ST.prod(root, l, r) == accumulate(A.begin() + l, A.begin() + r, 0LL));
            }
            if (t == 9 && n) {
                auto [l, r] = rand_lr(n);
                long long a = RNG(-10, 10);
                ST.apply(root, l, r, a);
                For(i, l, r) A[i] += a;
            }
            if (t == 10) {
                long long a = RNG(-10, 10);
                ST.apply(root, a);
                for (auto& x: A) x += a;
                assert(ST.prod(root) == accumulate(A.begin(), A.end(), 0LL));
            }
            if (t == 11 && n) {
                int i = RNG(0, n), x = RNG(0, 100);
                ST.multiply(root, i, x), A[i] += x;
            }
        });
}

void test_acted_set() {
    using AS = ActedSet_From_Monoid<Monoid_Add<long long>>;
    SplayTree_ActedSet<AS> ST;
    using np = decltype(ST)::np;
    run_sequence<decltype(ST), long long>(
        ST, 30, 300, 300, [&]() -> long long { return RNG(-100, 100); }, 0,
        [&](np& root, vector<long long>& A, int t) {
            int n = len(A);
            if (t <= 9 && n) {
                auto [l, r] = rand_lr(n);
                long long a = RNG(-10, 10);
                ST.apply(root, l, r, a);
                For(i, l, r) A[i] += a;
            }
            if (t == 10) {
                long long a = RNG(-10, 10);
                ST.apply(root, a);
                for (auto& x: A) x += a;
            }
            if (t == 11 && n) {
                // values kept sorted elsewhere; here: first index with x > v, by find_max_right
                vector<long long> B = A;
                sort(B.begin(), B.end());
                ST.free_subtree(root);
                root = ST.new_node(B);
                A = B;
                long long v = RNG(-120, 120);
                auto [l, r] = ST.split_max_right(root, [&](long long x) { return x <= v; });
                int k = upper_bound(B.begin(), B.end(), v) - B.begin();
                assert((int)ST.get_size(l) == k);
                root = ST.merge(l, r);
            }
        });
}

// Codeforces 702F: shoppers buy t-shirts in order of (quality desc, price asc).
// Keep the money of all customers sorted; buying c: money >= c drops by c.
// The group that falls into [c, 2c) is re-inserted one by one (each money at least halves).
struct AS_702F {
    using Monoid_A = Monoid_Add_Pair<int>;
    using A = Monoid_A::value_type;
    using S = tuple<int, int, int>; // (money, bought, query index)
    static S act(const S& s, const A& x) {
        auto [a, b, c] = s;
        return {a + x.first, b + x.second, c};
    }
};

vector<int> solve_cf702F(vector<pair<int, int>> CQ, vector<int> query) {
    const int Q = len(query);
    sort(CQ.begin(), CQ.end(), [&](auto& a, auto& b) -> bool {
        if (a.second != b.second) return a.second > b.second;
        return a.first < b.first;
    });
    using T = tuple<int, int, int>;
    vector<T> dat(Q);
    For(q, Q) dat[q] = {query[q], 0, (int)q};
    sort(dat.begin(), dat.end());

    SplayTree_ActedSet<AS_702F> X;
    using np = decltype(X)::np;
    using S = typename AS_702F::S;
    np root = X.new_node(dat);
    For(i, len(CQ)) {
        int c = CQ[i].first;
        np nm, nr;
        tie(root, nr) = X.split_max_right(root, [&](S& s) { return get<0>(s) < c; });
        X.apply(nr, {-c, 1});
        tie(nm, nr) = X.split_max_right(nr, [&](S& s) { return get<0>(s) < c; });
        for (auto&& [aa, bb, cc]: X.get_all(nm)) assert(aa < c);
        for (auto&& [aa, bb, cc]: X.get_all(nr)) assert(aa >= c);
        for (auto [val, cnt, idx]: X.get_all(nm)) {
            auto [l_root, r_root] = X.split_max_right(root, [&](S& s) { return get<0>(s) < val; });
            root = X.merge3(l_root, X.new_node({val, cnt, idx}), r_root);
        }
        X.free_subtree(nm);
        root = X.merge(root, nr);
    }
    vector<int> ANS(Q);
    for (auto [val, cnt, idx]: X.get_all(root)) ANS[idx] = cnt;
    return ANS;
}

void test_cf702F() {
    assert(solve_cf702F({{7, 5}, {3, 5}, {4, 3}}, {13, 14}) == vector<int>({2, 3}));
    assert(solve_cf702F({{100, 500}, {50, 499}}, {50, 200, 150, 100}) == vector<int>({1, 2, 2, 1}));
    For(it, 300) {
        int K = RNG(1, 8), Q = RNG(1, 8);
        vector<pair<int, int>> CQ(K);
        vector<int> query(Q);
        for (auto& [c, q]: CQ) c = RNG(1, 30), q = RNG(1, 5);
        for (auto& b: query) b = RNG(1, 100);
        auto order = CQ;
        sort(order.begin(), order.end(), [&](auto& a, auto& b) {
            if (a.second != b.second) return a.second > b.second;
            return a.first < b.first;
        });
        vector<int> brute(Q);
        For(q, Q) {
            int m = query[q];
            for (auto& [c, qq]: order) if (m >= c) m -= c, brute[q]++;
        }
        assert(solve_cf702F(CQ, query) == brute);
    }
}

// pool: freed nodes are reused, reset() reuses chunks
void test_pool() {
    SplayTree_Basic<int> ST;
    using np = decltype(ST)::np;
    vector<int> A(5000);
    iota(A.begin(), A.end(), 0);
    np root = ST.new_node(A);
    int used = ST.pool.used();
    assert(used == 5000);
    ST.free_subtree(root);
    root = ST.new_node(A);
    assert(ST.pool.used() == used);
    ST.reset();
    assert(ST.pool.used() == 0);
    root = ST.new_node(A);
    assert(ST.pool.used() == 5000 && ST.get_all(root) == A);
    // a destroyed tree hands its chunks to the next one
    { SplayTree_Basic<int> T2; T2.new_node(A); }
    SplayTree_Basic<int> T3(123); // size hint is accepted and ignored
    np r3 = T3.new_node(A);
    assert(T3.get_all(r3) == A);
}

// appending one node at a time builds a path of depth N:
// get_all / free_subtree / splay must not recurse
void test_deep_path() {
    const int N = 1000000;
    SplayTree_Commutative_Monoid<Monoid_Add<long long>> ST;
    using np = decltype(ST)::np;
    np root = nullptr;
    For(i, N) root = ST.merge(root, ST.new_node(i));
    auto all = ST.get_all(root);
    For(i, N) assert(all[i] == i);
    assert(ST.prod(root) == 1LL * N * (N - 1) / 2);
    assert(ST.get(root, 0) == 0);
    assert(ST.get(root, N / 2) == N / 2);
    ST.reverse(root, 0, N);
    all = ST.get_all(root);
    For(i, N) assert(all[i] == N - 1 - i);
    ST.free_subtree(root);
    For(i, N) root = ST.merge(ST.new_node(i), i ? root : nullptr);
    assert(ST.pool.used() == N);
    // splay from the deepest node without push_from_root done
    np c = root;
    while (c->r) c = c->r;
    ST.splay(c, false);
    root = c;
    assert(root->size == (unsigned int)N);
}

// keep node pointers: splay(node, false) must push the pending tags root -> node first
void test_node_handles() {
    using AM = ActedMonoid_Sum_Add<long long>;
    SplayTree_ActedMonoid<AM> ST;
    using np = decltype(ST)::np;
    For(it, 300) {
        ST.reset();
        int n = RNG(1, 30);
        vector<long long> val(n);
        vector<int> order(n);
        iota(order.begin(), order.end(), 0);
        For(i, n) val[i] = RNG(0, 100);
        vector<np> node(n);
        np root = nullptr;
        For(i, n) node[i] = ST.new_node(val[i]), root = ST.merge(root, node[i]);
        For(q, 300) {
            int t = RNG(0, 4);
            if (t == 0) {
                auto [l, r] = rand_lr(n);
                long long a = RNG(-10, 10);
                ST.apply(root, l, r, a);
                For(i, l, r) val[order[i]] += a;
            }
            if (t == 1) {
                auto [l, r] = rand_lr(n);
                ST.reverse(root, l, r);
                reverse(order.begin() + l, order.begin() + r);
            }
            if (t == 2) {
                int k = RNG(0, n + 1);
                auto [a, b] = ST.split(root, k);
                root = ST.merge(b, a);
                rotate(order.begin(), order.begin() + k, order.end());
            }
            if (t == 3) {
                int id = RNG(0, n);
                ST.splay(node[id], false);
                root = node[id];
                int pos = find(order.begin(), order.end(), id) - order.begin();
                assert((int)(root->l ? root->l->size : 0) == pos);
                assert(root->get() == val[id]);
                assert(root->size == (unsigned int)n && !root->p);
            }
        }
    }
}

void solve() {
    LL(a, b);
    print(a + b);
}

signed main() {
    test_node_handles();
    test_basic();
    test_monoid_affine();
    test_monoid_assign();
    test_commutative_monoid();
    test_acted_monoid();
    test_acted_set();
    test_cf702F();
    test_pool();
    test_deep_path();
    solve();
    return 0;
}
