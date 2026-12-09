#ifndef AJAY_CALL_WITH_END
#define AJAY_CALL_WITH_END

namespace mitsuha{
// Callback helper for enumerate-style functions.
// If f accepts a trailing bool& (the stop flag), calls f(args..., end); set end = true
// inside f to stop the enumeration. Otherwise calls f(args...) and never stops early.
template <typename F, typename... Args>
inline void call_with_end(F &f, bool &end, Args &&...args) {
    if constexpr (is_invocable_v<F &, Args..., bool &>) f(std::forward<Args>(args)..., end);
    else f(std::forward<Args>(args)...);
}
} // namespace mitsuha
#endif // AJAY_CALL_WITH_END
