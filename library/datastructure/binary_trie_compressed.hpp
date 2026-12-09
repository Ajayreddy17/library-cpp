#ifndef AJAY_BINARY_TRIE_COMPRESSED
#define AJAY_BINARY_TRIE_COMPRESSED

#include "library/datastructure/node_pool.hpp"
#include "library/util/call_with_end.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/ds/binary_trie_compressed.hpp
// Same interface as Binary_Trie, with path compression (each edge stores a bit string).
// Non-persistent: <= 2 * #distinct values nodes.
template <int LOG, bool PERSISTENT, typename UINT = unsigned long long, typename SIZE_TYPE = unsigned int>
struct Binary_Trie_Compressed {
    using T = SIZE_TYPE;
    static_assert(is_same_v<T, unsigned int> || is_same_v<T, unsigned long long>);
    static_assert(0 < LOG && LOG <= numeric_limits<UINT>::digits);
    static_assert(numeric_limits<UINT>::digits <= 64);

    struct Node {
        int width;
        UINT val;
        T cnt;
        Node *l, *r;
    };

    Node_Pool<Node> pool;
    using np = Node *;

    void reset() { pool.reset(); }

    np new_root() { return nullptr; }

    np add(np root, UINT val, T cnt = 1) {
        if (!root) root = new_node(0, 0);
        if constexpr (LOG < numeric_limits<UINT>::digits) {
            assert((val >> LOG) == 0 && "add: val must be < 2^LOG");
        }
        return add_rec(root, LOG, val, cnt);
    }

    // f(val, cnt) or f(val, cnt, end), val ascending; cnt can be 0 for erased values
    template <typename F>
    void enumerate(np root, F f) {
        bool end = false;
        auto dfs = [&](auto &dfs, np root, UINT val, int ht) -> void {
            if (ht == 0) {
                call_with_end(f, end, val, root->cnt);
                return;
            }
            np c = root->l;
            if (c) {
                dfs(dfs, c, shl(val, c->width) | (c->val), ht - (c->width));
                if (end) return;
            }
            c = root->r;
            if (c) {
                dfs(dfs, c, shl(val, c->width) | (c->val), ht - (c->width));
                if (end) return;
            }
        };
        if (root) dfs(dfs, root, 0, LOG);
    }

    // k-th smallest (0-indexed) of {x ^ xor_val}
    UINT kth(np root, T k, UINT xor_val) {
        assert(root && k < root->cnt && "kth: k out of range");
        return kth_rec(root, 0, k, LOG, xor_val) ^ xor_val;
    }

    // min of {x ^ xor_val}
    UINT min(np root, UINT xor_val) {
        assert(root && root->cnt && "min: empty");
        return kth(root, 0, xor_val);
    }

    // max of {x ^ xor_val}
    UINT max(np root, UINT xor_val) {
        assert(root && root->cnt && "max: empty");
        return kth(root, (root->cnt) - 1, xor_val);
    }

    // #{x : (x ^ xor_val) < upper}
    T prefix_count(np root, UINT upper, UINT xor_val) {
        if (!root) return 0;
        return prefix_count_rec(root, LOG, upper, xor_val, 0);
    }

    // #{x : lo <= (x ^ xor_val) < hi}
    T count(np root, UINT lo, UINT hi, UINT xor_val) {
        return prefix_count(root, hi, xor_val) - prefix_count(root, lo, xor_val);
    }

private:
    static constexpr int DIG = numeric_limits<UINT>::digits;
    // shifts that also work for k == DIG
    static inline UINT mask(int k) { return (k >= DIG ? ~UINT(0) : (UINT(1) << k) - 1); }
    static inline UINT shl(UINT x, int k) { return (k >= DIG ? UINT(0) : x << k); }
    static inline UINT shr(UINT x, int k) { return (k >= DIG ? UINT(0) : x >> k); }

    np new_node(int width, UINT val) {
        np c = pool.create();
        c->l = c->r = nullptr;
        c->width = width, c->val = val, c->cnt = 0;
        return c;
    }

    np clone(np c) {
        if (!c || !PERSISTENT) return c;
        return pool.clone(c);
    }

    np add_rec(np root, int ht, UINT val, T cnt) {
        root = clone(root);
        root->cnt += cnt;
        if (ht == 0) return root;

        bool go_r = (val >> (ht - 1)) & 1;
        np c = (go_r ? root->r : root->l);
        if (!c) {
            c = new_node(ht, val);
            c->cnt = cnt;
            if (!go_r) root->l = c;
            if (go_r) root->r = c;
            return root;
        }
        int w = c->width;
        if ((val >> (ht - w)) == c->val) {
            c = add_rec(c, ht - w, val & mask(ht - w), cnt);
            if (!go_r) root->l = c;
            if (go_r) root->r = c;
            return root;
        }
        // number of leading bits shared with c's label
        int same = w - 1 - (63 - __builtin_clzll((unsigned long long)((val >> (ht - w)) ^ (c->val))));
        np n = new_node(same, shr(c->val, w - same));
        n->cnt = c->cnt + cnt;
        c = clone(c);
        c->width = w - same;
        c->val = c->val & mask(w - same);
        if ((val >> (ht - same - 1)) & 1) {
            n->l = c;
            n->r = new_node(ht - same, val & mask(ht - same));
            n->r->cnt = cnt;
        } else {
            n->r = c;
            n->l = new_node(ht - same, val & mask(ht - same));
            n->l->cnt = cnt;
        }
        if (!go_r) root->l = n;
        if (go_r) root->r = n;
        return root;
    }

    UINT kth_rec(np root, UINT val, T k, int ht, UINT xor_val) {
        if (ht == 0) return val;
        np left = root->l, right = root->r;
        if ((xor_val >> (ht - 1)) & 1) swap(left, right);
        T sl = (left ? left->cnt : 0);
        np c;
        if (k < sl) c = left;
        else c = right, k -= sl;
        int w = c->width;
        return kth_rec(c, shl(val, w) | (c->val), k, ht - w, xor_val);
    }

    T prefix_count_rec(np root, int ht, UINT LIM, UINT xor_val, UINT val) {
        UINT now = shl(val, ht) ^ (xor_val);
        if (shr(LIM, ht) > shr(now, ht)) return root->cnt;
        if (ht == 0 || shr(LIM, ht) < shr(now, ht)) return 0;
        T res = 0;
        For(k, 2) {
            np c = (k == 0 ? root->l : root->r);
            if (c) {
                int w = c->width;
                res += prefix_count_rec(c, ht - w, LIM, xor_val, shl(val, w) | c->val);
            }
        }
        return res;
    }
};
} // namespace mitsuha
#endif // AJAY_BINARY_TRIE_COMPRESSED
