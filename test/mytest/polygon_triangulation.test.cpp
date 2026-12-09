#define PROBLEM "https://judge.yosupo.jp/problem/aplusb"
#include "library/template.hpp"
#include "library/random/random_polygon.hpp"
#include "library/geo/polygon_triangulation.hpp"

void test() {
    auto check = [&](vector<Point<long long>> point) -> void {
        int N = len(point);
        auto dat = polygon_triangulation(point);
        assert(len(dat) == N - 2);
        // N - 2 counterclockwise triangles whose areas add up to the polygon's
        long long AREA = 0, AREA3 = 0;
        For(i, N) AREA += point[i].det(point[(i + 1) % N]);
        for (auto& [a, b, c]: dat) {
            long long S = (point[b] - point[a]).det(point[c] - point[a]);
            assert(S > 0);
            AREA3 += S;
        }
        assert(AREA == AREA3);
    };
    For(10000) {
        int N = RNG(3, 20);
        int K = RNG(3, 10);
        check(random_polygon(N, K));
    }
}

void solve() {
    LL(a, b);
    print(a + b);
}

signed main() {
    test();
    solve();
    return 0;
}
