#ifndef AJAY_DYNAMIC_BIT_VECTOR
#define AJAY_DYNAMIC_BIT_VECTOR

#include "library/monoid/monoid_dummy.hpp"

namespace mitsuha{
// Dynamic_Symbol_Vector<Mono, W>: sequence of W-bit symbols (W = 1 or 2) with insert / erase
// in the middle, rank / select per symbol and access. Optionally each symbol carries a weight
// in a commutative monoid Mono (Monoid_Dummy = none) with range products; the weights move
// with the symbols on insert / erase. Dynamic_Bit_Vector (below) is the W = 1 interface.
// Two levels: leaves of <= 64 symbols (W bit planes of one word) and their weights;
// superblocks of <= 64 leaves storing prefix sums of the leaf sizes / symbol counts and each
// leaf's weight product; the top keeps the same per superblock. A position is found by two
// branchless counts (#prefix sums <= p, vectorized) and an update adds +-1 to contiguous
// suffixes. Groups (Mono::inverse exists) keep prefix products everywhere, so a product is
// O(1) after the search; otherwise a partial leaf is folded (<= 64 ops).
// Cost per operation: O(n / 3000 + 64) sequential steps (n up to ~10^6 in practice).
template <typename M, typename = void>
struct dynamic_bit_vector_has_inverse : false_type {};
template <typename M>
struct dynamic_bit_vector_has_inverse<M, void_t<decltype(M::inverse(declval<typename M::value_type>()))>> : true_type {};

template <typename Mono, int W>
struct Dynamic_Symbol_Vector {
    static_assert(W == 1 || W == 2);
    using T = typename Mono::value_type;
    static_assert(Mono::commute);
    static constexpr int K = 1 << W, C = K - 1; // symbols 0..K-1; 1..K-1 are counted
    static constexpr bool WEIGHTED = !is_same_v<Mono, Monoid_Dummy>;
    static constexpr bool GROUP = WEIGHTED && dynamic_bit_vector_has_inverse<Mono>::value;
    static constexpr bool SEG = WEIGHTED && !GROUP; // weights stored as they are
    static constexpr int B = 64, LFILL = 48;         // symbols per leaf, filled at build
    static constexpr int S = 64, SFILL = 48;         // leaves per superblock, filled at build

    Dynamic_Symbol_Vector(int n = 0) { build(n, [](int) { return 0; }); }

    // f(i) = symbol, or {symbol, weight}
    template <typename F>
    Dynamic_Symbol_Vector(int n, F f) {
        build(n, f);
    }

    template <typename F>
    void build(int m, F f) {
        n = m;
        clear_all();
        int L = (n + LFILL - 1) / LFILL;
        lf.reserve(L + 8);
        if constexpr (SEG) w.reserve(L + 8), lt.reserve(L + 8);
        if constexpr (GROUP) pre.reserve(L + 8);
        vector<int> ids;
        for (int lo = 0; lo < n; lo += LFILL) {
            int hi = min(n, lo + LFILL), id = new_leaf();
            for (int j = lo; j < hi; ++j) {
                auto x = f(j);
                int c;
                if constexpr (is_convertible_v<decltype(x), int>) {
                    c = x;
                    if constexpr (WEIGHTED) init_weight(id, j - lo, Mono::unit());
                } else {
                    c = x.first;
                    if constexpr (WEIGHTED) init_weight(id, j - lo, x.second);
                }
                assert(0 <= c && c < K);
                For(b, W) if (c >> b & 1) lf[id].pl[b] |= 1ULL << (j - lo);
                tot[c]++;
            }
            lf[id].cnt = hi - lo, calc_lt(id);
            ids.emplace_back(id);
        }
        for (int lo = 0; lo < len(ids); lo += SFILL) {
            int hi = min<int>(len(ids), lo + SFILL);
            Super x;
            x.m = hi - lo;
            For(j, x.m) x.id[j] = ids[lo + j];
            push_super(len(sb), x);
            recalc_super(len(sb) - 1);
        }
        if (len(sb)) recalc_top(0);
    }

    int size() const { return n; }
    int count_all(int c) const { return tot[c]; }

