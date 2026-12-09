#define PROBLEM "https://judge.yosupo.jp/problem/aplusb"
#include "library/template.hpp"

#include "library/random/base.hpp"
#include "library/monoid/monoid_add.hpp"
#include "library/monoid/monoid_min.hpp"
#include "library/datastructure/fenwick_tree/fenwicktree.hpp"
#include "library/datastructure/wavelet_matrix/dynamic_wavelet_matrix.hpp"

// weighted (Monoid_Add) against a plain vector, with random inserts / erases / value changes
template <typename Y>
void test_weighted(int LOG, int maxn, int Q) {
    using P = pair<Y, long long>;
    int n = RNG(0, maxn + 1);
    vector<P> A(n);
    for (auto& [y, t]: A) y = RNG(0, 1LL << LOG), t = RNG(-5, 6);
    Dynamic_Wavelet_Matrix<Y, Monoid_Add<long long>> W(n, [&](int i) { return A[i]; }, LOG);
    Y lim = Y(1) << LOG;
    auto rnd_y = [&]() -> Y { return RNG(-2, lim + 3); };
    For(Q) {
        int n = len(A);
        assert(W.size() == n);
        int op = RNG(0, 14);
        if (op == 0 && n < maxn * 2) {
            int i = RNG(0, n + 1);
            P p = {Y(RNG(0, lim)), RNG(-5, 6)};
            A.insert(A.begin() + i, p), W.insert(i, p.first, p.second);
            continue;
        }
        if (op == 1 && n > 0) {
            int i = RNG(0, n);
            A.erase(A.begin() + i), W.erase(i);
            continue;
        }
        if (n == 0) continue;
        int i = RNG(0, n);
        if (op == 2) {
            Y y = RNG(0, lim);
            A[i].first = y, W.set_value(i, y);
            continue;
        }
        if (op == 3) {
            long long t = RNG(-5, 6);
            A[i].second = t, W.set(i, t);
            continue;
        }
        if (op == 4) {
            long long t = RNG(-5, 6);
            A[i].second += t, W.add(i, t);
            continue;
        }
        if (op == 5) {
            assert(W.get(i) == A[i].first && W.weight(i) == A[i].second);
            continue;
        }
        int L = RNG(0, n + 1), R = RNG(0, n + 1);
        if (L > R) swap(L, R);
        Y y1 = rnd_y(), y2 = rnd_y();
        int c = 0, c1 = 0;
        long long s = 0, s1 = 0;
        For(j, L, R) {
            auto [y, t] = A[j];
            if (y1 <= y && y < y2) c++, s += t;
            if (y < y2) c1++, s1 += t;
        }
        assert(W.count(L, R, y1, y2) == c);
        assert(W.prod(L, R, y1, y2) == s);
        assert(W.prefix_count(L, R, y2) == c1);
        assert(W.prefix_prod(L, R, y2) == s1);
        assert(W.count_and_prod(L, R, y1, y2) == make_pair(c, s));
        assert(W.prefix_count_and_prod(L, R, y2) == make_pair(c1, s1));
        vector<P> B(A.begin() + L, A.begin() + R);
        stable_sort(B.begin(), B.end(), [](auto& a, auto& b) { return a.first < b.first; });
        if (L < R) {
            int k = RNG(0, R - L);
            assert(W.kth(L, R, k) == B[k].first);
            assert(W.kth_largest(L, R, k) == B[R - L - 1 - k].first);
            assert(W.template median<false>(L, R) == B[(R - L - 1) / 2].first);
            assert(W.template median<true>(L, R) == B[(R - L) / 2].first);
        }
        {
            int k = RNG(0, R - L + 1);
            long long t = 0;
            For(j, k) t += B[j].second;
            auto [y, tt] = W.kth_value_and_prod(L, R, k);
            assert(tt == t && y == (k == R - L ? W.INF : B[k].first));
            int k2 = RNG(k, R - L + 1);
            long long t2 = 0;
            For(j, k, k2) t2 += B[j].second;
            assert(W.prod_index_range(L, R, k, k2) == t2);
        }
        {
            Y nx = W.INF, pv = -W.INF;
            For(j, L, R) {
                Y y = A[j].first;
                if (y >= y1) chmin(nx, y);
                if (y <= y1) chmax(pv, y);
            }
            assert(W.next(L, R, y1) == nx);
            assert(W.prev(L, R, y1) == pv);
        }
        {
            // largest y with (number of values < y) <= K
            int K = RNG(0, R - L + 1);
            auto [y, cnt, t] = W.max_right(L, R, [&](Y, int c, long long) { return c <= K; });
            Y expect = (K == R - L ? W.INF : B[K].first);
            assert(y == expect);
            if (y != W.INF) {
                int cc = 0;
                long long ss = 0;
                For(j, L, R) if (A[j].first < y) cc++, ss += A[j].second;
                assert(cnt == cc && t == ss);
            }
            // smallest y with (number of values >= y) <= K
            auto [z, cz, tz] = W.min_left_many({{L, R}}, [&](Y, int c, long long) { return c <= K; });
            Y ez = (K == R - L ? Y(0) : B[R - L - 1 - K].first + 1);
            assert(z == ez);
            assert(W.min_left(L, R, [&](Y, int c, long long) { return c <= K; }) == make_tuple(z, cz, tz));
        }
    }
}

