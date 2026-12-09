#define PROBLEM "https://judge.yosupo.jp/problem/aplusb"
#include <library/template.hpp>
#include <library/datastructure/segment_tree/range_min.hpp>
#include <library/datastructure/segment_tree/range_max.hpp>
#include <library/datastructure/segment_tree/range_minmax.hpp>
#include <library/datastructure/segment_tree/dynamic_lazy_segtree.hpp>
#include <library/datastructure/segment_tree/dynamic_lazy_segtree_sparse.hpp>
#include <library/acted_monoid/am_sum_add.hpp>
#include <library/acted_monoid/am_summax_assign.hpp>
#include <library/random/base.hpp>

// Range_Min / Range_Max / Range_MinMax against a vector
template <typename T>
void test_range_min_max() {
    const T INF = numeric_limits<T>::max() / 2;
    for (int n : {0, 1, 2, 7, 8, 9, 15, 16, 17, 63, 64, 65, 300, 1000, 5000}) {
        T K = (RNG(0, 2) ? 10 : 1000000000);
        vector<T> A(n);
        for (auto& a : A) a = RNG(-K, K + 1);
        Range_Min<T> smin(A);
        Range_Max<T> smax(A);
        Range_MinMax<T> smm(A);
        For(q, 3000) {
            int t = RNG(0, 5);
            if (t == 0 && n) {  // set / multiply
                int i = RNG(0, n);
                T x = RNG(-K, K + 1);
                if (RNG(0, 2)) {
                    A[i] = x;
                    smin.set(i, x), smax.set(i, x), smm.set(i, x);
                } else {
                    // multiply = min for Range_Min; check it separately on a copy
                    T old = A[i];
                    smin.multiply(i, x);
                    assert(smin.get(i) == min(old, x));
                    smin.set(i, old);
                }
            }
            int l = RNG(0, n + 1), r = RNG(0, n + 1);
            if (l > r) swap(l, r);
            if (t == 1) {  // prod
                T mn = INF, mx = -INF;
                For(i, l, r) chmin(mn, A[i]), chmax(mx, A[i]);
                assert(smin.prod(l, r) == mn);
                assert(smax.prod(l, r) == mx);
                assert(smm.prod(l, r) == make_pair(mn, mx));
            }
            if (t == 2) {  // max_right
                T lim = RNG(-K, K + 1);
                int naive = l;
                while (naive < n && A[naive] >= lim) ++naive;
                assert(smin.max_right(l, [&](T x) { return x >= lim; }) == naive);
                naive = l;
                while (naive < n && A[naive] <= lim) ++naive;
                assert(smax.max_right(l, [&](T x) { return x <= lim; }) == naive);
                T lo = RNG(-K, K + 1), hi = RNG(-K, K + 1);
                if (lo > hi) swap(lo, hi);
                naive = l;
                while (naive < n && lo <= A[naive] && A[naive] <= hi) ++naive;
                assert(smm.max_right(l, [&](pair<T, T> p) { return lo <= p.first && p.second <= hi; }) == naive);
            }
            if (t == 3) {  // min_left
                T lim = RNG(-K, K + 1);
                int naive = r;
                while (naive > 0 && A[naive - 1] >= lim) --naive;
                assert(smin.min_left(r, [&](T x) { return x >= lim; }) == naive);
                naive = r;
                while (naive > 0 && A[naive - 1] <= lim) --naive;
                assert(smax.min_left(r, [&](T x) { return x <= lim; }) == naive);
                T lo = RNG(-K, K + 1), hi = RNG(-K, K + 1);
                if (lo > hi) swap(lo, hi);
                naive = r;
                while (naive > 0 && lo <= A[naive - 1] && A[naive - 1] <= hi) --naive;
                assert(smm.min_left(r, [&](pair<T, T> p) { return lo <= p.first && p.second <= hi; }) == naive);
            }
            if (t == 4) {
                assert(smin.get_all() == A);
                assert(smax.get_all() == A);
                if (n) assert(smin.prod_all() == *min_element(A.begin(), A.end()));
            }
        }
    }
}

