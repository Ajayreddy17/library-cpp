#define PROBLEM "https://judge.yosupo.jp/problem/aplusb"
#include "library/template.hpp"
#include "library/random/base.hpp"
#include "library/monoid/monoid_add.hpp"
#include "library/monoid/monoid_add_pair.hpp"
#include "library/monoid/acted_set/from_monoid.hpp"
#include "library/acted_monoid/am_sum_add.hpp"
#include "library/datastructure/splay_tree/splay_sequence.hpp"

// non-commutative: (sum of a, max over prefixes of (prefix sum + b)); element = (a, a + b)
// with a > 0, check(best <= T) is monotone when the range grows to either side
struct Mono_Best {
    using value_type = pair<long long, long long>;
    static value_type op(const value_type &L, const value_type &R) {
        return {L.first + R.first, max(L.second, L.first + R.second)};
    }
    static value_type unit() { return {0, -linf}; }
    static constexpr bool commute = false;
};
using P = pair<long long, long long>;

P brute_prod(const vector<P> &A, int l, int r) {
    P x = Mono_Best::unit();
    For(i, l, r) x = Mono_Best::op(x, A[i]);
    return x;
}

pair<int, int> rand_lr(int n) {
    int l = RNG(0, n + 1), r = RNG(0, n + 1);
    if (l > r) swap(l, r);
    return {l, r};
}

void test_monoid() {
    using Seq = SplaySequence_Monoid<Mono_Best>;
    using np = Seq::np;
    auto rnd = [&]() -> P {
        long long a = RNG(1, 10), b = RNG(0, 30);
        return {a, a + b};
    };
    For(it, 400) {
        int n = RNG(0, 25);
        vector<P> A(n);
        For(i, n) A[i] = rnd();
        Seq S = (RNG(0, 2) ? Seq(A) : Seq(n, [&](int i) { return A[i]; }));
        // handles of some elements: id -> handle, model keeps ids next to values
        vector<int> id(n, -1);
        vector<np> handle;
        For(q, 300) {
            n = len(A);
            assert(S.size() == n && S.empty() == (n == 0));
            int t = RNG(0, 15);
            if (t == 0) {
                int i = RNG(0, n + 1);
                P x = rnd();
                np h = (i == n && RNG(0, 2) ? S.push_back(x) : i == 0 && RNG(0, 2) ? S.push_front(x) : S.insert(i, x));
                A.insert(A.begin() + i, x);
                id.insert(id.begin() + i, len(handle));
                handle.emplace_back(h);
            }
            if (t == 1 && n) {
                int i = RNG(0, n);
                P x = (i == n - 1 && RNG(0, 2) ? S.pop_back() : i == 0 && RNG(0, 2) ? S.pop_front() : S.erase(i));
                assert(x == A[i]);
                if (id[i] != -1) handle[id[i]] = nullptr;
                A.erase(A.begin() + i), id.erase(id.begin() + i);
            }
            if (t == 2) {
                auto [l, r] = rand_lr(n);
                S.erase(l, r);
                For(i, l, r) if (id[i] != -1) handle[id[i]] = nullptr;
                A.erase(A.begin() + l, A.begin() + r), id.erase(id.begin() + l, id.begin() + r);
            }
            if (t == 3 && n) {
                int i = RNG(0, n);
                assert(S.get(i) == A[i]);
            }
            if (t == 4 && n) {
                int i = RNG(0, n);
                P x = rnd();
                S.set(i, x), A[i] = x;
            }
            if (t == 5 && n) {
                int i = RNG(0, n);
                P x = rnd();
                S.multiply(i, x), A[i] = Mono_Best::op(A[i], x);
            }
            if (t == 6) {
                auto [l, r] = rand_lr(n);
                assert(S.prod(l, r) == brute_prod(A, l, r));
                assert(S.prod_all() == brute_prod(A, 0, n));
            }
            if (t == 7) {
                auto [l, r] = rand_lr(n);
                S.reverse(l, r);
                reverse(A.begin() + l, A.begin() + r), reverse(id.begin() + l, id.begin() + r);
            }
            if (t == 8) {
                int l = RNG(0, n + 1), m = RNG(0, n + 1), r = RNG(0, n + 1);
                if (l > m) swap(l, m);
                if (m > r) swap(m, r);
                if (l > m) swap(l, m);
                S.rotate(l, m, r);
                rotate(A.begin() + l, A.begin() + m, A.begin() + r), rotate(id.begin() + l, id.begin() + m, id.begin() + r);
            }
            if (t == 9) {
                int l = RNG(0, n + 1);
                long long T = RNG(0, 200);
                auto check = [&](P x) { return x.second <= T; };
                int r = l;
                while (r < n && check(brute_prod(A, l, r + 1))) ++r;
                assert(S.max_right(l, check) == r);
            }
            if (t == 10) {
                int r = RNG(0, n + 1);
                long long T = RNG(0, 200);
                auto check = [&](P x) { return x.second <= T; };
                int l = r;
                while (l > 0 && check(brute_prod(A, l - 1, r))) --l;
                assert(S.min_left(r, check) == l);
            }
            if (t >= 11) {
                // handles: position, value, set, erase
                vector<int> alive;
                For(i, n) if (id[i] != -1) alive.emplace_back(i);
                if (alive.empty()) continue;
                int i = alive[RNG(0, len(alive))];
                np h = handle[id[i]];
                assert(S.index(h) == i && S.get(h) == A[i]);
                if (t == 12) {
                    P x = rnd();
                    S.set(h, x), A[i] = x;
                }
                if (t == 13) {
                    P x = rnd();
                    S.multiply(h, x), A[i] = Mono_Best::op(A[i], x);
                }
                if (t == 14) {
                    assert(S.erase(h) == A[i]);
                    handle[id[i]] = nullptr;
                    A.erase(A.begin() + i), id.erase(id.begin() + i);
                }
            }
        }
        assert(S.get_all() == A);
    }
}