    // number of c in [0, p)
    int rank(int p, int c) const {
        assert(0 <= p && p <= n);
        if (p == 0) return 0;
        auto r = find<true>(p);
        return before(r, c) + leaf_rank(sb[r.s].id[r.j], r.o, c);
    }
    // number of each symbol in [0, p)
    array<int, K> rank_all(int p) const {
        assert(0 <= p && p <= n);
        array<int, K> a{};
        if (p == 0) return a;
        auto r = find<true>(p);
        int id = sb[r.s].id[r.j], rest = p;
        For(c, 1, K) a[c] = r.cnt[c - 1] + leaf_rank(id, r.o, c), rest -= a[c];
        a[0] = rest;
        return a;
    }
    // {number of its symbol in [0, i), symbol i}
    pair<int, int> access_rank(int i) const {
        assert(0 <= i && i < n);
        auto r = find<false>(i);
        int id = sb[r.s].id[r.j], c = leaf_sym(id, r.o);
        return {before(r, c) + leaf_rank(id, r.o, c), c};
    }
    int get(int i) const { return access_rank(i).second; }

    // position of the k-th (0-indexed) c, -1 if there are not that many
    int select(int k, int c) const {
        if (k < 0 || k >= tot[c]) return -1;
        int s = 0, ns = len(sb);
        For(t, ns) s += (top_cnt(t, c) <= k);
        int p = (s ? tpsz[s - 1] : 0);
        k -= (s ? top_cnt(s - 1, c) : 0);
        const Super& x = sb[s];
        int j = 0;
        For(t, x.m) j += (super_cnt(x, t, c) <= k);
        p += (j ? x.psz[j - 1] : 0);
        k -= (j ? super_cnt(x, j - 1, c) : 0);
        int id = x.id[j];
        unsigned long long v = leaf_match(id, c) & low_mask(lf[id].cnt);
        For(k) v &= v - 1;
        return p + __builtin_ctzll(v);
    }

    // insert symbol c (weight t) so that it becomes symbol i (0 <= i <= size);
    // returns the number of c in [0, i)
    int insert(int i, int c, T t = Mono::unit()) {
        assert(0 <= i && i <= n && 0 <= c && c < K);
        tot[c]++;
        if (n++ == 0) {
            clear_all(), tot[c] = 1;
            int id = new_leaf();
            chunk_insert(id, 0, c, t), calc_lt(id);
            Super x;
            x.m = 1, x.id[0] = id;
            push_super(0, x);
            recalc_super(0), recalc_top(0);
            return 0;
        }
        auto r = find<true>(i); // i = 0 gives the first leaf, offset 0
        int s = r.s, j = r.j, o = r.o, id = sb[s].id[j];
        int res = before(r, c) + leaf_rank(id, o, c);
        top_add(s, 1, c, 1);
        if constexpr (WEIGHTED) tw[s] = Mono::op(tw[s], t);
        if constexpr (GROUP) top_mul(s, t);
        if (lf[id].cnt < B) {
            chunk_insert(id, o, c, t), calc_lt(id);
            Super& x = sb[s];
            super_add(x, j, 1, c, 1);
            if constexpr (WEIGHTED) x.wt[j] = leaf_total(id);
            if constexpr (GROUP) super_mul(x, j, t);
            return res;
        }
        // full leaf: move its upper half to a new leaf u right after it
        int u = new_leaf(), h = B / 2;
        For(b, W) lf[u].pl[b] = lf[id].pl[b] >> h, lf[id].pl[b] &= low_mask(h);
        if constexpr (SEG) For(k, h) w[u][k] = w[id][h + k];
        if constexpr (GROUP) {
            T inv = Mono::inverse(pre[id][h]);
            For(k, h + 1) pre[u][k] = Mono::op(pre[id][h + k], inv);
        }
        lf[u].cnt = B - h, lf[id].cnt = h;
        if (o <= h) chunk_insert(id, o, c, t);
        else chunk_insert(u, o - h, c, t);
        calc_lt(id), calc_lt(u);
        Super& x = sb[s];
        for (int k = x.m; k > j + 1; --k) x.id[k] = x.id[k - 1];
        x.m++, x.id[j + 1] = u;
        recalc_super(s);
        if (x.m == S) split_super(s);
        return res;
    }

