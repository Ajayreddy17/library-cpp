#ifndef AJAY_COUNT_SUBSEQ
#define AJAY_COUNT_SUBSEQ

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/string/count_subsequence.hpp
// https://noshi91.hatenablog.com/entry/2023/02/26/135340
template <typename mint, typename STRING>
mint count_subseq(const STRING& S) {
    using T = typename STRING::value_type;
    map<T, mint> dp;
    mint sm = 1;
    for (auto&& x: S) {
        auto it = dp.find(x);
        if (it == dp.end()) {
            dp[x] = sm;
            sm += sm;
        } else {
            mint d = (*it).second;
            (*it).second = sm;
            sm += sm - d;
        }
    }
    return sm;
}
} // namespace mitsuha
#endif // AJAY_COUNT_SUBSEQ