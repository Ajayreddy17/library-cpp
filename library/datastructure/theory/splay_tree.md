# Splay Tree

Headers:

- [`datastructure/splay_tree/splay_sequence.hpp`](../splay_tree/splay_sequence.hpp) — `SplaySequence`, §6
- [`datastructure/splay_tree/splay_tree.hpp`](../splay_tree/splay_tree.hpp) — `SplayTree<Node>`, §1–4, §7–9
- [`datastructure/splay_tree/splay_tree_basic.hpp`](../splay_tree/splay_tree_basic.hpp) — §5
- [`datastructure/splay_tree/splay_tree_monoid.hpp`](../splay_tree/splay_tree_monoid.hpp) — §5
- [`datastructure/splay_tree/splay_tree_commutative_monoid.hpp`](../splay_tree/splay_tree_commutative_monoid.hpp) — §5
- [`datastructure/splay_tree/splay_tree_actedmonoid.hpp`](../splay_tree/splay_tree_actedmonoid.hpp) — §5
- [`datastructure/splay_tree/splay_tree_actedset.hpp`](../splay_tree/splay_tree_actedset.hpp) — §5, §10.5
- [`datastructure/node_pool.hpp`](../node_pool.hpp) — §9
- [`convex/slope_trick/slope_trick_super.hpp`](../../convex/slope_trick/slope_trick_super.hpp) — §10.6
- [`geo/polygon_triangulation.hpp`](../../geo/polygon_triangulation.hpp) — §8

---

## 1. A sequence stored as a tree

The tree stores a sequence `A[0..n)` as its **in-order traversal**. Keys are
not stored: the index of a node is the number of nodes before it, so every node
keeps `size` (the size of its subtree).

![implicit keys](images/sp1_implicit.png)

To find index `k`, start at the root with `s = size(left child)`:

* `k < s`: go left;
* `k = s`: this node;
* `k > s`: `k −= s + 1`, go right.

Insert, erase, cut and paste only rearrange subtrees. Indices shift by
themselves, and the in-order traversal is the new sequence.

