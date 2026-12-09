#ifndef AJAY_ZALGORITHM
#define AJAY_ZALGORITHM

namespace mitsuha{
// Source: https://github.com/maspypy/library/blob/main/string/z_algorithm.hpp
// z[i] = LCP(s, s[i:]) for 0 <= i <= n: z[0] = n, z[n] = 0 (size n + 1)
template <typename STRING>  // string or vector
vector<int> zalgorithm(const STRING& s) {
    int n = int(s.size());
    if (n == 0) return {};
    vector<int> z(n + 1);
    z[0] = 0;
    for (int i = 1, j = 0; i < n; i++) {
        int& k = z[i];
        k = (j + z[j] <= i) ? 0 : min(j + z[j] - i, z[i - j]);
        while (i + k < n && s[k] == s[i + k]) k++;
        if (j + z[j] < i + z[i]) j = i;
    }
    z[0] = n, z[n] = 0;
    return z;
}
} // namespace mitsuha
#endif // AJAY_ZALGORITHM