void test_acted_monoid() {
    SplaySequence_ActedMonoid<ActedMonoid_Sum_Add<long long>> S;
    vector<long long> A;
    For(q, 20000) {
        int n = len(A), t = RNG(0, 5);
        if (t == 0) {
            int i = RNG(0, n + 1);
            long long x = RNG(-50, 50);
            S.insert(i, x), A.insert(A.begin() + i, x);
        }
        if (t == 1) {
            auto [l, r] = rand_lr(n);
            long long a = RNG(-5, 5);
            S.apply(l, r, a);
            For(i, l, r) A[i] += a;
        }
        if (t == 2) {
            long long a = RNG(-5, 5);
            S.apply_all(a);
            for (auto &x: A) x += a;
        }
        if (t == 3) {
            auto [l, r] = rand_lr(n);
            assert(S.prod(l, r) == accumulate(A.begin() + l, A.begin() + r, 0LL));
        }
        if (t == 4 && n > 30) {
            S.reverse_all();
            reverse(A.begin(), A.end());
            S.erase(0), A.erase(A.begin());
        }
    }
    assert(S.get_all() == A);
}

// sorted values with a lazy shift: partition_point keeps them sorted
void test_acted_set_sorted() {
    using AS = ActedSet_From_Monoid<Monoid_Add<long long>>;
    SplaySequence_ActedSet<AS> S;
    multiset<long long> M;
    long long shift = 0;
    For(q, 20000) {
        int t = RNG(0, 3);
        if (t == 0) {
            long long x = RNG(-1000, 1000);
            S.insert(S.partition_point([&](long long y) { return y < x; }), x);
            M.insert(x - shift);
        }
        if (t == 1) {
            long long a = RNG(-10, 10);
            S.apply_all(a), shift += a;
        }
        if (t == 2 && len(M)) {
            long long v = RNG(-1000, 1000);
            int k = S.partition_point([&](long long y) { return y <= v; });
            int brute = 0;
            for (auto x: M) brute += (x + shift <= v);
            assert(k == brute);
        }
    }
    auto all = S.get_all();
    vector<long long> want;
    for (auto x: M) want.emplace_back(x + shift);
    assert(all == want);
}

