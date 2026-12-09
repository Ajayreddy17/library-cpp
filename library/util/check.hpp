#ifndef AJAY_CHECK
#define AJAY_CHECK

namespace mitsuha{
// F is a predicate taking Arg (e.g. FenwickTree::max_right_arg)
template <typename F, typename Arg>
concept check_fn = is_invocable_r_v<bool, F&, Arg>;
} // namespace mitsuha
#endif // AJAY_CHECK