    // erase symbol i; returns {number of its symbol in [0, i), symbol i}
    pair<int, int> erase(int i) {
        assert(0 <= i && i < n);
        auto r = find<false>(i);
        int s = r.s, j = r.j, o = r.o, id = sb[s].id[j];
        int c = leaf_sym(id, o), res = before(r, c) + leaf_rank(id, o, c);
        T wo = weight_at(id, o);
        chunk_erase(id, o), calc_lt(id);
        n--, tot[c]--;
        Super& x = sb[s];
        super_add(x, j, -1, c, -1), top_add(s, -1, c, -1);
        if constexpr (WEIGHTED) x.wt[j] = leaf_total(id);
        if constexpr (GROUP) {
            T inv = Mono::inverse(wo);
            super_mul(x, j, inv), tw[s] = Mono::op(tw[s], inv), top_mul(s, inv);
        }
        if (lf[id].cnt == 0) {
            // the leaf is empty: its prefix sums equal the previous ones, so just drop it
            free_leaf.emplace_back(id);
            for (int k = j; k + 1 < x.m; ++k) {
                x.id[k] = x.id[k + 1], x.psz[k] = x.psz[k + 1];
                For(q, C) x.pc[q][k] = x.pc[q][k + 1];
                if constexpr (WEIGHTED) x.wt[k] = x.wt[k + 1];
                if constexpr (GROUP) x.pw[k] = x.pw[k + 1];
            }
            if (--x.m == 0) {
                erase_super(s);
                return {res, c};
            }
        }
        if constexpr (SEG) recalc_tw(s);
        return {res, c};
    }

    // symbol i := c
    void set_symbol(int i, int c) {
        assert(0 <= i && i < n && 0 <= c && c < K);
        auto r = find<false>(i);
        int id = sb[r.s].id[r.j], c0 = leaf_sym(id, r.o);
        if (c == c0) return;
        For(b, W) {
            if ((c ^ c0) >> b & 1) lf[id].pl[b] ^= 1ULL << r.o;
        }
        Super& x = sb[r.s];
        super_add(x, r.j, 0, c0, -1), super_add(x, r.j, 0, c, 1);
        top_add(r.s, 0, c0, -1), top_add(r.s, 0, c, 1);
        tot[c0]--, tot[c]++;
    }

    T weight(int i) const {
        assert(0 <= i && i < n);
        auto r = find<false>(i);
        return weight_at(sb[r.s].id[r.j], r.o);
    }
    // weight of symbol i := t / op(weight, t); return access_rank(i)
    pair<int, int> set_weight(int i, T t) {
        return modify_weight(i, [&](T& x) { x = t; });
    }
    pair<int, int> multiply_weight(int i, T t) {
        return modify_weight(i, [&](T& x) { x = Mono::op(x, t); });
    }

    // product of the weights of [0, k)
    T prefix_prod(int k) const {
        static_assert(WEIGHTED);
        assert(0 <= k && k <= n);
        if (k == 0) return Mono::unit();
        auto r = find<true, true>(k);
        return Mono::op(r.w, leaf_range(sb[r.s].id[r.j], 0, r.o));
    }

    // product of the weights of [L, R)
    T prod(int L, int R) const {
        assert(0 <= L && L <= R && R <= n);
        if constexpr (GROUP) {
            if (L == R) return Mono::unit();
            return Mono::op(Mono::inverse(prefix_prod(L)), prefix_prod(R));
        } else if constexpr (SEG) {
            if (L == R) return Mono::unit();
            auto a = find<false>(L);
            auto b = find<true>(R); // leaf of R - 1, offset in (0, cnt]
            int ia = sb[a.s].id[a.j], ib = sb[b.s].id[b.j];
            if (a.s == b.s && a.j == b.j) return leaf_range(ia, a.o, b.o);
            T x = leaf_range(ia, a.o, lf[ia].cnt);
            if (a.s == b.s) {
                for (int j = a.j + 1; j < b.j; ++j) x = Mono::op(x, sb[a.s].wt[j]);
            } else {
                for (int j = a.j + 1; j < sb[a.s].m; ++j) x = Mono::op(x, sb[a.s].wt[j]);
                for (int s = a.s + 1; s < b.s; ++s) x = Mono::op(x, tw[s]);
                For(j, b.j) x = Mono::op(x, sb[b.s].wt[j]);
            }
            return Mono::op(x, leaf_range(ib, 0, b.o));
        } else {
            return Mono::unit();
        }
    }

