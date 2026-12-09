#ifndef AJAY_DYNAMIC_WAVELET_MATRIX
#define AJAY_DYNAMIC_WAVELET_MATRIX

#include "library/datastructure/dummy_data_structure.hpp"
#include "library/datastructure/wavelet_matrix/dynamic_bit_vector.hpp"

namespace mitsuha{
// Wavelet matrix over an array that changes online: insert / erase positions, change values.
// Values A[i] in [0, 2^log); inserting y >= 2^log grows log (O(n) per new level), so log
// only grows. Same queries as Uncompressed_Wavelet_Matrix. SEGTREE: any type with MX
// (a SEGTREE of the static matrix, e.g. FenwickTree<Monoid_Add<long long>>) or a commutative
// monoid itself; only the monoid is used (Dummy_Data_Structure / Monoid_Dummy = counting).
// 4-ary: level k (1 <= k <= H = ceil(log / 2)) is a Dynamic_Symbol_Vector<Mono, 2> over the
// array in level-k order holding base-4 digit k - 1 of each value and its weight; level 0
// holds the weights in the final order. Half as many levels as a binary wavelet matrix.
// The weights move with inserts, so they live in the symbol vectors: a static SEGTREE
// cannot hold them, only its monoid is taken.
template <typename X, typename = void>
struct dynamic_wavelet_matrix_internal_monoid {
    using type = X;
};
template <typename X>
struct dynamic_wavelet_matrix_internal_monoid<X, void_t<typename X::MX>> {
    using type = typename X::MX;
};

template <typename Y, typename SEGTREE = Dummy_Data_Structure>
struct Dynamic_Wavelet_Matrix {
    using Mono = typename dynamic_wavelet_matrix_internal_monoid<SEGTREE>::type;
    using T = typename Mono::value_type;
    static_assert(Mono::commute);
    static_assert(is_same_v<Y, int> || is_same_v<Y, long long>);
    static constexpr bool WEIGHTED = !is_same_v<Mono, Monoid_Dummy>;
    static constexpr Y INF = numeric_limits<Y>::max() / 2;

    int n = 0, log = 0;
    Y limit;

    Dynamic_Wavelet_Matrix() = default;

    // empty array, values in [0, 2^log)
    explicit Dynamic_Wavelet_Matrix(int log) { build(0, [&](int) -> pair<Y, T> { return {0, Mono::unit()}; }, log); }

    // f(i) = {A[i], dat[i]}; log = -1: smallest log fitting the initial values (it grows
    // when a larger value is inserted; pass the bound up front to skip the regrowth)
    template <typename F>
    Dynamic_Wavelet_Matrix(int n, F f, int log = -1) {
        build(n, f, log);
    }
    Dynamic_Wavelet_Matrix(const vector<Y>& A, int log = -1) { build(A, log); }

    void build(const vector<Y>& A, int log = -1) {
        static_assert(!WEIGHTED);
        build(len(A), [&](int i) -> pair<Y, T> { return {A[i], Mono::unit()}; }, log);
    }

    template <typename F>
    void build(int n, F f, int log = -1) {
        this->n = n;
        vector<Y> A(n);
        vector<T> S(n);
        For(i, n) tie(A[i], S[i]) = f(i);
        for (auto& x: A) assert(x >= 0);
        if (log == -1) {
            log = 0;
            for (auto& x: A) while ((Y(1) << log) <= x) ++log;
        } else {
            for (auto& x: A) assert(x < (Y(1) << log));
        }
        this->log = log;
        limit = Y(1) << log;
        if constexpr (is_same_v<Y, int>) assert(0 <= log && log <= 30);
        if constexpr (is_same_v<Y, long long>) assert(0 <= log && log <= 62);
        H = (log + 1) / 2;
        lv.assign(H + 1, BV());
        vector<Y> A2(n);
        vector<T> S2(n);
        vector<int> dig(n);
        for (int k = H; k >= 1; --k) {
            For(i, n) dig[i] = A[i] >> (2 * (k - 1)) & 3;
            lv[k].build(n, [&](int i) { return pair<int, T>{dig[i], S[i]}; });
            // stable partition by the digit: the order of level k - 1
            int st[5] = {};
            For(i, n) st[dig[i] + 1]++;
            For(c, 4) st[c + 1] += st[c];
            For(i, n) {
                int p = st[dig[i]]++;
                A2[p] = A[i], S2[p] = S[i];
            }
            swap(A, A2), swap(S, S2);
        }
        lv[0].build(n, [&](int i) { return pair<int, T>{0, S[i]}; });
    }

    int size() const { return n; }

