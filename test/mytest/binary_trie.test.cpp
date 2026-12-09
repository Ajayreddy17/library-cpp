#define PROBLEM "https://judge.yosupo.jp/problem/aplusb"
#include <library/template.hpp>
#include <library/datastructure/binary_trie.hpp>
#include <library/datastructure/binary_trie_compressed.hpp>
#include <library/random/base.hpp>

// random ops against a sorted-vector model; values are LOG-bit, LOG may be 64
template <typename TRIE, int LOG>
void test_random(int reps, int ops) {
    using UINT = unsigned long long;
    static TRIE X;
    auto rnd = [&]() -> UINT {
        UINT x = (UINT(RNG_64()) << 1) ^ RNG_64();
        return (LOG == 64 ? x : x & ((UINT(1) << LOG) - 1));
    };
    // small value pool so duplicates and erases happen
    For(reps) {
        vector<UINT> pool(8);
        for (auto& x : pool) x = rnd();
        vector<UINT> A;
        X.reset();
        auto root = X.new_root();
        For(ops) {
            int t = RNG(0, 6);
            if (t == 0) {  // add
                UINT x = (RNG(0, 2) ? pool[RNG(0, 8)] : rnd());
                A.emplace_back(x);
                root = X.add(root, x);
            }
            if (t == 1) {  // enumerate all
                sort(A.begin(), A.end());
                vector<UINT> B;
                X.enumerate(root, [&](UINT k, unsigned int cnt) -> void { For(cnt) B.emplace_back(k); });
                assert(A == B);
            }
            if (t == 2 && len(A)) {  // erase one copy
                int k = RNG(0, len(A));
                UINT x = A[k];
                swap(A[k], A.back());
                A.pop_back();
                root = X.add(root, x, -1);
            }
            if (t == 3 && len(A)) {  // kth, min, max
                int k = RNG(0, len(A));
                UINT xor_val = rnd();
                vector<UINT> B;
                for (auto&& x : A) B.emplace_back(x ^ xor_val);
                sort(B.begin(), B.end());
                assert(B[k] == X.kth(root, k, xor_val));
                assert(B[0] == X.min(root, xor_val));
                assert(B.back() == X.max(root, xor_val));
            }
            if (t == 4) {  // count
                UINT lo = rnd(), hi = rnd(), xor_val = rnd();
                if (RNG(0, 2) && len(A)) lo = A[RNG(0, len(A))] ^ xor_val;
                if (lo > hi) swap(lo, hi);
                unsigned int cnt = 0;
                for (auto&& x : A) {
                    UINT y = x ^ xor_val;
                    if (lo <= y && y < hi) ++cnt;
                }
                assert(cnt == X.count(root, lo, hi, xor_val));
            }
            if (t == 5) {  // enumerate with early stop: first m positive-count values
                sort(A.begin(), A.end());
                vector<UINT> D = A;
                D.erase(unique(D.begin(), D.end()), D.end());
                int m = RNG(0, len(D) + 1);
                vector<UINT> B;
                X.enumerate(root, [&](UINT k, unsigned int cnt, bool& end) -> void {
                    if (cnt == 0) return;
                    if (len(B) == m) { end = true; return; }
                    B.emplace_back(k);
                });
                assert(B == vector<UINT>(D.begin(), D.begin() + m));
            }
        }
    }
}

// persistent: every old root still answers like its snapshot
template <typename TRIE>
void test_persistent() {
    const int LOG = 6;
    TRIE X;
    vector<typename TRIE::np> roots = {X.new_root()};
    vector<vector<unsigned long long>> snap = {{}};
    For(300) {
        int i = RNG(0, len(roots));
        auto A = snap[i];
        auto root = roots[i];
        unsigned long long x = RNG(0, 1 << LOG);
        if (RNG(0, 3) == 0 && len(A)) {
            int k = RNG(0, len(A));
            x = A[k];
            A.erase(A.begin() + k);
            root = X.add(root, x, -1);
        } else {
            A.emplace_back(x);
            root = X.add(root, x);
        }
        roots.emplace_back(root), snap.emplace_back(A);
        For(j, len(roots)) {
            auto B = snap[j];
            sort(B.begin(), B.end());
            vector<unsigned long long> C;
            X.enumerate(roots[j], [&](unsigned long long k, unsigned int cnt) -> void { For(cnt) C.emplace_back(k); });
            assert(B == C);
        }
    }
}

void test() {
    test_random<Binary_Trie<5, false>, 5>(100, 1000);
    test_random<Binary_Trie_Compressed<5, false>, 5>(100, 1000);
    test_random<Binary_Trie<40, false>, 40>(30, 1000);
    test_random<Binary_Trie_Compressed<40, false>, 40>(30, 1000);
    test_random<Binary_Trie<64, false>, 64>(30, 1000);
    test_random<Binary_Trie_Compressed<64, false>, 64>(30, 1000);
    test_persistent<Binary_Trie<6, true>>();
    test_persistent<Binary_Trie_Compressed<6, true>>();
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
