#define PROBLEM "https://judge.yosupo.jp/problem/aplusb"
#include "library/template.hpp"

#include "library/random/base.hpp"
#include "library/mod/modint.hpp"
#include "library/monoid/monoid_add.hpp"
#include "library/monoid/monoid_xor.hpp"
#include "library/setfunc/zeta.hpp"
#include "library/setfunc/hadamard.hpp"
#include "library/setfunc/and_convolution.hpp"
#include "library/setfunc/or_convolution.hpp"
#include "library/setfunc/subset_convolution.hpp"
#include "library/setfunc/sps_inv.hpp"
#include "library/setfunc/count_surjection.hpp"
#include "library/setfunc/xor_submask_lower_bound.hpp"
#include "library/setfunc/maxmin_partition.hpp"
#include "library/setfunc/all_k_subset.hpp"
#include "library/setfunc/sperner.hpp"
#include "library/setfunc/division_free_xor_convolution.hpp"
#include "library/setfunc/power_projection_of_sps.hpp"
#include "library/setfunc/boolean_range_add_point_get.hpp"
#include "library/setfunc/online/online_or_convolution.hpp"

// every setfunc header synced from maspy (Dec 2026) against brute force
using mint = modint998;

vector<long long> rnd(int n, int lo = -20, int hi = 21) {
    vector<long long> a(n);
    for (auto& x: a) x = RNG(lo, hi);
    return a;
}

void test_zeta_hadamard() {
    For(LOG, 0, 7) {
        int n = 1 << LOG;
        auto A = rnd(n);
        vector<long long> sub(n), sup(n), had(n);
        For(s, n) For(t, n) {
            if ((t & s) == t) sub[s] += A[t];
            if ((t & s) == s) sup[s] += A[t];
            had[s] += (popcount((unsigned)(s & t)) & 1 ? -A[t] : A[t]);
        }
        auto B = A;
        subset_zeta(B), assert(B == sub), subset_mobius(B), assert(B == A);
        superset_zeta(B), assert(B == sup), superset_mobius(B), assert(B == A);
        hadamard(B), assert(B == had);
    }
}

void test_and_or_conv() {
    For(LOG, 0, 7) {
        int n = 1 << LOG;
        auto A = rnd(n), B = rnd(n);
        vector<long long> c_and(n), c_or(n);
        For(i, n) For(j, n) c_and[i & j] += A[i] * B[j], c_or[i | j] += A[i] * B[j];
        assert(and_convolution(A, B) == c_and);
        assert(or_convolution(A, B) == c_or);
    }
}

void test_sps_inv() {
    For(LOG, 0, 8) {
        int n = 1 << LOG;
        vector<mint> A(n);
        For(i, n) A[i] = RNG(0, 1000);
        A[0] = 1;
        auto B = sps_inv<mint, 20>(A);
        auto C = subset_convolution<mint, 20>(A, B);
        For(i, n) assert(C[i] == mint(i == 0));
    }
}

void test_count_surjection() {
    For(n, 0, 7) For(m, 0, 7) {
        long long cnt = 0, total = 1;
        For(n) total *= m;
        For(f, total) {
            long long x = f;
            int seen = 0;
            For(n) seen |= 1 << (x % m), x /= m;
            cnt += (seen == (1 << m) - 1);
        }
        if (m == 0) cnt = (n == 0);
        assert(count_surjection<mint>(n, m) == mint(cnt));
    }
}

void test_xor_submask_lower_bound() {
    For(a, 64) For(b, 64) For(S, 64) {
        unsigned int best = -1;
        for (unsigned int t = S;; t = (t - 1) & S) {
            unsigned int v = b ^ t;
            if (v >= (unsigned int)a) chmin(best, v);
            if (t == 0) break;
        }
        assert(xor_submask_lower_bound<unsigned int>(a, b, S) == best);
    }
}

void test_maxmin_partition() {
    For(500) {
        int N = RNG(1, 8), K = RNG(1, N + 1);
        auto A = rnd(N, 1, 30);
        long long best = 0, total = 1;
        For(N) total *= K;
        For(f, total) {
            long long x = f;
            vector<long long> g(K);
            For(i, N) g[x % K] += A[i], x /= K;
            chmax(best, *min_element(g.begin(), g.end()));
        }
        assert(maxmin_partition<long long>(K, A) == best);
    }
}

void test_all_k_subset() {
    For(200) {
        unsigned int s = RNG(0, 1 << 10);
        int k = RNG(0, popcount(s) + 2);
        vector<unsigned int> got, want;
        for (auto t: all_k_subset<unsigned int>(s, k)) got.emplace_back(t);
        For(t, 1 << 10) if ((t & s) == (unsigned)t && popcount((unsigned)t) == k) want.emplace_back(t);
        assert(got == want);
    }
    For(n, 0, 9) For(k, 0, n + 1) {
        int c = 0;
        for (auto t: all_nCk<unsigned long long>(n, k)) assert(popcount(t) == k && t < (1ULL << n)), c++;
        long long binom = 1;
        For(i, k) binom = binom * (n - i) / (i + 1);
        assert(c == binom);
    }
}