    // symbols as digits
    string to_string() const {
        string s;
        for (auto& x: sb) For(j, x.m) For(k, lf[x.id[j]].cnt) s += char('0' + leaf_sym(x.id[j], k));
        return s;
    }

private:
    struct Leaf {
        unsigned long long pl[W]; // bit planes
        int cnt;
    };
    struct Super {
        int m = 0;
        int id[S], psz[S]; // leaf ids; prefix sums (inclusive) of leaf sizes
        int pc[C][S];      // prefix sums (inclusive) of the count of symbol q + 1
        T wt[S];           // WEIGHTED: product of each leaf
        T pw[S];           // GROUP: prefix products (inclusive) of wt
    };
    struct Pos {
        int s, j, o;  // superblock, leaf in it, offset in the leaf
        int bef;      // position of the leaf's first symbol
        int cnt[C];   // counts of symbols 1..K-1 before the leaf
        T w;          // product before the leaf (find<., true>)
    };
    int n = 0;
    array<int, K> tot{};
    vector<Leaf> lf;
    vector<array<T, B>> w;       // SEG: weights
    vector<T> lt;                // SEG: leaf products
    vector<array<T, B + 1>> pre; // GROUP: pre[id][k] = product of the first k weights
    vector<int> free_leaf;
    vector<Super> sb;            // superblocks in order
    vector<int> tpsz;            // prefix sums (inclusive) of superblock sizes
    array<vector<int>, C> tpc;   // prefix sums (inclusive) of superblock symbol counts
    vector<T> tw;                // per superblock: weight product
    vector<T> tpw;               // GROUP: prefix products (inclusive) of tw

    static unsigned long long low_mask(int k) { return k >= 64 ? ~0ULL : (1ULL << k) - 1; }

    void clear_all() {
        tot.fill(0);
        lf.clear(), w.clear(), lt.clear(), pre.clear(), free_leaf.clear();
        sb.clear(), tpsz.clear(), tw.clear(), tpw.clear();
        For(q, C) tpc[q].clear();
    }
    void push_super(int s, const Super& x) {
        sb.insert(sb.begin() + s, x), tpsz.insert(tpsz.begin() + s, 0);
        For(q, C) tpc[q].insert(tpc[q].begin() + s, 0);
        tw.insert(tw.begin() + s, Mono::unit()), tpw.insert(tpw.begin() + s, Mono::unit());
    }
    void erase_super(int s) {
        sb.erase(sb.begin() + s), tpsz.erase(tpsz.begin() + s);
        For(q, C) tpc[q].erase(tpc[q].begin() + s);
        tw.erase(tw.begin() + s), tpw.erase(tpw.begin() + s);
    }

    int new_leaf() {
        int id;
        if (!free_leaf.empty()) {
            id = free_leaf.back(), free_leaf.pop_back();
        } else {
            id = len(lf), lf.emplace_back();
            if constexpr (SEG) w.emplace_back(), lt.emplace_back();
            if constexpr (GROUP) pre.emplace_back();
        }
        lf[id] = Leaf{};
        if constexpr (SEG) lt[id] = Mono::unit();
        if constexpr (GROUP) pre[id][0] = Mono::unit();
        return id;
    }

