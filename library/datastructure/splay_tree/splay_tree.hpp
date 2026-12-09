#ifndef AJAY_SPLAY_TREE
#define AJAY_SPLAY_TREE

#include "library/datastructure/node_pool.hpp"
#include "library/util/pop.hpp"

namespace mitsuha {
// Source: https://github.com/maspypy/library/blob/main/ds/splaytree/splaytree.hpp
/*
Implicit-key splay tree over a Node type (see splay_tree_basic / monoid / ...).
Node must provide: p, l, r, size, x, new_node(np, x), update(), push(), get(),
and as needed set / multiply / apply / reverse / prod / Monoid_X.
If update() computes prod correctly, prod need not be op(lprod, x, rprod).
Nodes come from a growable Node_Pool; all loops are iterative (no recursion depth).
*/
template <typename Node>
struct SplayTree {
    Node_Pool<Node> pool;
    using np = Node *;
    using X = typename Node::value_type;
    using A = typename Node::operator_type;

    vector<np> buf;

    SplayTree() {}
    // the pool grows on demand; the size hint is ignored
    explicit SplayTree(int) {}

    void free_subtree(np c) {
        if (!c) return;
        buf.clear();
        buf.emplace_back(c);
        while (len(buf)) {
            auto c = POP(buf);
            if (c->l) buf.emplace_back(c->l);
            if (c->r) buf.emplace_back(c->r);
            c->p = c->l = c->r = nullptr;
            pool.destroy(c);
        }
    }

    void reset() { pool.reset(); }

    np new_root() { return nullptr; }

    np new_node(const X &x) {
        np n = pool.create();
        Node::new_node(n, x);
        return n;
    }

    // balanced tree of dat in O(N)
    np new_node(const vector<X> &dat) {
        auto dfs = [&](auto &dfs, int l, int r) -> np {
            if (l == r) return nullptr;
            if (r == l + 1) return new_node(dat[l]);
            int m = (l + r) / 2;
            np l_root = dfs(dfs, l, m);
            np r_root = dfs(dfs, m + 1, r);
            np root = new_node(dat[m]);
            root->l = l_root, root->r = r_root;
            if (l_root) l_root->p = root;
            if (r_root) r_root->p = root;
            root->update();
            return root;
        };
        return dfs(dfs, 0, len(dat));
    }

    unsigned int get_size(np root) { return (root ? root->size : 0); }

    np merge(np l_root, np r_root) {
        if (!l_root) return r_root;
        if (!r_root) return l_root;
        assert((!l_root->p) && (!r_root->p));
        splay_kth(r_root, 0); // splayed, so already pushed
        r_root->l = l_root;
        l_root->p = r_root;
        r_root->update();
        return r_root;
    }
    np merge3(np a, np b, np c) { return merge(merge(a, b), c); }
    np merge4(np a, np b, np c, np d) { return merge(merge(merge(a, b), c), d); }

    pair<np, np> split(np root, unsigned int k) {
        assert(!root || !root->p);
        if (k == 0) return {nullptr, root};
        if (k == (root->size)) return {root, nullptr};
        splay_kth(root, k - 1);
        np right = root->r;
        root->r = nullptr, right->p = nullptr;
        root->update();
        return {root, right};
    }
    tuple<np, np, np> split3(np root, unsigned int l, unsigned int r) {
        np nm, nr;
        tie(root, nr) = split(root, r);
        tie(root, nm) = split(root, l);
        return {root, nm, nr};
    }
    tuple<np, np, np, np> split4(np root, unsigned int i, unsigned int j, unsigned int k) {
        np d;
        tie(root, d) = split(root, k);
        auto [a, b, c] = split3(root, i, j);
        return {a, b, c, d};
    }

    // root (already splayed) -> (left subtree, root alone, right subtree)
    tuple<np, np, np> split_L_root_R(np root) {
        unsigned int s = (root->l ? root->l->size : 0);
        return split3(root, s, s + 1);
    }

    // Makes root point at a node whose subtree is exactly [l, r).
    // That node is not the tree root: read it, then splay it right away.
    void goto_between(np &root, unsigned int l, unsigned int r) {
        if (l == 0 && r == root->size) return;
        if (l == 0) {
            splay_kth(root, r);
            root = root->l;
            return;
        }
        if (r == root->size) {
            splay_kth(root, l - 1);
            root = root->r;
            return;
        }
        splay_kth(root, r);
        np rp = root;
        root = rp->l;
        root->p = nullptr;
        splay_kth(root, l - 1);
        root->p = rp;
        rp->l = root;
        rp->update();
        root = root->r;
    }