// several sequences of one node type: split_off / append / prepend / move, shared pool
// split(i, j, ...) into several sequences, concat(...) back in any order
void test_split_concat() {
    using Seq = SplaySequence_Monoid<Mono_Best>;
    auto rnd = [&]() -> P {
        long long a = RNG(1, 10);
        return {a, a + RNG(0, 30)};
    };
    auto sub = [&](vector<P> &A, int l, int r) { return vector<P>(A.begin() + l, A.begin() + r); };
    For(it, 500) {
        int n = RNG(0, 20);
        vector<P> A(n);
        for (auto &x: A) x = rnd();
        vector<int> cut(3);
        for (auto &c: cut) c = RNG(0, n + 1);
        sort(cut.begin(), cut.end());
        int i = cut[0], j = cut[1], k = cut[2];
        {
            Seq S(A);
            auto [a, b] = S.split(i);
            assert(S.empty() && a.get_all() == sub(A, 0, i) && b.get_all() == sub(A, i, n));
        }
        {
            Seq S(A);
            S.reverse(0, n);  // pending tags must not leak into the wrong piece
            vector<P> R = A;
            reverse(R.begin(), R.end());
            auto [a, b, c] = S.split(i, j);
            assert(S.empty() && S.size() == 0);
            assert(a.get_all() == sub(R, 0, i) && b.get_all() == sub(R, i, j) && c.get_all() == sub(R, j, n));
            assert(a.prod_all() == brute_prod(R, 0, i) && b.prod_all() == brute_prod(R, i, j));
            // c a b, and the source can be refilled
            S.concat(c, a, b);  // S was emptied by split: S = c + a + b
            assert(a.empty() && b.empty() && c.empty());
            vector<P> want = sub(R, j, n), t1 = sub(R, 0, i), t2 = sub(R, i, j);
            want.insert(want.end(), t1.begin(), t1.end()), want.insert(want.end(), t2.begin(), t2.end());
            assert(S.get_all() == want && S.prod_all() == brute_prod(want, 0, n));
        }
        {
            Seq S(A);
            auto [a, b, c, d] = S.split(i, j, k);
            assert(a.size() == i && b.size() == j - i && c.size() == k - j && d.size() == n - k);
            assert(d.get_all() == sub(A, k, n));
            a.concat(b, c, d);
            assert(a.get_all() == A && b.empty() && c.empty() && d.empty());
            d.concat(a).concat();  // chaining, empty pack
            assert(d.get_all() == A && a.empty());
        }
    }
}

void test_cut_paste() {
    using Seq = SplaySequence_Basic<int>;
    For(it, 300) {
        int n = RNG(0, 30);
        vector<int> A(n);
        iota(A.begin(), A.end(), 0);
        Seq S(A);
        int k = RNG(0, n + 1);
        Seq T = S.split_off(k);
        assert(S.get_all() == vector<int>(A.begin(), A.begin() + k));
        assert(T.get_all() == vector<int>(A.begin() + k, A.end()));
        if (RNG(0, 2)) {
            T.append(S);  // T + S
            assert(S.empty() && S.size() == 0);
            vector<int> B(A.begin() + k, A.end());
            B.insert(B.end(), A.begin(), A.begin() + k);
            assert(T.get_all() == B);
        } else {
            T.prepend(S);  // S + T
            assert(T.get_all() == A);
        }
        Seq U = std::move(T);
        assert(T.empty() && U.size() == n);
        T = std::move(U);
        assert(U.empty() && T.size() == n);
    }
    // destroyed sequences give their nodes back
    int used = Seq::tree().pool.used();
    For(it, 100) {
        Seq S(1000, [&](int i) { return i; });
    }
    assert(Seq::tree().pool.used() <= used + 1000);
}

// the email problem: order by B descending, answer = max_j (prefix sum of A) + B_j
vector<long long> solve_email(vector<long long> A, vector<long long> B, vector<array<long long, 3>> Q) {
    int N = len(A);
    SplaySequence_Monoid<Mono_Best> S;
    vector<SplaySequence_Monoid<Mono_Best>::np> node(N);
    auto add = [&](int i) {
        // keep B descending: insert after every element with b >= B[i]
        int k = S.partition_point([&](P x) { return x.second - x.first >= B[i]; });
        node[i] = S.insert(k, {A[i], A[i] + B[i]});
    };
    For(i, N) add(i);
    vector<long long> res;
    for (auto [t, i, x]: Q) {
        (t == 1 ? A[i] : B[i]) = x;
        S.erase(node[i]);
        add(i);
        res.emplace_back(S.prod_all().second);
    }
    return res;
}

void test_email() {
    For(it, 300) {
        int N = RNG(1, 8), q = RNG(1, 20);
        vector<long long> A(N), B(N);
        For(i, N) A[i] = RNG(1, 20), B[i] = RNG(1, 20);
        vector<array<long long, 3>> Q(q);
        for (auto &[t, i, x]: Q) t = RNG(1, 3), i = RNG(0, N), x = RNG(1, 20);
        auto got = solve_email(A, B, Q);
        For(k, q) {
            auto [t, i, x] = Q[k];
            (t == 1 ? A[i] : B[i]) = x;
            vector<int> p(N);
            iota(p.begin(), p.end(), 0);
            long long best = linf;
            do {
                long long s = 0, mx = 0;
                for (int j: p) s += A[j], chmax(mx, s + B[j]);
                chmin(best, mx);
            } while (next_permutation(p.begin(), p.end()));
            assert(got[k] == best);
        }
    }
}

// Codeforces 702F with the §10.5 code of the doc: money sorted, lazy (-c, +1), halving
struct AS_702F {
    using Monoid_A = Monoid_Add_Pair<long long>;
    using A = Monoid_A::value_type;
    using S = tuple<long long, long long, int>; // (money, bought, id)
    static S act(const S &s, const A &x) { return {get<0>(s) + x.first, get<1>(s) + x.second, get<2>(s)}; }
};

