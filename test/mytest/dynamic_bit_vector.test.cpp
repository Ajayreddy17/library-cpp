#define PROBLEM "https://judge.yosupo.jp/problem/aplusb"
#include "library/template.hpp"

#include "library/random/base.hpp"
#include "library/monoid/monoid_add.hpp"
#include "library/monoid/monoid_min.hpp"
#include "library/datastructure/wavelet_matrix/dynamic_bit_vector.hpp"

// mode 0: random positions, 1: always at the front, 2: always at the back, 3: middle
template <typename Mono>
void test(int n0, int Q, int mode) {
    using T = typename Mono::value_type;
    constexpr bool W = !is_same_v<Mono, Monoid_Dummy>;
    vector<pair<bool, T>> A(n0);
    for (auto& [b, t]: A) b = RNG(0, 2), t = (W ? T(RNG(-50, 50)) : T());
    Dynamic_Bit_Vector<Mono> V(n0, [&](int i) { return A[i]; });
    For(Q) {
        int n = len(A), op = RNG(0, 10);
        assert(V.size() == n);
        if (op <= 2 || n == 0) {
            int i = (mode == 0 ? RNG(0, n + 1) : mode == 1 ? 0 : mode == 2 ? n : n / 2);
            bool b = RNG(0, 2);
            T t = (W ? T(RNG(-50, 50)) : T());
            int c = 0;
            For(j, i) c += A[j].first;
            assert(V.insert(i, b, t) == c);
            A.insert(A.begin() + i, {b, t});
            continue;
        }
        int i = RNG(0, n);
        if (op == 3) {
            int c = 0;
            For(j, i) c += A[j].first;
            auto [a, b] = V.erase(i);
            assert(a == c && b == A[i].first);
            A.erase(A.begin() + i);
            continue;
        }
        if (op == 4) {
            bool b = RNG(0, 2);
            A[i].first = b, V.set(i, b);
            continue;
        }
        if constexpr (W) {
            if (op == 5) {
                T t = RNG(-50, 50);
                if (RNG(0, 2)) A[i].second = t, V.set_weight(i, t);
                else A[i].second = Mono::op(A[i].second, t), V.multiply_weight(i, t);
                continue;
            }
        }
        int L = RNG(0, n + 1), R = RNG(0, n + 1);
        if (L > R) swap(L, R);
        int c = 0, cl = 0;
        T s = Mono::unit();
        For(j, L) cl += A[j].first;
        For(j, L, R) c += A[j].first, s = Mono::op(s, A[j].second);
        assert(V.count_prefix(L) == cl && V.count_prefix(L, false) == L - cl);
        assert(V.count(L, R) == c && V.count(L, R, false) == R - L - c);
        assert(V.count_prefix_pair(L, R) == make_pair(cl, cl + c));
        if constexpr (W) assert(V.prod(L, R) == s);
        assert(V[i] == A[i].first && V.get(i) == A[i].first);
        assert(V.access_rank(i).first == V.count_prefix(i));
        if constexpr (W) assert(V.weight(i) == A[i].second);
        // select
        int ones = 0;
        for (auto& [b, t]: A) ones += b;
        assert(V.count_all() == ones && V.count_all(false) == n - ones);
        bool f = RNG(0, 2);
        int k = RNG(-1, n + 1), expect = -1;
        for (int j = 0, cnt = 0; j < n; ++j) {
            if (A[j].first == f) {
                if (cnt == k) {
                    expect = j;
                    break;
                }
                cnt++;
            }
        }
        assert(V.select(k, f) == expect);
    }
    string s;
    for (auto& [b, t]: A) s += char('0' + b);
    assert(V.to_string() == s);
    // erase down to empty, then grow again
    while (len(A)) {
        int i = RNG(0, len(A));
        V.erase(i), A.erase(A.begin() + i);
    }
    assert(V.size() == 0 && V.count_all() == 0);
    For(i, 100) V.insert(i, i & 1);
    assert(V.count(0, 100) == 50 && V.select(10) == 21 && V.select(10, false) == 20);
}

