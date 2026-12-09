#ifndef AJAY_XOR_RANGE
#define AJAY_XOR_RANGE

#include "library/util/call_with_end.hpp"

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/enumerate/xor_range.hpp
template <typename F>
void xor_range(unsigned long long a, unsigned long long lo, unsigned long long hi, F query){
    bool end = false;
    For(k, 64){
        if (lo == hi) break;
        long long b = 1LL << k;
        if (lo & b) {
            call_with_end(query, end, (lo ^ a), (lo ^ a) + b), lo += b;
            if (end) return;
        }
        if (hi & b) {
            call_with_end(query, end, (hi - b) ^ a, ((hi - b) ^ a) + b), hi -= b;
            if (end) return;
        }
        if (a & b) a ^= b;
    }
}
} // namespace mitsuha
#endif // AJAY_XOR_RANGE