    vector<X> get_all(const np &root) {
        vector<X> res;
        if (root) res.reserve(root->size);
        buf.clear();
        np c = root;
        while (c || len(buf)) {
            while (c) {
                c->push();
                buf.emplace_back(c);
                c = c->l;
            }
            c = POP(buf);
            res.emplace_back(c->get());
            c = c->r;
        }
        return res;
    }

    X get(np &root, unsigned int k) {
        assert(root == nullptr || !root->p);
        splay_kth(root, k);
        return root->get();
    }

    void set(np &root, unsigned int k, const X &x) {
        assert(root != nullptr && !root->p);
        splay_kth(root, k);
        root->set(x);
    }

    void multiply(np &root, unsigned int k, const X &x) {
        assert(root != nullptr && !root->p);
        splay_kth(root, k);
        root->multiply(x);
    }

    X prod(np &root, unsigned int l, unsigned int r) {
        assert(root == nullptr || !root->p);
        using Mono = typename Node::Monoid_X;
        if (l == r) return Mono::unit();
        assert(0 <= l && l < r && r <= root->size);
        goto_between(root, l, r);
        X res = root->prod;
        splay(root, true);
        return res;
    }

    X prod(np &root) {
        assert(root == nullptr || !root->p);
        using Mono = typename Node::Monoid_X;
        return (root ? root->prod : Mono::unit());
    }

    void apply(np &root, unsigned int l, unsigned int r, const A &a) {
        if (l == r) return;
        assert(0 <= l && l < r && r <= root->size);
        goto_between(root, l, r);
        root->apply(a);
        splay(root, true);
    }
    void apply(np &root, const A &a) {
        if (!root) return;
        root->apply(a);
    }

    void reverse(np &root, unsigned int l, unsigned int r) {
        assert(root == nullptr || !root->p);
        if (l == r) return;
        assert(0 <= l && l < r && r <= root->size);
        goto_between(root, l, r);
        root->reverse();
        splay(root, true);
    }
    void reverse(np root) {
        if (!root) return;
        root->reverse();
    }

    void rotate(Node *n) {
        // move n one step up; push / update are done by the caller
        Node *pp, *p, *c;
        p = n->p;
        pp = p->p;
        if (p->l == n) {
            c = n->r;
            n->r = p;
            p->l = c;
        } else {
            c = n->l;
            n->l = p;
            p->r = c;
        }
        if (pp && pp->l == p) pp->l = n;
        if (pp && pp->r == p) pp->r = n;
        n->p = pp;
        p->p = n;
        if (c) c->p = p;
    }

    // push the lazy tags on the path root -> c, top down
    void push_from_root(np c) {
        buf.clear();
        while (c->p) buf.emplace_back(c), c = c->p;
        c->push();
        Frr(i, len(buf)) buf[i]->push();
    }

    void splay(Node *me, bool push_from_root_done) {
        // push_from_root_done: every proper ancestor of me is already pushed.
        // Afterwards me is the root, pushed and updated.
        if (!push_from_root_done) push_from_root(me);
        me->push();
        while (me->p) {
            np p = me->p;
            np pp = p->p;
            if (!pp) {
                rotate(me);
                p->update();
                break;
            }
            bool same = (p->l == me && pp->l == p) || (p->r == me && pp->r == p);
            if (same) rotate(p), rotate(me);
            if (!same) rotate(me), rotate(me);
            pp->update(), p->update();
        }
        // me only needs updating once, at the end
        me->update();
    }

    void splay_kth(np &root, unsigned int k) {
        assert(0 <= k && k < (root->size));
        while (1) {
            root->push();
            unsigned int s1 = (root->l ? root->l->size : 0);
            unsigned int s2 = (root->size) - (root->r ? root->r->size : 0);
            if (k < s1) root = root->l;
            else if (k < s2) { break; }
            else {
                k -= s2;
                root = root->r;
            }
        }
        splay(root, true);
    }