// Dynamic_Lazy_SegTree and Dynamic_Lazy_SegTree_Sparse (sum, range add) against a vector,
// with a non-trivial default product; persistent versions keep every old version
template <bool PERSISTENT>
void test_dynamic_lazy() {
    using AM = ActedMonoid_Sum_Add<long long>;
    For(rep, 200) {
        long long L0 = RNG(-20, 5), N = RNG(0, 40), R0 = L0 + N;
        // untouched cell i has value i - L0 + 1 (>= 1); all values stay >= 0 so that
        // prefix sums are monotone for max_right / min_left
        auto def = [L0](long long l, long long r) -> long long { return (l + r - 1 - 2 * L0 + 2) * (r - l) / 2; };
        Dynamic_Lazy_SegTree<AM, PERSISTENT, decltype(def)> X(L0, R0, def);
        Dynamic_Lazy_SegTree_Sparse<AM, PERSISTENT, decltype(def)> Y(L0, R0, def);
        vector<long long> init(N);
        For(i, N) init[i] = i + 1;
        vector<vector<long long>> A = {init};
        vector<typename decltype(X)::np> rx = {X.new_root()};
        vector<typename decltype(Y)::np> ry = {Y.new_root()};
        For(q, 300) {
            int ver = (PERSISTENT ? RNG(0, len(A)) : len(A) - 1);
            auto B = A[ver];
            auto x = rx[ver];
            auto y = ry[ver];
            long long l = RNG(L0, R0 + 1), r = RNG(L0, R0 + 1);
            if (l > r) swap(l, r);
            int t = RNG(0, 6);
            if (t == 0 && N) {  // set
                long long i = RNG(L0, R0), v = RNG(0, 100);
                B[i - L0] = v;
                x = X.set(x, i, v), y = Y.set(y, i, v);
            }
            if (t == 1 && N) {  // multiply (= add)
                long long i = RNG(L0, R0), v = RNG(0, 100);
                B[i - L0] += v;
                x = X.multiply(x, i, v), y = Y.multiply(y, i, v);
            }
            if (t == 2) {  // apply
                long long v = RNG(0, 100);
                For(i, l, r) B[i - L0] += v;
                x = X.apply(x, l, r, v), y = Y.apply(y, l, r, v);
            }
            if (t == 3) {  // prod
                long long s = 0;
                For(i, l, r) s += B[i - L0];
                assert(X.prod(x, l, r) == s);
                assert(Y.prod(y, l, r) == s);
            }
            if (t == 4) {  // max_right / min_left with prefix sums <= lim
                long long lim = RNG(0, 400);
                auto chk = [&](long long s) { return s <= lim; };
                long long s = 0, naive = l;
                while (naive < R0 && s + B[naive - L0] <= lim) s += B[naive - L0], ++naive;
                assert(X.max_right(x, l, chk) == naive);
                assert(Y.max_right(y, l, chk) == naive);
                s = 0, naive = r;
                while (naive > L0 && s + B[naive - 1 - L0] <= lim) s += B[naive - 1 - L0], --naive;
                assert(X.min_left(x, r, chk) == naive);
                assert(Y.min_left(y, r, chk) == naive);
            }
            if (t == 5 && PERSISTENT) {  // copy_interval from another version, then add v
                int o = RNG(0, len(A));
                long long v = RNG(0, 100);
                For(i, l, r) B[i - L0] = A[o][i - L0] + v;
                if constexpr (PERSISTENT) x = X.copy_interval(x, rx[o], l, r, v);
                y = nullptr;  // sparse version has no copy_interval: rebuild it below
                y = Y.new_root();
                For(i, N) if (B[i] != i + 1) y = Y.set(y, L0 + i, B[i]);
            }
            A.emplace_back(B), rx.emplace_back(x), ry.emplace_back(y);
            if (!PERSISTENT) A.erase(A.begin()), rx.erase(rx.begin()), ry.erase(ry.begin());
        }
        // every stored version still matches
        For(v, len(A)) For(i, N) {
            assert(X.prod(rx[v], L0 + i, L0 + i + 1) == A[v][i]);
            assert(Y.get(ry[v], L0 + i) == A[v][i]);
        }
        // enumerate visits created leaves in order and can stop early
        long long last = L0 - 1;
        int cnt = 0;
        X.enumerate(rx.back(), [&](long long i, long long val, bool& end) {
            assert(last < i && val == A.back()[i - L0]);
            last = i;
            if (++cnt == 3) end = true;
        });
        assert(cnt <= 3);
    }
}

void test() {
    test_range_min_max<int>();
    test_range_min_max<long long>();
    test_dynamic_lazy<false>();
    test_dynamic_lazy<true>();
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
