#define PROBLEM "https://judge.yosupo.jp/problem/aplusb"
#include <library/template.hpp>
#include <library/random/base.hpp>
#include <library/enumerate/bits.hpp>
#include <library/enumerate/product.hpp>
#include <library/enumerate/partition.hpp>
#include <library/enumerate/permutation.hpp>
#include <library/enumerate/xor_range.hpp>
#include <library/enumerate/unlabeled_tree.hpp>
#include <library/datastructure/fastset.hpp>
#include <library/datastructure/bit_array.hpp>
#include <library/datastructure/hashmap.hpp>
#include <library/datastructure/hashset.hpp>
#include <library/datastructure/intervals.hpp>
#include <library/datastructure/segment_tree/dynamic_segtree.hpp>
#include <library/monoid/monoid_add.hpp>
#include <library/monoid/monoid_assign.hpp>
#include <library/acted_monoid/am_sum_assign.hpp>
#include <library/graph/base.hpp>
#include <library/graph/tree.hpp>
#include <library/graph/tree/fast_lca.hpp>
#include <library/graph/shortestpath/dijkstra.hpp>
#include <library/graph/bitset/transitive_closure.hpp>
#include <library/graph/find_vertex_cover.hpp>
#include <library/flow/maxflow.hpp>
#include <library/convex/nth_element_from_sorted_lists.hpp>
#include <library/convex/slope_trick/slope_trick_1.hpp>