    int leaf_sym(int id, int o) const {
        int c = 0;
        For(b, W) c |= int(lf[id].pl[b] >> o & 1) << b;
        return c;
    }
    // positions of symbol c in leaf id (all 64 bits, not cut at cnt)
    unsigned long long leaf_match(int id, int c) const {
        unsigned long long m = ~0ULL;
        For(b, W) m &= (c >> b & 1 ? lf[id].pl[b] : ~lf[id].pl[b]);
        return m;
    }
    int leaf_rank(int id, int o, int c) const { return __builtin_popcountll(leaf_match(id, c) & low_mask(o)); }
    int before(const Pos& r, int c) const {
        if (c) return r.cnt[c - 1];
        int x = r.bef;
        For(q, C) x -= r.cnt[q];
        return x;
    }
    int top_cnt(int t, int c) const {
        if (c) return tpc[c - 1][t];
        int x = tpsz[t];
        For(q, C) x -= tpc[q][t];
        return x;
    }
    static int super_cnt(const Super& x, int t, int c) {
        if (c) return x.pc[c - 1][t];
        int v = x.psz[t];
        For(q, C) v -= x.pc[q][t];
        return v;
    }

    void calc_lt(int id) {
        if constexpr (SEG) {
            T x = Mono::unit();
            For(k, lf[id].cnt) x = Mono::op(x, w[id][k]);
            lt[id] = x;
        }
    }
    T leaf_total(int id) const {
        if constexpr (SEG) return lt[id];
        if constexpr (GROUP) return pre[id][lf[id].cnt];
        return Mono::unit();
    }
    T weight_at(int id, int k) const {
        if constexpr (SEG) return w[id][k];
        if constexpr (GROUP) return Mono::op(pre[id][k + 1], Mono::inverse(pre[id][k]));
        return Mono::unit();
    }
    // product of weights [l, r) of leaf id
    T leaf_range(int id, int l, int r) const {
        if constexpr (GROUP) return Mono::op(pre[id][r], Mono::inverse(pre[id][l]));
        if constexpr (SEG) {
            if (l == 0 && r == lf[id].cnt) return lt[id];
            T x = Mono::unit();
            For(k, l, r) x = Mono::op(x, w[id][k]);
            return x;
        }
        return Mono::unit();
    }
    // build: weight k of leaf id, filled in order k = 0, 1, ...
    void init_weight(int id, int k, const T& x) {
        if constexpr (SEG) w[id][k] = x;
        if constexpr (GROUP) pre[id][k + 1] = Mono::op(pre[id][k], x);
    }

    // prefix sums and leaf products of superblock s from its leaves
    void recalc_super(int s) {
        Super& x = sb[s];
        int a = 0, cs[C] = {};
        For(j, x.m) {
            int id = x.id[j];
            a += lf[id].cnt, x.psz[j] = a;
            unsigned long long m = low_mask(lf[id].cnt);
            For(q, C) cs[q] += __builtin_popcountll(leaf_match(id, q + 1) & m), x.pc[q][j] = cs[q];
            if constexpr (WEIGHTED) x.wt[j] = leaf_total(id);
            if constexpr (GROUP) x.pw[j] = (j ? Mono::op(x.pw[j - 1], x.wt[j]) : x.wt[j]);
        }
        if constexpr (WEIGHTED) recalc_tw(s);
    }
    void recalc_tw(int s) {
        T t = Mono::unit();
        For(j, sb[s].m) t = Mono::op(t, sb[s].wt[j]);
        tw[s] = t;
    }
    // top prefix sums from superblock s on
    void recalc_top(int s) {
        int a = (s ? tpsz[s - 1] : 0), cs[C];
        For(q, C) cs[q] = (s ? tpc[q][s - 1] : 0);
        for (int t = s; t < len(sb); ++t) {
            const Super& x = sb[t];
            if (x.m) {
                a += x.psz[x.m - 1];
                For(q, C) cs[q] += x.pc[q][x.m - 1];
            }
            tpsz[t] = a;
            For(q, C) tpc[q][t] = cs[q];
            if constexpr (GROUP) tpw[t] = (t ? Mono::op(tpw[t - 1], tw[t]) : tw[t]);
        }
    }
    // a leaf j of superblock x gained dsz symbols, dc of them equal to c
    static void super_add(Super& x, int j, int dsz, int c, int dc) {
        if (dsz) for (int k = j; k < x.m; ++k) x.psz[k] += dsz;
        if (c) for (int k = j; k < x.m; ++k) x.pc[c - 1][k] += dc;
    }
    void top_add(int s, int dsz, int c, int dc) {
        int ns = len(sb);
        if (dsz) for (int t = s; t < ns; ++t) tpsz[t] += dsz;
        if (c) {
            int* p = tpc[c - 1].data();
            for (int t = s; t < ns; ++t) p[t] += dc;
        }
    }
    // GROUP: weight product of leaf j / superblock s changed by d
    static void super_mul(Super& x, int j, const T& d) {
        for (int k = j; k < x.m; ++k) x.pw[k] = Mono::op(x.pw[k], d);
    }
    void top_mul(int s, const T& d) {
        int ns = len(sb);
        for (int t = s; t < ns; ++t) tpw[t] = Mono::op(tpw[t], d);
    }
    void split_super(int s) {
        Super y;
        int h = S / 2;
        {
            Super& x = sb[s];
            y.m = x.m - h;
            For(k, y.m) y.id[k] = x.id[h + k];
            x.m = h;
        }
        push_super(s + 1, y);
        recalc_super(s), recalc_super(s + 1), recalc_top(s);
    }

