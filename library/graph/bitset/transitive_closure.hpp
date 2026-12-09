#ifndef AJAY_TRANSITIVE_CLOSURE
#define AJAY_TRANSITIVE_CLOSURE

#include "library/datastructure/bit_array.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/graph/bitset/transitive_closure.hpp

// https://codeforces.com/contest/641/problem/F
// https://atcoder.jp/contests/pakencamp-2023-day2/tasks/pakencamp_2023_day2_e
// any directed graph: result[i][j] = 1 iff j is reachable from i by a path of length >= 1
// (so result[i][i] = 1 iff i lies on a cycle, a self-loop included)
vector<Bit_Array> transitive_closure(vector<Bit_Array> G) {
    int N = len(G);
    For(k, N) {
        // G[i][k] and G[k][j]
        For(i, N) {
            if (!G[i][k]) continue;
            G[i] |= G[k];
        }
    }
    return G;
}
} // namespace mitsuha
#endif // AJAY_TRANSITIVE_CLOSURE