// enumerate functions: old f(x) form, and f(x, end) form stopping after k calls
void test_end_flag() {
    For(100) {
        unsigned int s = RNG_64();
        vector<int> all;
        enumerate_all_bit(s, [&](int i) { all.emplace_back(i); });
        int k = RNG(0, len(all) + 1);
        vector<int> got;
        enumerate_all_bit(s, [&](int i, bool& end) {
            if (len(got) == k) { end = true; return; }
            got.emplace_back(i);
        });
        assert(got == vector<int>(all.begin(), all.begin() + k));

        unsigned int t = s & 0xfff;
        vector<unsigned int> subs;
        enumerate_all_subset<unsigned int, true>(t, [&](unsigned int u) { subs.emplace_back(u); });
        assert(len(subs) == (1 << popcount(t)) && subs.back() == 0);
        vector<unsigned int> got2;
        int k2 = RNG(0, len(subs) + 1);
        enumerate_all_subset<unsigned int, true>(t, [&](unsigned int u, bool& end) {
            if (len(got2) == k2) { end = true; return; }
            got2.emplace_back(u);
        });
        assert(got2 == vector<unsigned int>(subs.begin(), subs.begin() + k2));

        int n = RNG(1, 300);
        FastSet fs(n);
        Bit_Array ba(n);
        vector<int> in;
        For(i, n) if (RNG(0, 3) == 0) fs.insert(i), ba[i] = 1, in.emplace_back(i);
        int k3 = RNG(0, len(in) + 1);
        vector<int> g3, g4;
        fs.enumerate(0, n, [&](int i, bool& end) { if (len(g3) == k3) { end = true; return; } g3.emplace_back(i); });
        ba.enumerate(0, n, [&](int i, bool& end) { if (len(g4) == k3) { end = true; return; } g4.emplace_back(i); });
        assert(g3 == vector<int>(in.begin(), in.begin() + k3) && g4 == g3);
        vector<int> g5;
        fs.enumerate(0, n, [&](int i) { g5.emplace_back(i); });
        assert(g5 == in);
    }
    // product / partition / permutation: stop after k
    {
        vector<vector<int>> all, got;
        enumerate_product({2, 3, 2}, [&](vector<int>& p) { all.emplace_back(p); });
        assert(len(all) == 12);
        enumerate_product({2, 3, 2}, [&](vector<int>& p, bool& end) { got.emplace_back(p); if (len(got) == 5) end = true; });
        assert(got == vector<vector<int>>(all.begin(), all.begin() + 5));
        all.clear(), got.clear();
        enumerate_partition(8, [&](vector<int>& p) { all.emplace_back(p); });
        assert(len(all) == 22);
        enumerate_partition(8, [&](vector<int>& p, bool& end) { got.emplace_back(p); if (len(got) == 7) end = true; });
        assert(got == vector<vector<int>>(all.begin(), all.begin() + 7));
        int cnt = 0;
        enumerate_permutation(5, [&](vector<int>& A) { ++cnt; });
        assert(cnt == 120);
        cnt = 0;
        enumerate_permutation(5, [&](vector<int>& A, bool& end) { if (++cnt == 30) end = true; });
        assert(cnt == 30);
        cnt = 0;
        enumerate_unlabeled_tree(8, [&](auto e) { ++cnt; });
        assert(cnt == 23);
        int cnt2 = 0;
        enumerate_unlabeled_tree(8, [&](auto e, bool& end) { if (++cnt2 == 10) end = true; });
        assert(cnt2 == 10);
    }
    // xor_range: pieces cover {x : lo <= x ^ a < hi}
    For(200) {
        unsigned long long a = RNG(0, 64), lo = RNG(0, 64), hi = RNG(0, 65);
        if (lo > hi) swap(lo, hi);
        vector<int> cover(128);
        xor_range(a, lo, hi, [&](unsigned long long L, unsigned long long R) { For(x, L, R) cover[x]++; });
        For(x, 128) assert(cover[x] == ((lo <= (x ^ a) && (x ^ a) < hi) ? 1 : 0));
        int pieces = 0, stop = RNG(1, 4);
        xor_range(a, lo, hi, [&](unsigned long long, unsigned long long, bool& end) { if (++pieces == stop) end = true; });
        assert(pieces <= stop);
    }
    // hashmap / hashset / intervals / dynamic segtree
    {
        HashMap<int> hm(10);
        HashSet<unsigned long long> hs(3);
        For(i, 100) hm[i * 7] = i, hs.insert(i * 13);
        For(i, 100) assert(hs[i * 13] && !hs[i * 13 + 1]);
        assert(hs.size() == 100);
        int c1 = 0, c2 = 0, c3 = 0;
        hm.enumerate([&](unsigned long long k, int v) { assert(int(k) == 7 * v); ++c1; });
        hm.enumerate([&](unsigned long long, int, bool& end) { if (++c2 == 40) end = true; });
        hs.enumerate_all([&](unsigned long long k, bool& end) { assert(k % 13 == 0); if (++c3 == 50) end = true; });
        assert(c1 == 100 && c2 == 40 && c3 == 50);

        Intervals_Fast<int> I(100, -1);
        Intervals<int> J(-1);
        For(i, 10) I.set(10 * i, 10 * i + 5, i), J.set(10 * i, 10 * i + 5, i);
        int d1 = 0, d2 = 0;
        I.enumerate_range(0, 100, [&](int l, int r, int x, bool& end) { if (++d1 == 4) end = true; });
        J.enumerate_range(0, 100, [&](long long l, long long r, int x, bool& end) { if (++d2 == 4) end = true; });
        assert(d1 == 4 && d2 == 4);

        Dynamic_SegTree<Monoid_Add<long long>, false> seg(1000, 0, 100);
        auto root = seg.new_root();
        For(i, 20) root = seg.set(root, 5 * i, i);
        vector<long long> idx;
        seg.enumerate(root, [&](long long i, long long x, bool& end) { idx.emplace_back(i); if (len(idx) == 3) end = true; });
        assert(len(idx) == 3);
    }
}