// counting only, starting from an empty array
void test_count(int LOG, int Q) {
    vector<int> A;
    Dynamic_Wavelet_Matrix<int> W(LOG);
    For(Q) {
        int n = len(A), op = RNG(0, 4);
        if (op <= 1 || n == 0) {
            int i = RNG(0, n + 1), y = RNG(0, 1 << LOG);
            A.insert(A.begin() + i, y), W.insert(i, y);
        } else if (op == 2) {
            int i = RNG(0, n);
            A.erase(A.begin() + i), W.erase(i);
        } else {
            int L = RNG(0, n + 1), R = RNG(0, n + 1);
            if (L > R) swap(L, R);
            int y1 = RNG(0, (1 << LOG) + 1), y2 = RNG(0, (1 << LOG) + 1), c = 0;
            For(j, L, R) c += (y1 <= A[j] && A[j] < y2);
            assert(W.count(L, R, y1, y2) == c);
            if (L < R) {
                vector<int> B(A.begin() + L, A.begin() + R);
                sort(B.begin(), B.end());
                int k = RNG(0, R - L);
                assert(W.kth(L, R, k) == B[k]);
            }
        }
    }
    For(i, len(A)) assert(W.get(i) == A[i]);
}

// inserts clustered at the front / back / one spot: exercises block splits that shift
// neighbours left or right, and the full rebuild when no gap is close
void test_pattern(int mode, int N) {
    vector<int> A;
    // a SEGTREE of the static matrix works too: only its MX is used
    Dynamic_Wavelet_Matrix<int, FenwickTree<Monoid_Add<long long>>> W(8);
    For(N) {
        int n = len(A), i = (mode == 0 ? 0 : mode == 1 ? n : n / 2), y = RNG(0, 256);
        A.insert(A.begin() + i, y), W.insert(i, y, y);
        if (RNG(0, 8) == 0) {
            int j = RNG(0, len(A));
            A.erase(A.begin() + j), W.erase(j);
        }
    }
    For(i, len(A)) assert(W.get(i) == A[i] && W.weight(i) == A[i]);
    For(200) {
        int n = len(A), L = RNG(0, n + 1), R = RNG(0, n + 1);
        if (L > R) swap(L, R);
        int y1 = RNG(0, 257), y2 = RNG(0, 257);
        long long s = 0;
        For(j, L, R) if (y1 <= A[j] && A[j] < y2) s += A[j];
        assert(W.prod(L, R, y1, y2) == s);
    }
    // erase almost everything (blocks become gaps, then the level shrinks)
    while (len(A) > 3) {
        int j = RNG(0, len(A));
        A.erase(A.begin() + j), W.erase(j);
    }
    For(i, len(A)) assert(W.get(i) == A[i]);
}