    // STRICT = false: 0 <= p < size, o < cnt. STRICT = true: 0 < p <= size, 0 < o <= cnt
    // (p = 0 gives the first leaf, o = 0). ACC_W: also the product of everything before the leaf.
    template <bool STRICT, bool ACC_W = false>
    Pos find(int p) const {
        Pos r;
        r.w = Mono::unit();
        int s = 0, ns = len(sb), p0 = p;
        // branchless counts: number of prefix sums < p (STRICT) or <= p
        For(t, ns) s += (STRICT ? tpsz[t] < p : tpsz[t] <= p);
        For(q, C) r.cnt[q] = (s ? tpc[q][s - 1] : 0);
        if (s) p -= tpsz[s - 1];
        if constexpr (ACC_W) {
            if constexpr (GROUP) {
                if (s) r.w = tpw[s - 1];
            } else {
                For(t, s) r.w = Mono::op(r.w, tw[t]);
            }
        }
        const Super& x = sb[s];
        int j = 0;
        For(t, x.m) j += (STRICT ? x.psz[t] < p : x.psz[t] <= p);
        if (j) {
            p -= x.psz[j - 1];
            For(q, C) r.cnt[q] += x.pc[q][j - 1];
        }
        if constexpr (ACC_W) {
            if constexpr (GROUP) {
                if (j) r.w = Mono::op(r.w, x.pw[j - 1]);
            } else {
                For(t, j) r.w = Mono::op(r.w, x.wt[t]);
            }
        }
        r.s = s, r.j = j, r.o = p, r.bef = p0 - p;
        return r;
    }

    void chunk_insert(int id, int p, int c, const T& x) {
        unsigned long long m = low_mask(p);
        For(b, W) {
            unsigned long long v = lf[id].pl[b];
            lf[id].pl[b] = (v & m) | ((v & ~m) << 1) | ((unsigned long long)(c >> b & 1) << p);
        }
        if constexpr (SEG) {
            for (int k = lf[id].cnt; k > p; --k) w[id][k] = w[id][k - 1];
            w[id][p] = x;
        }
        if constexpr (GROUP) {
            for (int k = lf[id].cnt + 1; k > p; --k) pre[id][k] = Mono::op(pre[id][k - 1], x);
        }
        lf[id].cnt++;
    }

    void chunk_erase(int id, int o) {
        unsigned long long m = low_mask(o);
        For(b, W) {
            unsigned long long v = lf[id].pl[b];
            lf[id].pl[b] = (v & m) | ((v >> 1) & ~m);
        }
        if constexpr (SEG) {
            for (int k = o; k + 1 < lf[id].cnt; ++k) w[id][k] = w[id][k + 1];
        }
        if constexpr (GROUP) {
            T inv = Mono::inverse(weight_at(id, o));
            for (int k = o + 1; k < lf[id].cnt; ++k) pre[id][k] = Mono::op(pre[id][k + 1], inv);
        }
        lf[id].cnt--;
    }

