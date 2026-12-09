#define PROBLEM "https://judge.yosupo.jp/problem/aplusb"
#include <library/template.hpp>
#include <library/datastructure/fenwick_tree/fenwicktree.hpp>
#include <library/random/base.hpp>
void test(int N) {
    FenwickTree<Monoid_Add<int>> bit(N);

    For(1 << 15) {
        bit.set(RNG(0, N), RNG(0, 10));
        long long s = RNG(0, N + 1);
        long long sm = bit.sum(s, N);
        long long K = RNG(0, 2 * sm + 1);
        {
            long long god = bit.max_right(s, [&](long long x) -> bool { return x <= K; });
            long long ans = s;
            while (ans < N && bit.prod(s, ans + 1) <= K) ans++;
            assert(god == ans);
        }
    }

    For(1 << 15) {
        bit.set(RNG(0, N), RNG(0, 10));
        long long s = RNG(0, N + 1);
        long long sm = bit.sum(s, N);
        long long K = 2 * s + RNG(0, 2 * sm + 1);
        {
            // named fields: q.R = right end, q.prod = sum over [s, q.R)
            long long god = bit.max_right(s, [&](decltype(bit)::max_right_arg q) { return q.prod + 2 * q.R <= K; });
            long long ans = s;
            while (ans < N && bit.prod(s, ans + 1) + 2 * (ans + 1) <= K) ans++;
            assert(god == ans);
        }
    }

    For(1 << 15) {
        bit.set(RNG(0, N), RNG(0, 10));
        long long r = RNG(0, N + 1);
        long long sm = bit.sum(0, r);
        long long K = RNG(0, 2 * sm + 1);
        {
            // check(prod)
            long long god = bit.min_left(r, [&](long long x) -> bool { return x <= K; });
            long long ans = r;
            while (ans > 0 && bit.prod(ans - 1, r) <= K) ans--;
            assert(god == ans);
        }
        {
            // named fields: q.L = left end, q.prod = sum over [q.L, r); auto q works too
            long long K2 = K + RNG(0, 2 * r + 1);
            long long god = bit.min_left(r, [&](auto q) { return q.prod + 2 * (r - q.L) <= K2; });
            long long ans = r;
            while (ans > 0 && bit.prod(ans - 1, r) + 2 * (r - ans + 1) <= K2) ans--;
            assert(god == ans);
        }
    }
}

void solve() {
    int a, b;
    cin >> a >> b;
    cout << a + b << "\n";
}

signed main() {
    For(N, 1, 100) test(N);
    solve();
}