// Monoid_Assign / ActedMonoid_Sum_Assign default "none" value
void test_assign_default() {
    static_assert(Monoid_Assign<long long>::unit() == numeric_limits<long long>::max());
    static_assert(Monoid_Assign<int, -1>::unit() == -1);
    // assigning 0 or -1 is a real assignment with the default none value
    using AM = ActedMonoid_Sum_Assign<long long>;
    using MA = AM::Monoid_A;
    assert(AM::act(10, 0, 3) == 0);
    assert(AM::act(10, -1, 3) == -3);
    assert(AM::act(10, MA::unit(), 3) == 10);
    assert(MA::op(5, MA::unit()) == 5 && MA::op(5, -1) == -1);
}

void test_graph() {
    For(200) {
        int N = RNG(1, 30);
        // tree: Fast_Lca vs Tree::lca
        Graph<int, 0> T(N);
        For(v, 1, N) T.add(RNG(0, v), v);
        T.build();
        Tree<decltype(T)> tree(T, RNG(0, N));
        Fast_Lca<decltype(tree)> fl(tree);
        For(30) {
            int a = RNG(0, N), b = RNG(0, N);
            assert(fl.lca(a, b) == tree.lca(a, b));
            assert(fl.dist(a, b) == tree.dist(a, b));
        }
        // enumerate_child with early stop
        For(v, N) {
            auto ch = tree.collect_child(v);
            vector<int> got;
            int k = RNG(0, len(ch) + 1);
            tree.enumerate_child(v, [&](int c, bool& end) { if (len(got) == k) { end = true; return; } got.emplace_back(c); });
            assert(got == vector<int>(ch.begin(), ch.begin() + k));
        }

        // directed graph: dijkstra_from_dist vs dijkstra from several sources,
        // transitive_closure vs BFS
        Graph<long long, 1> G(N);
        int M = RNG(0, 3 * N);
        vector<Bit_Array> adj(N, Bit_Array(N));
        For(M) {
            int a = RNG(0, N), b = RNG(0, N);
            G.add(a, b, RNG(0, 10));
            adj[a][b] = 1;
        }
        G.build();
        vector<int> vs;
        For(v, N) if (RNG(0, 4) == 0) vs.emplace_back(v);
        auto [d1, p1, r1] = dijkstra<long long>(G, vs);
        vector<long long> init(N, numeric_limits<long long>::max() / 2);
        for (int v : vs) init[v] = 0;
        auto [d2, p2, r2] = dijkstra_from_dist<long long>(G, init);
        assert(d1 == d2);
        // offsets: dist = min over sources (offset + d)
        vector<long long> off(N, numeric_limits<long long>::max() / 2);
        for (int v : vs) off[v] = RNG(0, 20);
        auto [d3, p3, r3] = dijkstra_from_dist<long long>(G, off);
        For(v, N) {
            long long best = numeric_limits<long long>::max() / 2;
            for (int s : vs) {
                auto [ds, ps] = dijkstra<long long>(G, s);
                if (ds[v] < numeric_limits<long long>::max() / 2) chmin(best, off[s] + ds[v]);
            }
            assert(d3[v] == best);
        }
        auto C = transitive_closure(adj);
        For(s, N) {
            vector<int> seen(N);
            vector<int> st;
            for (auto& e : G[s]) if (!seen[e.to]) seen[e.to] = 1, st.emplace_back(e.to);
            while (len(st)) {
                int v = st.back(); st.pop_back();
                for (auto& e : G[v]) if (!seen[e.to]) seen[e.to] = 1, st.emplace_back(e.to);
            }
            For(t, N) assert(C[s][t] == seen[t]);
        }
    }
}

// find_vertex_cover vs brute force
void test_vertex_cover() {
    For(300) {
        int N = RNG(1, 9), K = RNG(0, N + 1);
        Graph<int, 0> G(N);
        vector<pair<int, int>> E;
        For(a, N) For(b, a + 1, N) if (RNG(0, 3) == 0) G.add(a, b), E.emplace_back(a, b);
        G.build();
        int best = N;
        For(s, 1 << N) {
            bool ok = true;
            for (auto [a, b] : E) if (!(s >> a & 1) && !(s >> b & 1)) ok = false;
            if (ok) chmin(best, popcount(s));
        }
        auto S = find_vertex_cover(G, K);
        if (best == 0 || best > K) {
            assert(S.empty());
        } else {
            assert(0 < len(S) && len(S) <= K);
            vector<int> in(N);
            for (int v : S) in[v] = 1;
            for (auto [a, b] : E) assert(in[a] || in[b]);
        }
    }
}