Every node also holds a summary of its subtree (`prod`, the product of a monoid
over the subtree's values) and lazy tags waiting to be pushed to its children
(an action `lazy`, a reversal flag `rev`). §3 gives the rules for keeping them
correct.

So a splay tree is a **segment tree whose shape can change**: on top of
`prod` / `apply` over ranges it can insert, erase, reverse and move blocks of
elements.

---

## 2. Splaying

`splay(x)` moves `x` to the root by rotations. A rotation keeps the in-order
traversal and moves `x` one level up. Splaying looks at `x`, its parent `y` and
its grandparent `z`:

![rotations](images/sp2_rotations.png)

* **zig**: `y` is the root. Rotate `x` once.
* **zig-zig**: `x` and `y` are children on the same side. Rotate `y` first,
  then `x`.
* **zig-zag**: they are on opposite sides. Rotate `x` twice.

The zig-zig order (parent first) is what makes the bound below hold. Rotating
only `x` all the way up can keep a path a path.

![splaying a path](images/sp3_path_splay.png)

**Cost.** Let `r(v) = log₂ size(v)` and `Φ = Σ r(v)`. Splaying `x` in a tree with
root `t` takes amortized time at most `3 (r(t) − r(x)) + 1 = O(log n)` (access
lemma). So any `m` operations on a tree of `n` nodes take `O((m + n) log n)`
time. A single operation can still take `Θ(n)`: after `n` appends the tree is
the path above.

Every operation finds a node and splays it, so recently used positions stay
near the root.

---

## 3. Lazy tags: `push` and `update`

A node type (§5) provides:

| member | job |
|---|---|
| `update()` | recompute `size` and `prod` from `x` and the children |
| `push()` | hand `lazy` / `rev` down to the children, then clear them |
| `apply(a)`, `reverse()` | tag the whole subtree in `O(1)`: fix this node's `x` / `prod`, store the tag |

Two rules:

* **Push before going down.** `splay_kth` and the `find_*` searches call
  `push()` on each node they enter. `get_all` does the same during its in-order
  walk.
* **Update after the shape changes.** `rotate` leaves sizes and products alone.
  `splay` updates the parent and grandparent after each step, and `me` once at
  the end.

`splay(me, push_from_root_done)` assumes the tags above `me` were already
pushed. That is true after a top-down search. Starting from a node pointer
(§8), `splay(node, false)` first pushes from the root down to `node`, in that
order.

---

## 4. Split, merge and ranges

![split, goto_between, merge](images/sp4_split_merge.png)

* `split(root, k)`: splay the node at index `k − 1` and cut off its right
  child. Returns `([0, k), [k, n))`.
* `merge(L, R)`: splay the first node of `R`. It has no left child, so `L`
  goes there.
* `goto_between(root, l, r)`: splay index `r` to the root, then splay index
  `l − 1` to the root of its left subtree. The right child of that node holds
  exactly `[l, r)`. Read it or tag it, then splay it back to the top.

`prod`, `apply` and `reverse` on `[l, r)` are `goto_between`, then one `O(1)`
read or tag, then a splay. Each one is `O(log n)` amortized.

---

## 5. Node types

The node type decides what the tree stores:

| node (`SplayTree_*` / `SplaySequence_*` suffix) | stores | adds |
|---|---|---|
| `Basic<S>` | `x` | get, set, reverse, insert, erase, cut / paste |
| `Monoid<Monoid>` | `x`, `prod`, `rev_prod` | `prod`, `multiply`, `max_right` / `min_left` |
| `Commutative_Monoid<Monoid>` | `x`, `prod` | same as `Monoid` |
| `ActedMonoid<AM>` | `x`, `prod`, `lazy` | + `apply(l, r, a)` |
| `ActedSet<AS>` | `x`, `lazy` | `apply(l, r, a)`, no product |

**Reversal and products.** `reverse()` swaps the children and flips `rev`. The
product of a reversed range is the product in the opposite order:

* a **non-commutative** product needs both orders. `Node_Monoid` keeps
  `rev_prod` and swaps `prod ↔ rev_prod` when it reverses;
* a **commutative** product does not change, so `Node_CM` stores only `prod`;
* `Node_AM` (lazy action) stores no reversed product, so it requires
  `Monoid_X::commute` (`static_assert`).

The monoids and acted monoids are the same structs that `SegTree` and
`LazySegTree` take (`Monoid_Add`, `ActedMonoid_Sum_Affine`, ...): `value_type`,
`op`, `unit()`, `commute`; `Monoid_X`, `Monoid_A`, `act`.

---

## 6. `SplaySequence`: the everyday interface

`SplaySequence<Node>` is a dynamic array with the interface of `SegTree` /
`LazySegTree`. It owns its root, so you never pass `np root` around.

```cpp
#include "library/datastructure/splay_tree/splay_sequence.hpp"

SplaySequence_ActedMonoid<ActedMonoid_Sum_Affine<mint>> S(A);   // like LazySegTree<AM> seg(A)
S.insert(i, x);           // A becomes A[0..i) x A[i..n)
S.erase(i);
S.reverse(l, r);
S.apply(l, r, {b, c});    // A[k] = b A[k] + c on [l, r)
mint s = S.prod(l, r);
```

Aliases: `SplaySequence_Basic<S>`, `SplaySequence_Monoid<Monoid>`,
`SplaySequence_Commutative_Monoid<Monoid>`, `SplaySequence_ActedMonoid<AM>`,
`SplaySequence_ActedSet<AS>`. Indices are 0-based and ranges half-open; an
out-of-range index fails an `assert`.

### Same as `SegTree` / `LazySegTree`

| call | meaning |
|---|---|
| `SplaySequence S;` / `S(vector<X> A)` / `S(n, f)` | empty / `A` / `A[i] = f(i)`, `O(n)` |
| `build(A)`, `build(n, f)` | rebuild; returns the handles, `h[i]` = handle of `A[i]` |
| `size()`, `empty()`, `clear()` | |
| `get(i)`, `get_all()` | `A[i]`, the whole array `O(n)` |
| `set(i, x)`, `multiply(i, x)` | `A[i] = x`, `A[i] = op(A[i], x)` |
| `prod(l, r)`, `prod_all()` | `op(A[l], ..., A[r − 1])`, `unit()` if `l = r` |
| `apply(l, r, a)`, `apply_all(a)` | `A[k] = act(A[k], a)` on the range |
| `max_right(l, check)` | largest `r` with `check(prod(l, r))` |
| `min_left(r, check)` | smallest `l` with `check(prod(l, r))` |

`max_right` / `min_left` have the `SegTree` contract: `check(unit())` is true
and `check` is monotone (true while the range is short, false from some
length on). Arguments are in the order of this library's `SegTree`
(`max_right(l, check)`).

### Sequence operations

| call | meaning |
|---|---|
| `insert(i, x)` | put `x` before position `i` (`i = size()`: at the end); returns a handle |
| `push_back(x)`, `push_front(x)` | `insert(size(), x)`, `insert(0, x)`; return a handle |
| `erase(i)`, `pop_back()`, `pop_front()` | remove one element, return its value |
| `erase(l, r)` | remove `A[l, r)` |
| `reverse(l, r)`, `reverse_all()` | |
| `rotate(l, m, r)` | `A[l, r)` becomes `A[m, r) A[l, m)`, like `std::rotate` |
| `T = S.split_off(k)` | `S` keeps `A[0, k)`, `T` gets `A[k, n)` |
| `S.append(T)`, `S.prepend(T)` | `S = S + T` / `S = T + S`; `T` becomes empty |
| `auto [a, b, c] = S.split(i, j)` | `a = A[0, i)`, `b = A[i, j)`, `c = A[j, n)`; any number of cuts `k1 ≤ k2 ≤ ...`; `S` becomes empty |
| `c.concat(a, b)` | `c = c + a + b`; `a`, `b` become empty (`append` for one) |
| `partition_point(check)` | first `i` with `!check(A[i])`, for `check` true on a prefix |

`partition_point` is `std::partition_point` on the elements (not on products).
On a sorted sequence it is `lower_bound` / `upper_bound`:

```cpp
int k = S.partition_point([&](auto& y) { return y < x; });   // lower_bound(x)
S.insert(k, x);                                               // stays sorted
```

### Handles

`insert` / `push_back` / `push_front` return a **handle** (`np`, a node
pointer). It keeps pointing at that element while the sequence changes around
it (inserts, erases, reversals, rotations, lazy updates), until the element
itself is erased.

| call | meaning |
|---|---|
| `h = S.build(A)` | handles of all elements, `h[i]` for `A[i]` |
| `get_all_nodes()` | handles of all elements in the current order, `O(n)` (like `get_all()`) |
| `get_node(i)` | handle of `A[i]` (like `get(i)`) |
| `index(h)` | current position of the element |
| `get(h)`, `set(h, x)`, `multiply(h, x)` | read / change it without knowing its position |
| `erase(h)` | remove it, return its value |

A handle must belong to this sequence (checked by an `assert`). Each call is
`O(log n)` amortized: it splays the element to the root (§8).

```cpp
SplaySequence_Basic<int> S;
auto where = S.build(A);  // where[i] = handle of A[i] (same as push_back one by one)
S.reverse(0, n);
S.index(where[0]);        // n - 1
S.get_node(n - 1);        // == where[0]
```

### Several sequences

All `SplaySequence`s with the same node type share one node pool (§9), so
`split_off` / `append` move elements between them in `O(log n)`. A sequence
returns its nodes to the pool when it is destroyed. It can be moved but not
copied.

### Example: order of jobs under updates

`N` jobs; job `j` takes `A_j` of our time, then `B_j` more time on its own.
Point updates change one `A_j` or `B_j`. After each update, print the minimum
time at which every job is finished.

Doing the jobs by `B` descending is optimal: swapping two adjacent jobs that
are out of that order never makes the finish time worse. In that order the
answer is `max_j (A_1 + ... + A_j + B_j)`. That is a monoid product over the
sorted sequence, with element `(a, a + b)`:

```
(sum, best) · (sum', best') = (sum + sum', max(best, sum + best'))
```

It is not commutative, so use `SplaySequence_Monoid`. Each job keeps a handle,
and an update erases the job and inserts it again at its sorted place:

```cpp
struct Mono {
    using value_type = pair<long long, long long>;   // (sum of a, best)
    static value_type op(const value_type& L, const value_type& R) {
        return {L.first + R.first, max(L.second, L.first + R.second)};
    }
    static value_type unit() { return {0, -linf}; }
    static constexpr bool commute = false;
};

SplaySequence_Monoid<Mono> S;
vector<decltype(S)::np> node(N);   // or, for a sorted initial A: node = S.build(...)
auto add = [&](int i) {   // keep B descending; b of an element is best - sum
    int k = S.partition_point([&](auto& x) { return x.second - x.first >= B[i]; });
    node[i] = S.insert(k, {A[i], A[i] + B[i]});
};
For(i, N) add(i);
// query: change A[i] or B[i], then
S.erase(node[i]);
add(i);
print(S.prod_all().second);
```

`O(log N)` amortized per query.

---

## 7. Raw `SplayTree<Node>` interface

`SplayTree<Node>` is what `SplaySequence` is built on: it holds the node pool
and the algorithms, and every function takes the root it works on. Use it to
work on node fields directly (§10.4), or to write a node type of your own
(§10.6).

```cpp
SplayTree_ActedMonoid<ActedMonoid_Sum_Affine<mint>> ST;
using np = decltype(ST)::np;
np root = ST.new_node(A);            // balanced tree from a vector, O(n)
np one = ST.new_node(x);             // a single node
np empty = ST.new_root();            // nullptr = empty sequence
```

Functions that take `np &root` replace `root` with the new root after
splaying. A tree passed to `split` / `merge` must be a whole tree
(`root->p == nullptr`).

| call | result |
|---|---|
| `get_size(root)` | `n` |
| `get(root, k)`, `set(root, k, x)`, `multiply(root, k, x)` | point access |
| `prod(root, l, r)`, `prod(root)` | product of `[l, r)` / of everything |
| `apply(root, l, r, a)`, `apply(root, a)` | act on `[l, r)` / on everything |
| `reverse(root, l, r)`, `reverse(root)` | reverse `[l, r)` / everything |
| `get_all(root)` | the whole sequence, `O(n)` |
| `split(root, k)`, `split3(root, l, r)`, `split4(root, i, j, k)` | cut into 2 / 3 / 4 trees |
| `merge(a, b)`, `merge3`, `merge4` | concatenate |
| `split_L_root_R(root)` | `(left subtree, root alone, right subtree)` of a splayed root |
| `goto_between(root, l, r)` | §4 |
| `splay_kth(root, k)` | bring index `k` to the root |
| `splay(node, false)` | bring a node you hold to the root (§8) |
| `free_subtree(root)`, `reset()` | §9 |

Searches, all splitting a tree in two:

| call | left part = longest prefix such that |
|---|---|
| `split_max_right(root, check)` | `check(x)` holds for each element |
| `split_max_right_cnt(root, check)` | `check(x, cnt)` holds, `cnt` = 1-indexed position |
| `split_max_right_prod(root, check)` | `check(prod)` holds for each prefix |
| `split_min_left_prod(root, check)` | (right part) `check(prod)` holds for each suffix |

The `find_*` versions return the boundary node (or `nullptr`) instead of
splitting. They splay the last node they visited, so the search cost is
amortized as well.

---

## 8. Holding pointers to nodes

`new_node` returns a pointer that stays valid until the node is freed. Keep
`node[i]` for element `i`. Then "where is element `i` now?" is:

```cpp
ST.splay(node[i], false);                            // push from the root first
int pos = (node[i]->l ? node[i]->l->size : 0);       // index of element i
np root = node[i];                                   // node[i] is now the root
```

This is what `SplaySequence::index(h)` does. From there you can split right
before or after element `i`, or walk left to the first element of its
sequence. With many sequences in one `SplayTree` (each tree is a sequence),
this also tells which sequence an element is in:

* Cycle decomposition of a permutation under swaps: each cycle is a sequence.
  Swapping two elements of one cycle splits it into two, and swapping across
  two cycles joins them. Both are a rotate plus a `split` / `merge` around
  `node[i]` and `node[j]`.
* `polygon_triangulation` keeps the edges crossed by a sweep line in one tree,
  ordered left to right, and finds an edge's place by splaying its node.

---

## 9. Memory

Nodes come from a `Node_Pool`: blocks of `4096` nodes plus a free list. No size
is given in advance. `SplayTree(n)` still compiles and ignores `n`.

* `free_subtree(root)`: put every node of that tree on the free list.
  `SplaySequence::erase` and its destructor do this.
* `reset()`: drop every node of a `SplayTree` at once and keep the blocks
  (multi-test input).
* A destroyed pool hands its blocks to the next one, so a `SplayTree` local to
  `solve()` costs no new allocation per test.
* `SplaySequence<Node>::tree()` is one `SplayTree<Node>` shared by all
  sequences of that node type. It is never destroyed, so global sequences are
  safe.

`get_all`, `free_subtree` and `splay(node, false)` use explicit stacks. A tree
of depth `10⁶` (appending one node at a time builds one) is handled without
recursion.

---

## 10. Patterns from contests

### 10.1 Dynamic sequence with range operations

Insert, erase, reverse, range affine, range sum (Library Checker
*Dynamic Sequence Range Affine Range Sum*): the code in §6.

### 10.2 Cut and paste

Move `A[r]` in front of `A[l]` (a cyclic shift of `A[l..r]`), with range min
and point update (AOJ 1508):

```cpp
SplaySequence_Monoid<Monoid_Min<int>> S(A);
S.rotate(l, r, r + 1);     // A[l, r] -> A[r] A[l, r)
S.prod(l, r + 1);
S.set(i, x);
```

Any rearrangement of blocks is a few `rotate` / `split_off` / `append` calls.

### 10.3 Order under updates

The jobs example in §6: keep the items sorted by the exchange-argument order,
keep a handle per item, and on an update erase the item and insert it again.
The answer is a (usually non-commutative) monoid product over the order.

### 10.4 Collapse a range into one element

Replace `A[l..r)` by one element equal to its sum (yukicoder 1441). After
`goto_between`, the node holds `[l, r)` as its subtree. Cut its children and
store the sum in the node (raw interface):

```cpp
SplayTree_Monoid<Monoid_Add<long long>> ST;
auto root = ST.new_node(A);
ST.goto_between(root, l, r);
root->l = root->r = nullptr;
root->x = root->prod;
root->update();
ST.splay(root, true);
```

With `SplaySequence`: `x = S.prod(l, r); S.erase(l, r); S.insert(l, x);`.

### 10.5 Sorted values, lazy shift, halving

Codeforces 702F: shirts sorted by (quality desc, price asc). Each customer buys
every shirt they can afford, in that order. Process the shirts one by one and
keep all customers' money sorted in one sequence. A shirt of price `c` changes
every `x ≥ c` to `x − c`.

![halving](images/sp5_halving.png)

* `x ≥ 2c`: after the change still `≥ c >` every untouched value. One lazy
  `apply` on that part, and the order is kept.
* `c ≤ x < 2c`: becomes `x − c < c`, mixed into the untouched part. Take these
  values out and insert them again one by one. Each time this happens to a
  value, it drops below half of what it was, so it happens at most `log₂ X`
  times per value.

Total `O((n + q) log n log X)` amortized.

```cpp
// element (money, bought, id); the action adds (-c, +1)
SplaySequence_ActedSet<AS> S(sorted_customers);
auto below = [&](long long v) { return [=](auto& s) { return get<0>(s) < v; }; };
// per shirt of price c:
auto T = S.split_off(S.partition_point(below(c)));     // S: x < c,  T: x >= c
T.apply_all({-c, 1});
auto U = T.split_off(T.partition_point(below(c)));     // T: halved,  U: still >= c
for (auto s: T.get_all()) S.insert(S.partition_point(below(get<0>(s))), s);
S.append(U);
```

The same idea works for any update that splits sorted values into a part that
keeps its order and a part where each value shrinks geometrically, e.g.
`x → x mod c` or `x → x − c` for `x ≥ c`.

### 10.6 A custom node: piecewise linear convex functions

`Slope_Trick_Super<T>` stores a convex piecewise linear function on `[x0, x1]`
as its slope at `x0` plus the breakpoints `(x, Δslope)`, sorted by `x`. The
node keeps:

* `prod = (Σ Δslope, Σ x · Δslope)`, which gives `f(x)` from one
  `split_max_right` on `x`;
* a lazy shift `add_x` (move all breakpoints, for `f(x − c)`), whose effect on
  `prod` is `Σ x·a += add_x · Σ a`.

Adding two functions inserts the smaller set of breakpoints into the larger one
(`insert_all`: split, then `merge3`, for each). Min-plus convolution, `min`,
prefix / suffix minimum (`clear_right`, `clear_left`) and `|x − a|` are splits
and lazy shifts on this tree.

To write a node of your own: copy one of the §5 nodes and keep the members
`SplayTree` reads (`p, l, r, size, x`, `value_type`, `operator_type`,
`new_node`, `update`, `push`, `get`, and `prod` / `Monoid_X` if products are
used). `update()` only has to get `prod` right; it does not have to equal
`op(lprod, x, rprod)`. Then `SplaySequence<YourNode>` gives the §6 interface
on top of it.

---

## 11. Costs

`n` = current size. All bounds are amortized over the whole run.

| operation | time |
|---|---|
| build, `get_all`, `clear` | `O(n)` |
| get / set / multiply / prod / apply / reverse | `O(log n)` |
| insert / erase / rotate / split_off / append | `O(log n)` |
| `split(k1, ..., km)`, `concat` of `m` pieces | `O(m log n)` |
| `max_right`, `min_left`, `partition_point` | `O(log n)` |
| handle calls (`index`, `get_node(i)`, `get(h)`, `erase(h)`, ...) | `O(log n)` |
| `get_all_nodes()` | `O(n)` |
| `erase(l, r)` | `O(log n + (r − l))` |