    // check(x): split so that every node of the left part satisfies check
    template <typename F>
    pair<np, np> split_max_right(np root, F check) {
        if (!root) return {nullptr, nullptr};
        assert(!root->p);
        np c = find_max_right(root, check);
        if (!c) {
            splay(root, true);
            return {nullptr, root};
        }
        splay(c, true);
        np right = c->r;
        if (!right) return {c, nullptr};
        right->p = nullptr;
        c->r = nullptr;
        c->update();
        return {c, right};
    }

    // check(x, cnt), cnt = 1-indexed position of x: every node of the left part satisfies it
    template <typename F>
    pair<np, np> split_max_right_cnt(np root, F check) {
        if (!root) return {nullptr, nullptr};
        assert(!root->p);
        np c = find_max_right_cnt(root, check);
        if (!c) {
            splay(root, true);
            return {nullptr, root};
        }
        splay(c, true);
        np right = c->r;
        if (!right) return {c, nullptr};
        right->p = nullptr;
        c->r = nullptr;
        c->update();
        return {c, right};
    }

    // check(prod): the prod of every prefix of the left part satisfies check
    template <typename F>
    pair<np, np> split_max_right_prod(np root, F check) {
        if (!root) return {nullptr, nullptr};
        assert(!root->p);
        np c = find_max_right_prod(root, check);
        if (!c) {
            splay(root, true);
            return {nullptr, root};
        }
        splay(c, true);
        np right = c->r;
        if (!right) return {c, nullptr};
        right->p = nullptr;
        c->r = nullptr;
        c->update();
        return {c, right};
    }

    // (not in maspy) mirror of split_max_right_prod:
    // right part = longest suffix such that check(prod of every suffix of it) holds
    template <typename F>
    pair<np, np> split_min_left_prod(np root, F check) {
        if (!root) return {nullptr, nullptr};
        assert(!root->p);
        np c = find_min_left_prod(root, check);
        if (!c) {
            splay(root, true);
            return {root, nullptr};
        }
        splay(c, true);
        np left = c->l;
        if (!left) return {nullptr, c};
        left->p = nullptr;
        c->l = nullptr;
        c->update();
        return {left, c};
    }

    // last node (in order) on the search path with check(x); the last visited node is splayed
    template <typename F>
    np find_max_right(np root, const F &check) {
        np last_ok = nullptr, last = nullptr;
        while (root) {
            last = root;
            root->push();
            if (check(root->x)) {
                last_ok = root;
                root = root->r;
            } else {
                root = root->l;
            }
        }
        splay(last, true);
        return last_ok;
    }

    template <typename F>
    np find_max_right_cnt(np root, const F &check) {
        np last_ok = nullptr, last = nullptr;
        long long n = 0;
        while (root) {
            last = root;
            root->push();
            long long k = (root->size) - (root->r ? root->r->size : 0);
            if (check(root->x, n + k)) {
                last_ok = root;
                n += k;
                root = root->r;
            } else {
                root = root->l;
            }
        }
        splay(last, true);
        return last_ok;
    }

    template <typename F>
    np find_max_right_prod(np root, const F &check) {
        using Mono = typename Node::Monoid_X;
        X prod = Mono::unit();
        np last_ok = nullptr, last = nullptr;
        while (root) {
            last = root;
            root->push();
            np tmp = root->r;
            root->r = nullptr;
            root->update();
            X lprod = Mono::op(prod, root->prod);
            root->r = tmp;
            root->update();
            if (check(lprod)) {
                prod = lprod;
                last_ok = root;
                root = root->r;
            } else {
                root = root->l;
            }
        }
        splay(last, true);
        return last_ok;
    }

    // (not in maspy) first node of the longest suffix whose suffix products all satisfy check
    template <typename F>
    np find_min_left_prod(np root, const F &check) {
        using Mono = typename Node::Monoid_X;
        X prod = Mono::unit();
        np last_ok = nullptr, last = nullptr;
        while (root) {
            last = root;
            root->push();
            np tmp = root->l;
            root->l = nullptr;
            root->update();
            X rprod = Mono::op(root->prod, prod);
            root->l = tmp;
            root->update();
            if (check(rprod)) {
                prod = rprod;
                last_ok = root;
                root = root->l;
            } else {
                root = root->r;
            }
        }
        splay(last, true);
        return last_ok;
    }
};
} // namespace mitsuha
#endif // AJAY_SPLAY_TREE