    // insert value y with weight t so that it becomes A[i] (0 <= i <= n)
    void insert(int i, Y y, T t = Mono::unit()) {
        assert(0 <= i && i <= n);
        assert(0 <= y);
        while (y >= limit) grow();
        int p = i;
        for (int k = H; k >= 1; --k) {
            int c = digit(y, k), s = start(k, c);
            p = s + lv[k].insert(p, c, t);
        }
        lv[0].insert(p, 0, t);
        n++;
    }

    void erase(int i) {
        assert(0 <= i && i < n);
        int p = i;
        for (int k = H; k >= 1; --k) {
            auto [a, c] = lv[k].erase(p);
            p = start(k, c) + a;
        }
        lv[0].erase(p);
        n--;
    }

    // A[i] = y, keeping its weight
    void set_value(int i, Y y) {
        T t = Mono::unit();
        if constexpr (WEIGHTED) t = weight(i);
        erase(i), insert(i, y, t);
    }
    // A[i] = y with weight t (one pass, cheaper than set_value + set)
    void set_value(int i, Y y, T t) { erase(i), insert(i, y, t); }

    Y get(int i) const {
        assert(0 <= i && i < n);
        Y y = 0;
        for (int k = H; k >= 1; --k) {
            auto [a, c] = lv[k].access_rank(i);
            y |= Y(c) << (2 * (k - 1));
            i = start(k, c) + a;
        }
        return y;
    }

    T weight(int i) const {
        assert(0 <= i && i < n);
        if constexpr (WEIGHTED) return lv[H].weight(i);
        return Mono::unit();
    }

    // [L, R) x [0, y)
    int prefix_count(int L, int R, Y y) const {
        int cnt = 0;
        work_prefix([&](int, int a, int b) { cnt += b - a; }, L, R, y);
        return cnt;
    }

    // [L, R) x [y1, y2)
    int count(int L, int R, Y y1, Y y2) const {
        if (y1 >= y2) return 0;
        return prefix_count(L, R, y2) - prefix_count(L, R, y1);
    }

    // [L, R) x [0, y)
    T prefix_prod(int L, int R, Y y) const {
        T ans = Mono::unit();
        work_prefix([&](int k, int a, int b) { ans = Mono::op(ans, lv_prod(k, a, b)); }, L, R, y);
        return ans;
    }

    // [L, R) x [y1, y2)
    T prod(int L, int R, Y y1, Y y2) const {
        T ans = Mono::unit();
        work_range([&](int k, int a, int b) { ans = Mono::op(ans, lv_prod(k, a, b)); }, L, R, y1, y2);
        return ans;
    }

    T prod_all(int L, int R) const { return lv_prod(H, L, R); }

    // [L, R) x [0, y)
    pair<int, T> prefix_count_and_prod(int L, int R, Y y) const {
        pair<int, T> ans = {0, Mono::unit()};
        work_prefix([&](int k, int a, int b) {
            ans.first += b - a;
            ans.second = Mono::op(ans.second, lv_prod(k, a, b));
        }, L, R, y);
        return ans;
    }

    // [L, R) x [y1, y2)
    pair<int, T> count_and_prod(int L, int R, Y y1, Y y2) const {
        pair<int, T> ans = {0, Mono::unit()};
        work_range([&](int k, int a, int b) {
            ans.first += b - a;
            ans.second = Mono::op(ans.second, lv_prod(k, a, b));
        }, L, R, y1, y2);
        return ans;
    }

    // k-th smallest (0-indexed) in [L, R)
    Y kth(int L, int R, int k) const {
        assert(0 <= k && k < R - L);
        Y ans = 0;
        for (int lvl = H; lvl >= 1; --lvl) {
            auto ch = children(lvl, L, R);
            int c = 0;
            while (k >= ch[c].second - ch[c].first) k -= ch[c].second - ch[c].first, ++c;
            ans |= Y(c) << (2 * (lvl - 1));
            tie(L, R) = ch[c];
        }
        return ans;
    }

    // k-th largest (0-indexed) in [L, R)
    Y kth_largest(int L, int R, int k) const {
        assert(0 <= k && k < R - L);
        return kth(L, R, R - L - 1 - k);
    }

    // {k-th smallest, product of the k smallest}; k = R - L gives {INF, prod_all}
    // ties are taken in index order
    pair<Y, T> kth_value_and_prod(int L, int R, int k) const {
        assert(0 <= k && k <= R - L);
        if (k == R - L) return {INF, prod_all(L, R)};
        Y ans = 0;
        T t = Mono::unit();
        for (int lvl = H; lvl >= 1; --lvl) {
            auto ch = children(lvl, L, R);
            int c = 0;
            while (k >= ch[c].second - ch[c].first) {
                k -= ch[c].second - ch[c].first;
                t = Mono::op(t, lv_prod(lvl - 1, ch[c].first, ch[c].second)), ++c;
            }
            ans |= Y(c) << (2 * (lvl - 1));
            tie(L, R) = ch[c];
        }
        t = Mono::op(t, lv_prod(0, L, L + k));
        return {ans, t};
    }

