#ifndef AJAY_MONOID_ASSIGN
#define AJAY_MONOID_ASSIGN

namespace mitsuha {
// Source: https://github.com/maspypy/library/blob/main/alg/monoid/assign.hpp
// none_val (the "no assignment" marker) defaults to numeric_limits<X>::max()
template <typename X, X none_val = numeric_limits<X>::max()>
struct Monoid_Assign {
    static_assert(is_same_v<X, int> || is_same_v<X, long long>);
    using value_type = X;
    static X op(X x, X y) { return (y == none_val ? x : y); }
    static constexpr X unit() { return none_val; }
    static constexpr bool commute = false;
};
} // namespace mitsuha
#endif // AJAY_MONOID_ASSIGN