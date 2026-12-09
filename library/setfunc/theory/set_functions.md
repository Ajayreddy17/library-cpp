# Set Functions

Headers:

- [`setfunc/bitwise_transform.hpp`](../bitwise_transform.hpp) — §2
- [`setfunc/zeta.hpp`](../zeta.hpp) — §3
- [`setfunc/or_convolution.hpp`](../or_convolution.hpp) — §4
- [`setfunc/and_convolution.hpp`](../and_convolution.hpp) — §4
- [`setfunc/hadamard.hpp`](../hadamard.hpp) — §5
- [`setfunc/xor_convolution.hpp`](../xor_convolution.hpp) — §5
- [`setfunc/division_free_xor_convolution.hpp`](../division_free_xor_convolution.hpp) — §5
- [`setfunc/ranked_zeta.hpp`](../ranked_zeta.hpp) — §6
- [`setfunc/subset_convolution.hpp`](../subset_convolution.hpp) — §6
- [`setfunc/sps_inv.hpp`](../sps_inv.hpp) — §7
- [`setfunc/sps_exp.hpp`](../sps_exp.hpp) — §7
- [`setfunc/sps_log.hpp`](../sps_log.hpp) — §7
- [`setfunc/sps_composition.hpp`](../sps_composition.hpp) — §7
- [`setfunc/power_projection_of_sps.hpp`](../power_projection_of_sps.hpp) — §8
- [`setfunc/online/online_subset_zeta.hpp`](../online/online_subset_zeta.hpp) — §9
- [`setfunc/online/online_subset_mobius.hpp`](../online/online_subset_mobius.hpp) — §9
- [`setfunc/online/online_or_convolution.hpp`](../online/online_or_convolution.hpp) — §9
- [`setfunc/boolean_range_add_point_get.hpp`](../boolean_range_add_point_get.hpp) — §10
- [`setfunc/all_k_subset.hpp`](../all_k_subset.hpp) — §11
- [`setfunc/xor_submask_lower_bound.hpp`](../xor_submask_lower_bound.hpp) — §12
- [`setfunc/count_surjection.hpp`](../count_surjection.hpp) — §13
- [`setfunc/maxmin_partition.hpp`](../maxmin_partition.hpp) — §14
- [`setfunc/sperner.hpp`](../sperner.hpp) — §15

A **set function** on `n` elements is an array `A[0..2^n)`: index `s` is a
subset of `{0, ..., n − 1}`, element `i` in `s` when bit `i` of `s` is set.
Every transform here walks the `n` bits; the sizes are powers of two.

Example used throughout (`n = 3`):

```
s       000 001 010 011 100 101 110 111
A[s]      3   1   4   1   5   9   2   6
B[s]      2   7   1   8   2   8   1   8
```

---

## 1. Notation

* `t ⊆ s`: `(t & s) == t`. `s \ t`: `s & ~t`. `|s|`: `popcount(s)`.
* A transform of size `2^n` is `n` passes; pass `i` pairs every `s` without
  bit `i` with `s | 1 << i` and updates the pair.

---

## 2. `bitwise_transform`: one butterfly for all transforms

```cpp
bitwise::bitwise_transform<bitwise::trans_type::subset_zeta>(A);   // in place
```

The array is split in halves (`bit n − 1` = 0 / 1), each half is transformed
recursively, then pair `(a[i], a[H + i])` is combined. The size is a template
argument down the recursion (`len(A)` ≤ `2^25`), so every loop has a constant
bound and vectorizes.

| `trans_type` | pair `(x, y)` → |
|---|---|
| `hadamard` | `(x + y, x − y)` |
| `subset_zeta` / `subset_mobius` | `(x, y + x)` / `(x, y − x)` |
| `superset_zeta` / `superset_mobius` | `(x + y, y)` / `(x − y, y)` |
| `ranked_zeta` / `ranked_mobius` | as subset, on arrays (§6) |
| `superset_zeta_or` | `(x \| y, y)` |

`zeta.hpp`, `hadamard.hpp` and `ranked_zeta.hpp` are named wrappers over it.

---

## 3. Zeta and Möbius

```
subset_zeta:     A'[s] = Σ_{t ⊆ s} A[t]        subset_mobius   = its inverse
superset_zeta:   A'[s] = Σ_{t ⊇ s} A[t]        superset_mobius = its inverse
```

After pass `i`, `A[s]` sums over the `t ⊆ s` that agree with `s` above bit
`i`; after all `n` passes, over every `t ⊆ s`. Möbius runs the same passes
with `−`, which is inclusion–exclusion:
`A[s] = Σ_{t ⊆ s} (−1)^{|s \ t|} A'[t]`.

```
subset_zeta(A)    3  4  7  9  8 18 14 31      (A'[011] = A[000]+A[001]+A[010]+A[011])
superset_zeta(A) 31 17 13  7 22 15  8  6
```

`O(n 2^n)` each.

---

## 4. OR and AND convolution

