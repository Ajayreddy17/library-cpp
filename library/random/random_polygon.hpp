#ifndef AJAY_RANDOM_POLYGON
#define AJAY_RANDOM_POLYGON

#include "library/random/base.hpp"
#include "library/geo/base.hpp"
#include "library/geo/convexhull.hpp"
#include "library/geo/cross_point.hpp"
#include "library/geo/count_points_in_triangles.hpp"
#include "library/util/pop.hpp"

namespace mitsuha {
// Source: https://github.com/maspypy/library/blob/main/random/random_polygon.hpp
// simple polygon with N distinct lattice vertices in [-XY_ABS_MAX, XY_ABS_MAX]^2, counterclockwise,
// no three consecutive vertices collinear
vector<Point<long long>> random_polygon(int N, int XY_ABS_MAX = 10) {
    using P = Point<long long>;
    if (N <= 2) {
        while (1) {
            vector<P> A(N);
            For(i, N) {
                A[i].x = RNG(-XY_ABS_MAX, XY_ABS_MAX + 1);
                A[i].y = RNG(-XY_ABS_MAX, XY_ABS_MAX + 1);
            }
            if (N == 1) return A;
            if (N == 2 && A[0] != A[1]) return A;
        }
    }
    assert(N >= 3);
    auto trial = [&]() -> vector<P> {
        set<Point<long long>> S;
        while (len(S) < N) {
            int x = RNG(-XY_ABS_MAX, XY_ABS_MAX + 1);
            int y = RNG(-XY_ABS_MAX, XY_ABS_MAX + 1);
            S.insert(Point<long long>(x, y));
        }
        vector<P> point(S.begin(), S.end());
        auto I = ConvexHull<long long, true>(point);
        Count_Points_in_Triangles CT(point, point);
        vector<int> other;
        vector<int> done(N);
        for (auto& i : I) done[i]++;
        if (*max_element(done.begin(), done.end()) >= 2) return {};
        For(i, N) if (!done[i]) other.emplace_back(i);
        int fail = 0;
        // grow the hull polygon by inserting an inner point between two neighbours
        while (len(other)) {
            if (fail > 1000) return {};
            ++fail;
            int i = RNG(0, len(I)), j = RNG(0, len(other));
            swap(other[j], other.back());
            int a = I[i], b = I[(i + 1) % len(I)], c = other.back();
            if ((point[b] - point[a]).det(point[c] - point[a]) < 0) continue;
            if (CT.count3(a, b, c)) continue;
            if (CT.count2(a, c) + CT.count2(b, c)) continue;
            bool ok = 1;
            for (auto& v : {a, b}) {
                For(k, len(I)) {
                    Segment<long long> S1(point[v], point[c]);
                    Segment<long long> S2(point[I[k]], point[I[(k + 1) % len(I)]]);
                    if (count_cross(S1, S2, false)) ok = 0;
                }
            }
            if (!ok) continue;
            fail = 0;
            I.insert(I.begin() + i + 1, POP(other));
        }
        point = rearrange(point, I);
        For(i, N) {
            if ((point[(i + 2) % N] - point[i]).det(point[(i + 1) % N] - point[i]) == 0) return {};
        }
        return point;
    };
    while (1) {
        vector<P> ANS = trial();
        if (ANS.empty()) continue;
        int k = RNG(0, len(ANS));
        rotate(ANS.begin(), ANS.begin() + k, ANS.end());
        return ANS;
    }
}
} // namespace mitsuha
#endif // AJAY_RANDOM_POLYGON