    // product of the [k1, k2)-th smallest; needs Mono::inverse
    T prod_index_range(int L, int R, int k1, int k2) const {
        T t1 = kth_value_and_prod(L, R, k1).second;
        T t2 = kth_value_and_prod(L, R, k2).second;
        return Mono::op(Mono::inverse(t1), t2);
    }

    // lower median for upper = false, upper median for upper = true
    template <bool upper>
    Y median(int L, int R) const {
        assert(0 <= L && L < R && R <= n);
        int k = (upper ? (R - L) / 2 : (R - L - 1) / 2);
        return kth(L, R, k);
    }

    // smallest value >= y in [L, R), INF if none
    Y next(int L, int R, Y y) const {
        int c = prefix_count(L, R, y);
        return (c == R - L ? INF : kth(L, R, c));
    }

    // largest value <= y in [L, R), -INF if none
    Y prev(int L, int R, Y y) const {
        int c = (y >= limit ? R - L : prefix_count(L, R, y + 1));
        return (c == 0 ? -INF : kth(L, R, c - 1));
    }

    // weight of A[i] := t / op(weight, t)
    void set(int i, T t) {
        walk_weight(i, [&](BV& v, int j) { return v.set_weight(j, t); });
    }
    void multiply(int i, T t) {
        walk_weight(i, [&](BV& v, int j) { return v.multiply_weight(j, t); });
    }
    void add(int i, T t) { multiply(i, t); }

    // largest y with check(y, cnt, prod) over [L, R) x [0, y); {INF, all} if check holds for everything.
    // check monotone, check(0, 0, unit) true.
    template <typename F>
    tuple<Y, int, T> max_right(int L, int R, F check) const {
        return max_right_many({{L, R}}, check);
    }

    // same over the union of the ranges in LR
    template <typename F>
    tuple<Y, int, T> max_right_many(vector<pair<int, int>> LR, F check) const {
        int cnt = 0, cnt_all = 0;
        Y y = 0;
        T t = Mono::unit(), t_all = Mono::unit();
        for (auto& [l, r]: LR) t_all = Mono::op(t_all, prod_all(l, r)), cnt_all += r - l;
        assert(check(0, 0, Mono::unit()));
        if (check(INF, cnt_all, t_all)) return {INF, cnt_all, t_all};
        vector<array<pair<int, int>, 4>> ch(len(LR));
        for (int k = H; k >= 1; --k) {
            Y w = Y(1) << (2 * (k - 1));
            int nch = (k == H ? int((limit + w - 1) / w) : 4);
            For(j, len(LR)) ch[j] = children(k, LR[j].first, LR[j].second);
            // take children 0, 1, ... while check holds; descend into the first that fails
            int c = 0;
            for (; c + 1 < nch; ++c) {
                int cnt1 = cnt;
                T t1 = t;
                For(j, len(LR)) {
                    auto [a, b] = ch[j][c];
                    cnt1 += b - a, t1 = Mono::op(t1, lv_prod(k - 1, a, b));
                }
                if (!check(y + Y(c + 1) * w, cnt1, t1)) break;
                cnt = cnt1, t = t1;
            }
            y += Y(c) * w;
            For(j, len(LR)) LR[j] = ch[j][c];
        }
        return {y, cnt, t};
    }

    // smallest y with check(y, cnt, prod) over [L, R) x [y, limit); {0, all} if check(0, ...).
    // check monotone, check(limit, 0, unit) true.
    template <typename F>
    tuple<Y, int, T> min_left(int L, int R, F check) const {
        return min_left_many({{L, R}}, check);
    }