```
or_convolution(A, B)[k]  = Σ_{i | j = k} A[i] B[j]
and_convolution(A, B)[k] = Σ_{i & j = k} A[i] B[j]
```

`i | j ⊆ s` exactly when `i ⊆ s` and `j ⊆ s`, so the subset zeta of the OR
convolution is the pointwise product of the subset zetas:
`zeta(C) = zeta(A) · zeta(B)`, then Möbius. AND uses superset zeta the same way.

```
or_convolution(A, B)   6  30  15 111  26 280  37 642
and_convolution(A, B) 344 223 98  64 154 192  24  48
```

---

## 5. Hadamard and XOR convolution

```
hadamard(A)[j] = Σ_i (−1)^{|i & j|} A[i]          (not divided by 2^n)
xor_convolution(A, B)[k] = Σ_{i ^ j = k} A[i] B[j]
```

`(−1)^{|(i ^ j) & k|} = (−1)^{|i & k|} (−1)^{|j & k|}`, so Hadamard turns XOR
convolution into a pointwise product. Hadamard twice multiplies by `2^n`, so
`xor_convolution` divides by `2^n` at the end.

```
hadamard(A)            31 −3  5 −1 −13 13 −7 −1
xor_convolution(A, B) 157 136 155 132 149 134 150 134
```

`division_free_xor_convolution(A, B)` gives the same result without dividing,
so it works where `2` is not invertible (`Z / 2^64`, `Z / 2^k`, any
commutative ring). Substituting `x = y − 1` per coordinate turns XOR into a
ranked subset convolution (§6) with polynomial entries; it is
`O(n^2 2^n)` plus the polynomial products.

---

## 6. Subset convolution

```
subset_convolution(A, B)[k] = Σ_{i | j = k, i & j = 0} A[i] B[j]
```

OR convolution also counts overlapping pairs. Split by size: a pair is
disjoint with `i | j = k` exactly when `|i| + |j| = |k|`. So rank by
popcount:

* `ranked_zeta<T, LIM>(A)`: `R[s][d]` = subset zeta of `A` restricted to
  `|t| = d` (`LIM ≥ n` = array length);
* multiply ranks as polynomials pointwise: `C[s][d] = Σ_e RA[s][e] RB[s][d−e]`;
* `ranked_mobius` undoes the zeta and keeps `C[s][|s|]`.

```
subset_convolution(A, B)  6 23 11 55 16 79 20 134
```

`O(n^2 2^n)`.

---

## 7. Set power series

A set power series (SPS) is a set function with subset convolution as product.

| Call | Result |
|---|---|
| `sps_inv<mint, LIM>(f)` | `g` with `f * g = [s = ∅]`, needs `f[∅] = 1` |
| `sps_exp<mint, LIM>(s)` | `Σ_k s^k / k!`, needs `s[∅] = 0` |
| `sps_log<mint, LIM>(f)` | inverse of `exp`, needs `f[∅] = 1` |
| `sps_composition_egf<mint, LIM>(f, s)` | `Σ_k f[k] s^k / k!` (`s[∅] = 0`) |
| `sps_composition_poly<mint, LIM>(f, s)` | `Σ_k f[k] s^k` |

`sps_inv` works rank by rank: in a ranked zeta, every `s` holds a polynomial
`F(x) = Σ_d R[s][d] x^d`, and the inverse SPS is `1 / F(x) mod x^{n+1}`
pointwise, computed by `g_k = −Σ_{i<k} g_i f_{k−i}`.

```
f = {1, 2, 3, 4}          sps_inv(f) = {1, −2, −3, 8}
check at s = 11: 1·8 + 2·(−3) + 3·(−2) + 4·1 = 0
```

---

## 8. Power projection

```cpp
power_projection_of_sps<mint, LIM>(wt, s, M);   // y[k] = Σ_i wt[i] · (s^k)[i], k < M
```

The answer is linear in `wt`: it is the transpose of "multiply by `s`"
(`transposed_subset_convolution`) applied repeatedly, done bit by bit from the
top like `sps_exp`. `s[∅] = c` is split off: `s^k = Σ_j C(k, j) c^{k−j} (s − c)^j`,
one polynomial convolution with `c^i / i!`.

```
s = {0, 1, 1, 0} (= x0 + x1), wt = all 1
y = {1, 2, 2, 0}      (s^2 = 2·x0x1, s^3 = 0)
```

---

## 9. Online transforms

Values arrive in index order `0, 1, 2, ...`, and each answer is needed before
the next value is known (a DP where `A[i]` depends on earlier results).

```cpp
Online_Subset_Zeta<T> Z(LOG);
T z = Z.set(i, a);        // A[i] = a; returns subset_zeta(A)[i]; i must be the next index
T w = Z.assume(i, a);     // what set would return, without storing a
```

