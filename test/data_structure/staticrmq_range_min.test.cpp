#define PROBLEM "https://judge.yosupo.jp/problem/staticrmq"
#include <library/template.hpp>
#include <library/datastructure/segment_tree/range_min.hpp>

void solve() {
    INT(N, Q);
    Range_Min<int> seg(N, [&](int i) -> int {
        INT(x);
        return x;
    });
    For(Q) {
        INT(L, R);
        print(seg.prod(L, R));
    }
}

signed main() {
    solve();
    return 0;
}