void test_cf702F() {
    For(it, 300) {
        int K = RNG(1, 8), Q = RNG(1, 10);
        vector<pair<long long, long long>> shirt(K); // (price, quality)
        for (auto &[c, q]: shirt) c = RNG(1, 30), q = RNG(1, 5);
        sort(shirt.begin(), shirt.end(), [&](auto &a, auto &b) {
            if (a.second != b.second) return a.second > b.second;
            return a.first < b.first;
        });
        vector<long long> money(Q);
        for (auto &b: money) b = RNG(1, 100);
        vector<AS_702F::S> init(Q);
        For(q, Q) init[q] = {money[q], 0, (int)q};
        sort(init.begin(), init.end());

        SplaySequence_ActedSet<AS_702F> S(init);
        auto below = [&](long long v) { return [=](auto &s) { return get<0>(s) < v; }; };
        for (auto [c, quality]: shirt) {
            auto T = S.split_off(S.partition_point(below(c)));
            T.apply_all({-c, 1});
            auto U = T.split_off(T.partition_point(below(c)));
            for (auto s: T.get_all()) S.insert(S.partition_point(below(get<0>(s))), s);
            S.append(U);
        }
        vector<long long> got(Q), brute(Q);
        for (auto [m, cnt, id]: S.get_all()) got[id] = cnt;
        For(q, Q) {
            long long m = money[q];
            for (auto [c, quality]: shirt) if (m >= c) m -= c, brute[q]++;
        }
        assert(got == brute);
        auto all = S.get_all();
        For(i, len(all) - 1) assert(get<0>(all[i]) <= get<0>(all[i + 1]));
    }
}

// the handle example of the doc
void test_doc_handles() {
    int n = 10;
    SplaySequence_Basic<int> S;
    vector<decltype(S)::np> where(n);
    For(i, n) where[i] = S.push_back(i);
    S.reverse(0, n);
    assert(S.index(where[0]) == n - 1);
}

// handles of a built sequence: build() / get_all_nodes() / get_node(i), under reversals and lazy tags
void test_build_handles() {
    using Seq = SplaySequence_ActedMonoid<ActedMonoid_Sum_Add<long long>>;
    using np = Seq::np;
    For(it, 300) {
        int n = RNG(0, 30);
        vector<long long> A(n);
        For(i, n) A[i] = RNG(-50, 50);
        Seq S;
        vector<np> H = (RNG(0, 2) ? S.build(A) : S.build(n, [&](int i) { return A[i]; }));
        assert(len(H) == n);
        // model: order[k] = handle at position k
        vector<np> order = H;
        For(i, n) assert(S.get(H[i]) == A[i] && S.index(H[i]) == i);
        For(q, 200) {
            int m = len(order), t = RNG(0, 7);
            if (t == 0) {
                auto [l, r] = rand_lr(m);
                S.reverse(l, r);
                reverse(order.begin() + l, order.begin() + r), reverse(A.begin() + l, A.begin() + r);
            }
            if (t == 1) {
                int l = RNG(0, m + 1), mid = RNG(0, m + 1), r = RNG(0, m + 1);
                if (l > mid) swap(l, mid);
                if (mid > r) swap(mid, r);
                if (l > mid) swap(l, mid);
                S.rotate(l, mid, r);
                rotate(order.begin() + l, order.begin() + mid, order.begin() + r), rotate(A.begin() + l, A.begin() + mid, A.begin() + r);
            }
            if (t == 2) {
                auto [l, r] = rand_lr(m);
                long long a = RNG(-5, 5);
                S.apply(l, r, a);
                For(i, l, r) A[i] += a;
            }
            if (t == 3) {
                int i = RNG(0, m + 1);
                long long x = RNG(-50, 50);
                order.insert(order.begin() + i, S.insert(i, x)), A.insert(A.begin() + i, x);
            }
            if (t == 4 && m) {
                int i = RNG(0, m);
                S.erase(i);
                order.erase(order.begin() + i), A.erase(A.begin() + i);
            }
            if (t == 5) assert(S.get_all_nodes() == order);
            if (t == 6 && m) {
                int i = RNG(0, m);
                np h = S.get_node(i);
                assert(h == order[i] && S.get(h) == A[i] && S.index(h) == i);
            }
        }
        assert(S.get_all_nodes() == order && S.get_all() == A);
    }
}

void solve() {
    LL(a, b);
    print(a + b);
}

signed main() {
    test_monoid();
    test_acted_monoid();
    test_acted_set_sorted();
    test_cut_paste();
    test_split_concat();
    test_email();
    test_cf702F();
    test_doc_handles();
    test_build_handles();
    solve();
    return 0;
}