Think of a segment tree over indices: every finished block of `2^k` indices
is already zeta-transformed inside, so the answer for `i` adds `A[i − 2^j]`
for each set bit `j` of `i`. `Online_Subset_Mobius` is the same with `−`, and
`Online_Or_Convolution` is zeta, zeta, product, Möbius one index at a time:

```cpp
Online_Or_Convolution<T> C(LOG);
T c = C.set(i, a_i, b_i);  // (A or-conv B)[i]
```

`O(n)` amortized per `set`.

```
A in order: Z.set returns 3 4 7 9 8 18 14 31   (= subset_zeta(A))
```

---

## 10. `Boolean_Range_Add_Point_Get`

```cpp
Boolean_Range_Add_Point_Get<Monoid_Add<long long>> D(LOG);
D.add(lo, hi, x);   // A[i] += x for every lo ⊆ i ⊆ hi
D.get(i);           // A[i]
```

Every bit of the index is stored in one of three encodings, chosen per bit
(`x0`, `x1` = the values for bit `= 0` and `= 1`):

| kind | stored pair | `add` touches both halves when | `get` touches both halves when |
|---|---|---|---|
| 0 | `[x0, x1]` | the bit is free (`lo` 0, `hi` 1) | never |
| 1 | `[x0 + x1, x0]` | `lo` has the bit | `i` lacks the bit |
| 2 | `[x0 + x1, x1]` | `hi` lacks the bit | `i` has the bit |

A query touches `2^(number of bits that need both halves)` entries; with
kinds assigned at random this is `(4/3)^LOG` expected per query.
`init_by_query(ADD, GET)` chooses the kind of each bit greedily for a known
query list. The monoid needs `inverse` (`Monoid_Add`, `Monoid_Xor`).

---

## 11. `all_k_subset`: submasks of a fixed size

```cpp
for (unsigned s: all_k_subset<unsigned>(0b10110, 2)) ...   // 6 18 20 (= 00110 10010 10100)
for (auto t: all_nCk<unsigned long long>(n, k)) ...        // k-subsets of {0..n−1}
```

Enumerate `k`-bit numbers below `2^{|s|}` in increasing order (Gosper's hack:
`y = t + lowbit(t)`, then refill the low bits), and spread each one over the
bits of `s` with `_pdep_u64`. Ascending order is kept.

---

## 12. `xor_submask_lower_bound`

```cpp
xor_submask_lower_bound<UINT>(a, b, S);   // min (b ^ t) ≥ a over t ⊆ S; UINT(−1) if none
```

`b ^ t` can set or clear any bit of `S` and keeps the other bits of `b`, so
the reachable values are `b` with the `S` bits chosen freely. The answer
copies `a` on the `S` bits down to the highest bit where `a` and `b` differ
outside `S`, then fixes the rest greedily, in `O(1)` bit operations.

```
a = 13, b = 6, S = 9:  14    (b ^ 8 = 14 ≥ 13; b ^ 9 = 15)
a = 16, b = 6, S = 9:  −1    (largest reachable is 15)
```

---

## 13. `count_surjection`

```cpp
count_surjection<mint>(n, m);   // maps {1..n} → {1..m} hitting every element
```

Inclusion–exclusion on the missed values:
`Σ_{i=0}^{m} (−1)^{m−i} C(m, i) i^n`. `count_surjection(5, 3) = 150`,
`count_surjection(4, 4) = 24`. Equals `m! S(n, m)` (Stirling, second kind).

---

## 14. `maxmin_partition`

```cpp
maxmin_partition<WT>(K, A);   // max over splits of A into K groups of the smallest group sum
```

`A = {3, 1, 4, 1, 5}`: `K = 2` gives `7` (`{3, 4} | {1, 1, 5}`), `K = 3` gives `4`.
DP over the set of used elements with the state (groups closed so far, sum of
the open group), closing a group once its sum is enough for the remaining
average; `O(N 2^N)`. Values non-negative.

---

## 15. Sperner: symmetric chain decomposition

The subsets of `{0..N−1}` split into chains `S ⊂ S + a1 ⊂ S + a1 + a2 ⊂ …`,
each going from size `k` to `N − k`. The largest family with no set inside
another has `C(N, ⌊N/2⌋)` sets, one per chain.

Read the set as a bracket string over `i = 0..N−1`: element in the set = `)`,
not in = `(`. In every matched pair the `)` is in all sets of the chain (that
is `S`) and the `(` in none. The unmatched positions `ADD` read
`)) … ) (( … (`: the chain moves the boundary between the `)`s and the `(`s,
and `rk` is the number of `)`s.

```cpp
auto [S, ADD, rk] = Sperner::get_chain(N, check);   // check(i): i in the set
// the set = S + first rk elements of ADD
Sperner::rm_element(N, check);    // element removed for the previous set in the chain, −1 if none
Sperner::add_element(N, check);   // element added for the next set, −1 if none
```

`N = 3`:

```
chain: {} → {0} → {0,1} → {0,1,2}
chain: {1} → {1,2}
chain: {2} → {0,2}
```
