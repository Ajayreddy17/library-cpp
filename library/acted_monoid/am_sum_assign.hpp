#ifndef AJAY_AM_SUM_ASSIGN
#define AJAY_AM_SUM_ASSIGN

#include "library/monoid/monoid_add.hpp"
#include "library/monoid/monoid_assign.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/alg/acted_monoid/sum_assign.hpp
template <typename E, E none_val = numeric_limits<E>::max()>
struct ActedMonoid_Sum_Assign {
    static_assert(is_same_v<E, int> || is_same_v<E, long long>);
    using Monoid_X = Monoid_Add<E>;
    using Monoid_A = Monoid_Assign<E, none_val>;
    using X = typename Monoid_X::value_type;
    using A = typename Monoid_A::value_type;
    static constexpr X act(const X &x, const A &a, const long long &size) {
        return (a == Monoid_A::unit()) ? x: a * E(size);
    }
};
} // namespace mitsuha
#endif // AJAY_AM_SUM_ASSIGN