    // same over the union of the ranges in LR
    template <typename F>
    tuple<Y, int, T> min_left_many(vector<pair<int, int>> LR, F check) const {
        assert(check(limit, 0, Mono::unit()));
        int cnt = 0, cnt_all = 0;
        Y y = limit, lo = 0;
        T t = Mono::unit(), t_all = Mono::unit();
        for (auto& [l, r]: LR) t_all = Mono::op(t_all, prod_all(l, r)), cnt_all += r - l;
        if (check(0, cnt_all, t_all)) return {0, cnt_all, t_all};
        vector<array<pair<int, int>, 4>> ch(len(LR));
        for (int k = H; k >= 1; --k) {
            Y w = Y(1) << (2 * (k - 1));
            int nch = (k == H ? int((limit + w - 1) / w) : 4);
            For(j, len(LR)) ch[j] = children(k, LR[j].first, LR[j].second);
            // take children nch - 1, nch - 2, ... while check holds; descend into the first that fails
            int c = nch - 1;
            for (; c > 0; --c) {
                int cnt1 = cnt;
                T t1 = t;
                For(j, len(LR)) {
                    auto [a, b] = ch[j][c];
                    cnt1 += b - a, t1 = Mono::op(t1, lv_prod(k - 1, a, b));
                }
                Y y1 = lo + Y(c) * w;
                if (!check(y1, cnt1, t1)) break;
                cnt = cnt1, t = t1, y = y1;
            }
            lo += Y(c) * w;
            For(j, len(LR)) LR[j] = ch[j][c];
        }
        return {y, cnt, t};
    }

private:
    using BV = Dynamic_Symbol_Vector<Mono, 2>;
    int H = 0;     // number of digit levels, ceil(log / 2)
    vector<BV> lv; // lv[k] (k >= 1): digit k - 1 and weight of each element; lv[0]: weights

    static int digit(Y y, int k) { return int(y >> (2 * (k - 1)) & 3); }
    // position at level k - 1 where the elements with digit c start
    int start(int k, int c) const {
        int s = 0;
        For(q, c) s += lv[k].count_all(q);
        return s;
    }
    // [L, R) at level k -> the ranges of its 4 children at level k - 1
    array<pair<int, int>, 4> children(int k, int L, int R) const {
        auto a = lv[k].rank_all(L), b = lv[k].rank_all(R);
        array<pair<int, int>, 4> ch;
        int s = 0;
        For(c, 4) ch[c] = {s + a[c], s + b[c]}, s += lv[k].count_all(c);
        return ch;
    }

    T lv_prod(int k, int a, int b) const {
        if constexpr (WEIGHTED) return lv[k].prod(a, b);
        return Mono::unit();
    }

    // f(k, l, r): disjoint nodes covering [L, R) x [0, y)
    template <typename F>
    void work_prefix(F f, int L, int R, Y y) const {
        chmin(y, limit);
        if (y <= 0 || L >= R) return;
        if (y == limit) {
            f(H, L, R);
            return;
        }
        for (int k = H; k >= 1 && L < R; --k) {
            auto ch = children(k, L, R);
            int c = digit(y, k);
            For(q, c) if (ch[q].first < ch[q].second) f(k - 1, ch[q].first, ch[q].second);
            tie(L, R) = ch[c];
        }
    }

    // f(k, l, r): disjoint nodes covering [L, R) x [y1, y2)
    template <typename F>
    void work_range(F f, int L, int R, Y y1, Y y2) const {
        chmax(y1, Y(0)), chmin(y2, limit);
        if (y1 >= y2) return;
        if (y1 == 0) return work_prefix(f, L, R, y2);
        // node at level k over [L, R) holds the values [lo, hi)
        auto dfs = [&](auto& dfs, int k, int L, int R, Y lo, Y hi) -> void {
            if (L >= R || hi <= y1 || y2 <= lo) return;
            if (y1 <= lo && hi <= y2) {
                f(k, L, R);
                return;
            }
            auto ch = children(k, L, R);
            Y w = Y(1) << (2 * (k - 1));
            For(c, 4) {
                Y clo = lo + Y(c) * w;
                if (clo >= hi) break;
                dfs(dfs, k - 1, ch[c].first, ch[c].second, clo, min(hi, clo + w));
            }
        };
        dfs(dfs, H, L, R, Y(0), limit);
    }

    // g(level, j) updates the weight at position j and returns {rank of its symbol, symbol}
    template <typename F>
    void walk_weight(int i, F g) {
        static_assert(WEIGHTED);
        assert(0 <= i && i < n);
        int p = i;
        for (int k = H; k >= 1; --k) {
            auto [a, c] = g(lv[k], p);
            p = start(k, c) + a;
        }
        g(lv[0], p);
    }

    // values reached 2^log. log odd: the top digit just gets its second bit (all 0 so far).
    // log even: add a digit level on top; every element has digit 0 there, so it is the array
    // order with all-zero digits and the old levels stay valid.
    void grow() {
        if constexpr (is_same_v<Y, int>) assert(log < 30);
        if constexpr (is_same_v<Y, long long>) assert(log < 62);
        if (log % 2 == 0) {
            const BV& old_top = lv[H];
            BV top(n, [&](int i) {
                T t = Mono::unit();
                if constexpr (WEIGHTED) t = old_top.weight(i);
                return pair<int, T>{0, t};
            });
            lv.emplace_back(move(top)), H++;
        }
        log++, limit = Y(1) << log;
    }
};
} // namespace mitsuha
#endif // AJAY_DYNAMIC_WAVELET_MATRIX
