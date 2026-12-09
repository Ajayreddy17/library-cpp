#ifndef AJAY_SPERNER
#define AJAY_SPERNER

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/setfunc/sperner.hpp
// symmetric chain decomposition of the subsets of {0, ..., N - 1}; check(i): i is in the set
namespace Sperner {
// {base set, elements added along the chain, position of the set in its chain}
template <typename F>
tuple<vector<int>, vector<int>, int> get_chain(int N, F check) {
    vector<int> S, ADD;
    int rk = 0;
    for (int i = 0; i < N; ++i) {
        if (check(i)) {
            if (rk == int(ADD.size())) {
                ADD.emplace_back(i);
                ++rk;
            } else {
                ADD.pop_back();
                S.emplace_back(i);
            }
        } else {
            ADD.emplace_back(i);
        }
    }
    return {S, ADD, rk};
}

// element removed to reach the previous set in the chain, -1 if none
template <typename F>
int rm_element(int N, F check) {
    int ans = -1, rk = 0, length = 0;
    for (int i = 0; i < N; ++i) {
        if (check(i)) {
            if (rk == length) {
                ans = i;
                ++length, ++rk;
            } else {
                --length;
            }
        } else {
            ++length;
        }
    }
    return ans;
}

// element added to reach the next set in the chain, -1 if none
template <typename F>
int add_element(int N, F check) {
    int ans = -1, rk = 0, length = 0;
    for (int i = 0; i < N; ++i) {
        if (check(i)) {
            if (rk == length) {
                ++length, ++rk;
            } else {
                --length;
            }
        } else {
            if (rk == length) ans = i;
            ++length;
        }
    }
    return (rk < length ? ans : -1);
}
} // namespace Sperner
} // namespace mitsuha
#endif // AJAY_SPERNER
