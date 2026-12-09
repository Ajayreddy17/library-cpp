#ifndef AJAY_AM_SUMMIN_ASSIGN
#define AJAY_AM_SUMMIN_ASSIGN

#include "library/monoid/monoid_summin.hpp"
#include "library/monoid/monoid_assign.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/alg/acted_monoid/summin_assign.hpp
template <typename E, long long none_val = numeric_limits<long long>::max()>
struct ActedMonoid_SumMin_Assign {
    static_assert(is_same_v<E, int> || is_same_v<E, long long>);
    using Monoid_X = Monoid_SumMin<E>;
    using Monoid_A = Monoid_Assign<long long, none_val>;
    using X = typename Monoid_X::value_type;
    using A = typename Monoid_A::value_type;
    static constexpr X act(const X& x, const A& a, const long long& size) {
        if (a == Monoid_A::unit()) return x;
        return {E(size) * a, a};
    }
};
} // namespace mitsuha
#endif // AJAY_AM_SUMMIN_ASSIGN