// log grows when a larger value arrives: start tiny, insert / set_value huge values
template <typename Y>
void test_grow(int Q) {
    vector<pair<Y, long long>> A = {{1, 1}, {0, 2}, {1, 3}};
    Dynamic_Wavelet_Matrix<Y, Monoid_Add<long long>> W(3, [&](int i) { return A[i]; });
    assert(W.log == 1);
    int maxlog = (is_same_v<Y, int> ? 30 : 62);
    For(Q) {
        int n = len(A), op = RNG(0, 3);
        Y y = RNG(0, (1LL << RNG(0, maxlog + 1)));
        long long t = RNG(0, 10);
        if (op == 0 || n == 0) {
            int i = RNG(0, n + 1);
            A.insert(A.begin() + i, {y, t}), W.insert(i, y, t);
        } else if (op == 1) {
            int i = RNG(0, n);
            A[i] = {y, t}, W.set_value(i, y, t);
        } else {
            int i = RNG(0, n);
            A[i].second += t, W.add(i, t);
        }
        n = len(A);
        int L = RNG(0, n + 1), R = RNG(0, n + 1);
        if (L > R) swap(L, R);
        Y y1 = RNG(0, (1LL << RNG(0, maxlog + 1)));
        int c = 0;
        long long s = 0;
        For(j, L, R) if (A[j].first < y1) c++, s += A[j].second;
        assert(W.prefix_count(L, R, y1) == c && W.prefix_prod(L, R, y1) == s);
        if (L < R) {
            vector<Y> B;
            For(j, L, R) B.emplace_back(A[j].first);
            sort(B.begin(), B.end());
            int k = RNG(0, R - L);
            assert(W.kth(L, R, k) == B[k] && W.kth_largest(L, R, k) == B[R - L - 1 - k]);
        }
    }
    For(i, len(A)) assert(W.get(i) == A[i].first && W.weight(i) == A[i].second);
}

// non-group monoid (min): products fold the weights instead of prefix differences
void test_min(int LOG, int Q) {
    vector<pair<int, int>> A;
    Dynamic_Wavelet_Matrix<int, Monoid_Min<int>> W(LOG);
    For(Q) {
        int n = len(A), op = RNG(0, 4);
        if (op <= 1 || n == 0) {
            int i = RNG(0, n + 1), y = RNG(0, 1 << LOG), t = RNG(0, 1000);
            A.insert(A.begin() + i, {y, t}), W.insert(i, y, t);
        } else if (op == 2) {
            int i = RNG(0, n);
            if (RNG(0, 2)) A.erase(A.begin() + i), W.erase(i);
            else { int t = RNG(0, 1000); A[i].second = t, W.set(i, t); }
        } else {
            int L = RNG(0, n + 1), R = RNG(0, n + 1);
            if (L > R) swap(L, R);
            int y1 = RNG(0, (1 << LOG) + 1), y2 = RNG(0, (1 << LOG) + 1), m = Monoid_Min<int>::unit();
            For(j, L, R) if (y1 <= A[j].first && A[j].first < y2) chmin(m, A[j].second);
            assert(W.prod(L, R, y1, y2) == m);
            int k = RNG(0, R - L + 1);
            vector<pair<int, int>> B(A.begin() + L, A.begin() + R);
            stable_sort(B.begin(), B.end(), [](auto& a, auto& b) { return a.first < b.first; });
            int mk = Monoid_Min<int>::unit();
            For(j, k) chmin(mk, B[j].second);
            assert(W.kth_value_and_prod(L, R, k).second == mk);
        }
    }
}

void test() {
    For(50) test_min(RNG(0, 7), 400);
    test_min(17, 20000);
    For(20) test_grow<int>(300);
    For(20) test_grow<long long>(300);
    For(mode, 3) test_pattern(mode, 30000);
    For(200) test_weighted<int>(RNG(0, 5), 20, 300);
    For(20) test_weighted<long long>(RNG(30, 63), 300, 3000);
    For(5) test_weighted<int>(10, 2000, 20000);
    For(100) test_count(RNG(0, 6), 1000);
    test_count(20, 100000);
    Dynamic_Wavelet_Matrix<int> W(vector<int>{3, 1, 4, 1, 5});
    assert(W.kth(0, 5, 2) == 3);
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
