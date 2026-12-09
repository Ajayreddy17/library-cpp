#define PROBLEM "https://judge.yosupo.jp/problem/aplusb"
#include "library/template.hpp"
#include "library/random/base.hpp"
#include "library/random/shuffle.hpp"
#include "library/util/pop.hpp"
#include "library/convex/slope_trick/slope_trick_super.hpp"

const long long INF = numeric_limits<long long>::max() / 2;

// random tree of add / min-plus convolution over segment functions, against a dp table
void test(int N, bool from_zero, int add_prob) {
    Slope_Trick_Super<long long> ST;
    using F = typename decltype(ST)::FUNC;
    vector<int> L(2 * N - 1), R(2 * N - 1), A(N), B(N);
    vector<int> I(N);
    For(i, N) I[i] = i;
    For(i, N) {
        L[i] = RNG(0, 5);
        if (from_zero) L[i] = 0;
        R[i] = RNG(0, 5);
        if (L[i] > R[i]) swap(L[i], R[i]);
        A[i] = RNG(-3, 4);
        B[i] = RNG(-3, 4);
    }
    vector<vector<long long>> dp(2 * N - 1);
    vector<F> func(2 * N - 1);
    For(i, N) {
        dp[i].resize(R[i] + 1, INF);
        For(x, L[i], R[i] + 1) dp[i][x] = A[i] * x + B[i];
        func[i] = ST.segment_func(L[i], R[i], A[i], B[i]);
        For(x, L[i], R[i] + 1) assert(ST.eval(func[i], x) == dp[i][x]);
    }
    For(i, N, 2 * N - 1) {
        shuffle(I);
        int t = (RNG(0, 100) < add_prob ? 0 : 1);
        int a = POP(I), b = POP(I);
        I.emplace_back(i);
        if (dp[a].empty() || dp[b].empty()) continue;
        if (t == 0) {
            L[i] = max(L[a], L[b]);
            R[i] = min(R[a], R[b]);
            if (L[i] > R[i]) continue;
            dp[i].assign(R[i] + 1, INF);
            For(x, L[i], R[i] + 1) dp[i][x] = dp[a][x] + dp[b][x];
            F f = func[a], g = func[b];
            ST.restrict_domain(f, L[i], R[i]);
            ST.restrict_domain(g, L[i], R[i]);
            func[i] = ST.add(f, g);
        }
        if (t == 1) {
            L[i] = L[a] + L[b];
            R[i] = R[a] + R[b];
            dp[i].assign(R[i] + 1, INF);
            For(x1, L[a], R[a] + 1) For(x2, L[b], R[b] + 1) chmin(dp[i][x1 + x2], dp[a][x1] + dp[b][x2]);
            func[i] = ST.convolve(func[a], func[b]);
        }
        vector<long long> X(R[i] + 1, INF);
        For(x, L[i], R[i] + 1) X[x] = ST.eval(func[i], x);
        assert(func[i].x0 == L[i] && func[i].x1 == R[i]);
        assert(X == dp[i]);
        auto [fx, x] = ST.get_min(func[i]);
        assert(L[i] <= x && x <= R[i]);
        assert(*min_element(X.begin(), X.end()) == fx && X[x] == fx);
    }
    int i = 2 * N - 2;
    if (dp[i].empty()) return;
    int t = RNG(0, 3);
    if (t == 0) {
        For(x, L[i] + 1, R[i] + 1) chmin(dp[i][x], dp[i][x - 1]);
        ST.clear_right(func[i]);
    }
    if (t == 2) {
        Frr(x, L[i] + 1, R[i] + 1) chmin(dp[i][x - 1], dp[i][x]);
        ST.clear_left(func[i]);
    }
    vector<long long> X(R[i] + 1, INF);
    For(x, L[i], R[i] + 1) X[x] = ST.eval(func[i], x);
    assert(func[i].x0 == L[i] && func[i].x1 == R[i]);
    assert(X == dp[i]);
}

// adding (x-1)+ between (x-0)+ and (x-2)+ many times:
// inserting without splaying would turn the tree into a path here
void test_repeated_middle_insert() {
    constexpr int N = 20000;
    Slope_Trick_Super<long long> ST;
    auto f = ST.segment_func(-1LL, 4LL, 0LL, 0LL);
    ST.add_x_minus_a(f, 0);
    ST.add_x_minus_a(f, 2);
    For(N) ST.add_x_minus_a(f, 1);
    assert(f.size() == N + 2);
    assert(ST.eval(f, -1) == 0);
    assert(ST.eval(f, 0) == 0);
    assert(ST.eval(f, 1) == 1);
    assert(ST.eval(f, 2) == N + 2);
    assert(ST.eval(f, 4) == 3LL * N + 6);
}