// Dynamic_Symbol_Vector<Mono, 2>: 2-bit symbols, against a plain vector
template <typename Mono>
void test_symbol(int n0, int Q) {
    using T = typename Mono::value_type;
    constexpr bool W = !is_same_v<Mono, Monoid_Dummy>;
    vector<pair<int, T>> A(n0);
    for (auto& [c, t]: A) c = RNG(0, 4), t = (W ? T(RNG(-50, 50)) : T());
    Dynamic_Symbol_Vector<Mono, 2> V(n0, [&](int i) { return A[i]; });
    auto rk = [&](int p, int c) {
        int r = 0;
        For(j, p) r += A[j].first == c;
        return r;
    };
    For(Q) {
        int n = len(A), op = RNG(0, 8);
        assert(V.size() == n);
        if (op <= 1 || n == 0) {
            int i = RNG(0, n + 1), c = RNG(0, 4);
            T t = (W ? T(RNG(-50, 50)) : T());
            assert(V.insert(i, c, t) == rk(i, c));
            A.insert(A.begin() + i, {c, t});
            continue;
        }
        int i = RNG(0, n);
        if (op == 2) {
            auto [r, c] = V.erase(i);
            assert(c == A[i].first && r == rk(i, c));
            A.erase(A.begin() + i);
            continue;
        }
        if (op == 3) {
            int c = RNG(0, 4);
            A[i].first = c, V.set_symbol(i, c);
            continue;
        }
        if constexpr (W) {
            if (op == 4) {
                T t = RNG(-50, 50);
                if (RNG(0, 2)) A[i].second = t, assert(V.set_weight(i, t).second == A[i].first);
                else A[i].second = Mono::op(A[i].second, t), V.multiply_weight(i, t);
                continue;
            }
        }
        int L = RNG(0, n + 1), R = RNG(0, n + 1);
        if (L > R) swap(L, R);
        auto ra = V.rank_all(L);
        For(c, 4) assert(ra[c] == rk(L, c) && V.rank(L, c) == ra[c]);
        auto [r, c] = V.access_rank(i);
        assert(c == A[i].first && r == rk(i, c) && V.get(i) == c);
        if constexpr (W) {
            T s = Mono::unit();
            For(j, L, R) s = Mono::op(s, A[j].second);
            assert(V.prod(L, R) == s && V.weight(i) == A[i].second);
        }
        int q = RNG(0, 4), cntq = 0;
        for (auto& [x, t]: A) cntq += x == q;
        assert(V.count_all(q) == cntq);
        int k = RNG(-1, cntq + 1), expect = -1;
        for (int j = 0, m = 0; j < n; ++j) {
            if (A[j].first == q) {
                if (m == k) {
                    expect = j;
                    break;
                }
                m++;
            }
        }
        assert(V.select(k, q) == expect);
    }
    string s;
    for (auto& [c, t]: A) s += char('0' + c);
    assert(V.to_string() == s);
}

void test() {
    For(mode, 2) {
        For(200) test_symbol<Monoid_Dummy>(RNG(0, 100), 300);
        For(200) test_symbol<Monoid_Add<long long>>(RNG(0, 100), 300);
        For(100) test_symbol<Monoid_Min<int>>(RNG(0, 100), 300);
    }
    test_symbol<Monoid_Add<long long>>(3000, 20000);
    test_symbol<Monoid_Min<int>>(3000, 20000);
    For(mode, 4) {
        For(300) test<Monoid_Dummy>(RNG(0, 100), 300, mode);
        For(300) test<Monoid_Add<long long>>(RNG(0, 100), 300, mode);
        For(100) test<Monoid_Min<int>>(RNG(0, 100), 300, mode);
        test<Monoid_Add<long long>>(RNG(0, 3000), 20000, mode);
        test<Monoid_Dummy>(RNG(0, 3000), 20000, mode);
    }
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
