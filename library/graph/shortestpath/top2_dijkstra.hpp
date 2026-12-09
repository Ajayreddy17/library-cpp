#ifndef AJAY_TOP2_DIJKSTRA
#define AJAY_TOP2_DIJKSTRA

#include "library/graph/base.hpp"
#include "library/monoid/monoid_min2.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/graph/shortest_path/top2_dijkstra.hpp
// It only has the distance and type, without path reconstruction
// Sources: every v with init_dist[v] < numeric_limits<T>::max() / 2, with color v
// (maspy's top2_dijkstra(G, init_dist)).
template <typename T, typename GT>
vector<typename Monoid_Min2<T, int>::Data> top2_dijkstra_from_dist(GT& G, vector<T> init_dist) {
    assert(G.is_prepared());
    int N = G.N;
    using Mono = Monoid_Min2<T, int>;
    using Data = typename Mono::Data;
    vector<Data> dist(N, Mono::unit());
    min_priority_queue<tuple<T, int, int>> que; // dist, node, color

    auto upd = [&](int v, int c, T x) -> void {
        if (dist[v].add_element(x, c)) que.emplace(x, v, c);
    };

    assert(len(init_dist) == N);
    For(v, N) if (init_dist[v] < numeric_limits<T>::max() / 2) upd(v, v, init_dist[v]);

    while (not que.empty()) {
        auto [dv, v, c] = que.top(); que.pop();
        bool ok = 0;
        auto& e = dist[v];
        if (e.min1 == dv && e.key1 == c) ok = 1;
        if (e.min2 == dv && e.key2 == c) ok = 1;
        if (!ok) continue;
        for (auto&& e : G[v]) {
            upd(e.to, c, dv + e.cost);
        }
    }
    return dist;
}

// Sources vs, all at distance 0; source v has color v.
template <typename T, typename GT>
vector<typename Monoid_Min2<T, int>::Data> top2_dijkstra(GT& G, vector<int> vs) {
    vector<T> init_dist(G.N, numeric_limits<T>::max() / 2);
    for (auto& v : vs) init_dist[v] = 0;
    return top2_dijkstra_from_dist<T>(G, init_dist);
}
} // namespace mitsuha
#endif // AJAY_TOP2_DIJKSTRA