// MaxFlow::change_capacity vs rebuilding
void test_change_capacity() {
    For(300) {
        int N = RNG(2, 8), M = RNG(1, 15);
        vector<tuple<int, int, long long>> E(M);
        for (auto& [a, b, c] : E) a = RNG(0, N), b = RNG(0, N), c = RNG(0, 10);
        MaxFlow<long long> F(N, 0, N - 1);
        for (auto& [a, b, c] : E) F.add(a, b, c);
        For(5) {
            if (RNG(0, 2)) F.flow();
            int i = RNG(0, M);
            get<2>(E[i]) = RNG(0, 10);
            F.change_capacity(i, get<2>(E[i]));
            MaxFlow<long long> G(N, 0, N - 1);
            for (auto& [a, b, c] : E) G.add(a, b, c);
            assert(F.flow() == G.flow());
        }
    }
}

// nth_element_from_sorted_lists: MINIMIZE = false takes the K largest of descending lists
void test_nth_element() {
    For(300) {
        int N = RNG(1, 6);
        vector<vector<long long>> L(N);
        vector<long long> S(N), pool;
        set<long long> used;
        For(i, N) {
            int len_ = RNG(0, 6);
            For(len_) {
                long long x;
                do x = RNG(-50, 50); while (used.count(x));
                used.insert(x), L[i].emplace_back(x);
            }
            sort(L[i].rbegin(), L[i].rend());
            S[i] = len_;
            for (auto x : L[i]) pool.emplace_back(x);
        }
        long long sum = len(pool);
        long long K = RNG(0, sum + 1);
        auto f = [&](int i, long long j) -> long long { return L[i][j]; };
        auto A = nth_element_from_sorted_lists<long long, false>(S, K, f);
        sort(pool.rbegin(), pool.rend());
        set<long long> top(pool.begin(), pool.begin() + K);
        For(i, N) For(j, S[i]) assert((j < A[i]) == (top.count(L[i][j]) > 0));
        // default MINIMIZE = true on ascending lists
        For(i, N) reverse(L[i].begin(), L[i].end());
        auto B = nth_element_from_sorted_lists<long long>(S, K, f);
        set<long long> bot(pool.end() - K, pool.end());
        For(i, N) For(j, S[i]) assert((j < B[i]) == (bot.count(L[i][j]) > 0));
    }
}

// Slope_Trick_1::add_linear on a function built by add_abs, against brute force
void test_slope_trick_1() {
    Slope_Trick_1 ST;
    For(300) {
        long long L = RNG(-10, 0), R = RNG(1, 10);
        auto f = ST.segment_func(L, R, 0, 0);
        vector<__int128> g(R - L + 1, 0);
        For(10) {
            if (RNG(0, 2)) {
                long long a = RNG(L, R + 1);
                f = ST.add_abs(f, a);
                For(x, L, R + 1) g[x - L] += abs(x - a);
            } else {
                long long a = RNG(-2, 3), b = RNG(-5, 6);
                f = ST.add_linear(f, a, b);
                For(x, L, R + 1) g[x - L] += a * x + b;
            }
            For(x, L, R + 1) assert(ST.eval(f, x) == g[x - L]);
        }
    }
}

void test() {
    test_end_flag();
    test_assign_default();
    test_graph();
    test_vertex_cover();
    test_change_capacity();
    test_nth_element();
    test_slope_trick_1();
}

void solve() {
    int a, b;
    cin >> a >> b;
    cout << a + b << "\n";
}

signed main() {
    test();
    solve();
    return 0;
}