void test_sum_all_duplicate_breakpoints() {
    constexpr int N = 1000;
    Slope_Trick_Super<long long> ST;
    using F = typename decltype(ST)::FUNC;
    vector<F> funcs;
    For(N) {
        auto f = ST.segment_func(-1LL, 4LL, 0LL, 0LL);
        ST.add_x_minus_a(f, 1);
        funcs.emplace_back(f);
    }
    auto f = ST.sum_all(funcs);
    assert(f.size() == N);
    assert(ST.eval(f, -1) == 0);
    assert(ST.eval(f, 1) == 0);
    assert(ST.eval(f, 4) == 3LL * N);
}

void test_unite_cancellation_and_lazy_shift() {
    Slope_Trick_Super<long long> ST;
    vector<pair<long long, long long>> p = {{-1, 0}, {1, 0}, {4, 3}};
    vector<pair<long long, long long>> q = {{-1, 0}, {1, 0}, {4, -3}};
    auto f = ST.from_points(p);
    auto g = ST.from_points(q);
    f = ST.add(f, g);
    assert(f.size() == 2);
    For(x, -1, 5) assert(ST.eval(f, x) == 0);

    f = ST.segment_func(-1LL, 4LL, 0LL, 0LL);
    ST.add_x_minus_a(f, 0);
    ST.add_x_minus_a(f, 2);
    ST.shift(f, 5, 7);
    g = ST.segment_func(4LL, 9LL, 0LL, 0LL);
    ST.add_x_minus_a(g, 6);
    f = ST.add(f, g);
    assert(ST.eval(f, 4) == 7);
    assert(ST.eval(f, 5) == 7);
    assert(ST.eval(f, 6) == 8);
    assert(ST.eval(f, 7) == 10);
    assert(ST.eval(f, 9) == 16);
}

void test_sum_all_random() {
    Slope_Trick_Super<long long> ST;
    using F = typename decltype(ST)::FUNC;
    For(100) {
        constexpr int L = -3, R = 4;
        vector<F> funcs;
        vector<long long> want(R - L + 1);
        int N = RNG(1, 30);
        For(N) {
            long long a = RNG(-3, 4), b = RNG(-3, 4);
            auto f = ST.segment_func(L, R, a, b);
            For(x, L, R + 1) want[x - L] += a * x + b;
            int p = RNG(L + 1, R);
            if (RNG(0, 2)) {
                ST.add_x_minus_a(f, p);
                For(x, L, R + 1) want[x - L] += max(0LL, x - p);
            } else {
                ST.add_a_minus_x(f, p);
                For(x, L, R + 1) want[x - L] += max(0LL, p - x);
            }
            funcs.emplace_back(f);
        }
        auto f = ST.sum_all(funcs);
        For(x, L, R + 1) assert(ST.eval(f, x) == want[x - L]);
        auto dat = ST.ST.get_all(f.root);
        For(i, len(dat) - 1) assert(dat[i].first <= dat[i + 1].first);
    }
}

// our version also accepts different domains: add / sum_all intersect them, eval is INF outside
void test_domain_intersection() {
    Slope_Trick_Super<long long> ST;
    auto f = ST.segment_func(0LL, 6LL, 1LL, 0LL);
    auto g = ST.segment_func(3LL, 9LL, -1LL, 2LL);
    ST.add_abs(g, 5);
    auto h = ST.add(f, g);
    assert(h.x0 == 3 && h.x1 == 6);
    For(x, 3, 7) assert(ST.eval(h, x) == x + (-x + 2) + abs(x - 5));
    assert(ST.eval(h, 2) == INF && ST.eval(h, 7) == INF);
}

void solve() {
    LL(a, b);
    print(a + b);
}

signed main() {
    vector<int> ns = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 1000};
    vector<int> ps = {50, 100, 0, 95, 5};
    for (auto& n: ns) for (auto& p: ps) For(20) test(n, false, p), test(n, true, p);
    test_repeated_middle_insert();
    test_sum_all_duplicate_breakpoints();
    test_unite_cancellation_and_lazy_shift();
    test_sum_all_random();
    test_domain_intersection();
    solve();
    return 0;
}
