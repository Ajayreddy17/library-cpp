#ifndef AJAY_BOOLEAN_RANGE_ADD_POINT_GET
#define AJAY_BOOLEAN_RANGE_ADD_POINT_GET

#include "library/random/base.hpp"
#include "library/random/shuffle.hpp"
#include "library/enumerate/bits.hpp"
#include "library/util/bit_utils.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/setfunc/boolean_range_add_point_get.hpp
// add x to A[i] for lo <= i <= hi (bitwise interval), get A[i]; O((4/3)^LOG) per query
template <typename Monoid>
struct Boolean_Range_Add_Point_Get {
    using MX = Monoid;
    using X = typename MX::value_type;

    const int LOG;
    vector<X> S;
    array<unsigned int, 3> mask; // bit kinds 0: [x0, x1], 1: [x0 + x1, x0], 2: [x0 + x1, x1]

    Boolean_Range_Add_Point_Get(int LOG) : LOG(LOG), mask{} {
        S.assign(1 << LOG, MX::unit());
        init_by_random();
    }

    // random bit kinds
    void init_by_random() {
        mask[0] = mask[1] = mask[2] = 0;
        For(i, LOG) { mask[RNG(0, 3)] |= (unsigned int)(1) << i; }
    }

    // bit kinds chosen greedily for the given queries (call before any add)
    void init_by_query(const vector<pair<unsigned int, unsigned int>>& ADD, const vector<unsigned int>& GET) {
        for (auto& [lo, hi]: ADD) assert((lo & ~hi) == 0);
        mask[0] = mask[1] = mask[2] = 0;
        auto eval = [&]() -> long long {
            long long ans = 0;
            for (auto& [lo, hi]: ADD) {
                unsigned int s = 0;
                s ^= (lo ^ hi) & mask[0];
                s ^= lo & mask[1];
                s ^= (~hi) & mask[2];
                ans += 1 << popcount(s);
            }
            for (unsigned int i: GET) {
                unsigned int s = 0;
                s ^= (~i) & mask[1];
                s ^= i & mask[2];
                ans += 1 << popcount(s);
            }
            return ans;
        };
        vector<int> I(LOG);
        For(i, LOG) I[i] = i;
        shuffle(I);
        array<long long, 3> c;
        for (int i: I) {
            For(k, 3) { mask[k] |= (unsigned int)(1) << i, c[k] = eval(), mask[k] &= ~((unsigned int)(1) << i); }
            int k = min_element(c.begin(), c.end()) - c.begin();
            mask[k] |= (unsigned int)(1) << i;
        }
    }

    // A[i] += x for every i with lo subset i subset hi
    void add(unsigned int lo, unsigned int hi, X x) {
        assert((lo & ~hi) == 0);
        unsigned int a = 0, s = 0, b = 0;
        a ^= lo & mask[0];
        s ^= (lo ^ hi) & mask[0];
        a ^= (~hi) & mask[1];
        s ^= lo & mask[1];
        b ^= lo & mask[1];
        a ^= lo & mask[2];
        s ^= (~hi) & mask[2];
        b ^= (~hi) & mask[2];
        enumerate_all_subset<unsigned int, true>(s, [&](unsigned int t) -> void {
            X y = (__builtin_parity(t & b) ? MX::inverse(x) : x);
            S[a | t] = MX::op(S[a | t], y);
        });
    }

    // A[i]
    X get(unsigned int i) {
        unsigned int a = i & mask[0];
        unsigned int s = 0;
        s ^= (~i) & mask[1];
        s ^= i & mask[2];
        X ANS = MX::unit();
        enumerate_all_subset<unsigned int, true>(s, [&](unsigned int t) -> void { ANS = MX::op(ANS, S[a | t]); });
        return ANS;
    }
};
} // namespace mitsuha
#endif // AJAY_BOOLEAN_RANGE_ADD_POINT_GET