void test_sperner() {
    For(N, 0, 9) {
        set<vector<int>> chains;
        For(T, 1 << N) {
            auto in = [&](int i) { return T >> i & 1; };
            auto [S, ADD, rk] = Sperner::get_chain(N, in);
            int u = 0;
            for (int i: S) u |= 1 << i;
            For(i, rk) u |= 1 << ADD[i];
            assert(u == T);
            assert(len(S) * 2 + len(ADD) == N);
            assert(Sperner::rm_element(N, in) == (rk ? ADD[rk - 1] : -1));
            assert(Sperner::add_element(N, in) == (rk < len(ADD) ? ADD[rk] : -1));
        }
    }
}

void test_division_free_xor() {
    For(LOG, 0, 7) {
        int n = 1 << LOG;
        auto A = rnd(n), B = rnd(n);
        vector<long long> c(n);
        For(i, n) For(j, n) c[i ^ j] += A[i] * B[j];
        assert(division_free_xor_convolution(A, B) == c);
        vector<mint> a(n), b(n), cm(n);
        For(i, n) a[i] = A[i], b[i] = B[i];
        For(i, n) cm[i] = c[i];
        assert(division_free_xor_convolution(a, b) == cm);
    }
}

void test_power_projection() {
    For(LOG, 0, 6) {
        int n = 1 << LOG, M = RNG(1, 8);
        vector<mint> wt(n), s(n);
        For(i, n) wt[i] = RNG(0, 100), s[i] = RNG(0, 100);
        vector<mint> pw(n), want(M);
        pw[0] = 1;
        For(k, M) {
            For(i, n) want[k] += wt[i] * pw[i];
            pw = subset_convolution<mint, 20>(pw, s);
        }
        assert((power_projection_of_sps<mint, 20>(wt, s, M)) == want);
    }
}

template <typename Mono>
void test_boolean_range(bool by_query) {
    using X = typename Mono::value_type;
    int LOG = RNG(0, 9), n = 1 << LOG, Q = 300;
    vector<tuple<int, unsigned, unsigned, X>> qs;
    For(Q) {
        unsigned hi = RNG(0, n), lo = hi & RNG(0, n);
        qs.emplace_back(RNG(0, 2), lo, hi, X(RNG(0, 100)));
    }
    Boolean_Range_Add_Point_Get<Mono> D(LOG);
    if (by_query) {
        vector<pair<unsigned, unsigned>> ADD;
        vector<unsigned> GET;
        for (auto& [t, lo, hi, x]: qs) {
            if (t == 0) ADD.emplace_back(lo, hi);
            else GET.emplace_back(hi);
        }
        D.init_by_query(ADD, GET);
    }
    vector<X> A(n, Mono::unit());
    for (auto& [t, lo, hi, x]: qs) {
        if (t == 0) {
            D.add(lo, hi, x);
            For(i, n) if ((lo & ~i) == 0 && (i & ~hi) == 0) A[i] = Mono::op(A[i], x);
        } else {
            assert(D.get(hi) == A[hi]);
        }
    }
}

void test_online() {
    For(LOG, 0, 8) {
        int n = 1 << LOG;
        auto A = rnd(n), B = rnd(n);
        auto Z = A, Mb = A;
        subset_zeta(Z), subset_mobius(Mb);
        auto C = or_convolution(A, B);
        Online_Subset_Zeta<long long> oz(LOG);
        Online_Subset_Mobius<long long> om(LOG);
        Online_Or_Convolution<long long> oc(LOG);
        For(i, n) {
            assert(oz.assume(i, A[i]) == Z[i] && oz.set(i, A[i]) == Z[i]);
            assert(om.assume(i, A[i]) == Mb[i] && om.set(i, A[i]) == Mb[i]);
            assert(oc.assume(i, A[i], B[i]) == C[i] && oc.set(i, A[i], B[i]) == C[i]);
        }
    }
}

void test() {
    test_zeta_hadamard();
    test_and_or_conv();
    test_sps_inv();
    test_count_surjection();
    test_xor_submask_lower_bound();
    test_maxmin_partition();
    test_all_k_subset();
    test_sperner();
    test_division_free_xor();
    test_power_projection();
    For(20) test_boolean_range<Monoid_Add<long long>>(RNG(0, 2));
    For(20) test_boolean_range<Monoid_Xor<int>>(RNG(0, 2));
    test_online();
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