    template <typename F>
    pair<int, int> modify_weight(int i, F f) {
        static_assert(WEIGHTED);
        assert(0 <= i && i < n);
        auto r = find<false>(i);
        int s = r.s, j = r.j, o = r.o, id = sb[s].id[j];
        int c = leaf_sym(id, o), res = before(r, c) + leaf_rank(id, o, c);
        if constexpr (SEG) {
            f(w[id][o]), calc_lt(id);
            sb[s].wt[j] = lt[id], recalc_tw(s);
        }
        if constexpr (GROUP) {
            T x0 = weight_at(id, o), x = x0;
            f(x);
            T d = Mono::op(x, Mono::inverse(x0));
            for (int k = o + 1; k <= lf[id].cnt; ++k) pre[id][k] = Mono::op(pre[id][k], d);
            sb[s].wt[j] = leaf_total(id), tw[s] = Mono::op(tw[s], d);
            super_mul(sb[s], j, d), top_mul(s, d);
        }
        return {res, c};
    }
};

// Bit sequence with insert / erase in the middle, rank, select and access; optional weights
// in a commutative monoid with range products (see Dynamic_Symbol_Vector, W = 1).
template <typename Mono = Monoid_Dummy>
struct Dynamic_Bit_Vector {
    using V = Dynamic_Symbol_Vector<Mono, 1>;
    using T = typename V::T;
    static constexpr bool WEIGHTED = V::WEIGHTED, GROUP = V::GROUP;

    Dynamic_Bit_Vector(int n = 0) : v(n) {}
    // f(i) = bit, or {bit, weight}
    template <typename F>
    Dynamic_Bit_Vector(int n, F f) {
        build(n, f);
    }
    template <typename F>
    void build(int n, F f) {
        v.build(n, [&](int i) {
            auto x = f(i);
            if constexpr (is_convertible_v<decltype(x), bool>) return int(bool(x));
            else return pair<int, T>{int(bool(x.first)), T(x.second)};
        });
    }

    int size() const { return v.size(); }
    int count_all(bool f = true) const { return v.count_all(f); }
    bool operator[](int i) const { return v.get(i); }
    bool get(int i) const { return v.get(i); }

    // number of f in [0, k) / [L, R)
    int count_prefix(int k, bool f = true) const {
        int a = v.rank(k, 1);
        return (f ? a : k - a);
    }
    int count(int L, int R, bool f = true) const {
        int c = v.rank(R, 1) - v.rank(L, 1);
        return (f ? c : (R - L) - c);
    }
    // {ones in [0, k1), ones in [0, k2)}
    pair<int, int> count_prefix_pair(int k1, int k2) const { return {v.rank(k1, 1), v.rank(k2, 1)}; }
    // {ones in [0, i), bit i}, i < size
    pair<int, bool> access_rank(int i) const { return ones(i, v.access_rank(i)); }
    // position of the k-th (0-indexed) f bit, -1 if there are not that many
    int select(int k, bool f = true) const { return v.select(k, f); }

    // insert bit b (weight t) so that it becomes bit i; returns ones in [0, i)
    int insert(int i, bool b, T t = Mono::unit()) {
        int r = v.insert(i, b, t);
        return (b ? r : i - r);
    }
    // erase bit i; returns {ones in [0, i), bit i}
    pair<int, bool> erase(int i) { return ones(i, v.erase(i)); }
    void set(int i, bool b = true) { v.set_symbol(i, b); }
    void reset(int i) { v.set_symbol(i, 0); }

    T weight(int i) const { return v.weight(i); }
    pair<int, bool> set_weight(int i, T t) { return ones(i, v.set_weight(i, t)); }
    pair<int, bool> multiply_weight(int i, T t) { return ones(i, v.multiply_weight(i, t)); }
    T prefix_prod(int k) const { return v.prefix_prod(k); }
    pair<T, T> prefix_prod_pair(int k1, int k2) const { return {v.prefix_prod(k1), v.prefix_prod(k2)}; }
    T prod(int L, int R) const { return v.prod(L, R); }
    string to_string() const { return v.to_string(); }

private:
    V v;
    // {rank of its own symbol before i, symbol} -> {ones before i, bit}
    static pair<int, bool> ones(int i, pair<int, int> rc) { return {rc.second ? rc.first : i - rc.first, rc.second}; }
};
} // namespace mitsuha
#endif // AJAY_DYNAMIC_BIT_VECTOR
