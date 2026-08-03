#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * NTT 快速数论变换 — 卷积 / 多项式乘法
 * 模数 MOD = 998244353 (质数, 2^23·119+1), 原根 G = 3。
 * 把"枚举 i+j=k 求和"识别成卷积, O(n²) → O(n log n)。
 *
 * 同算法多用途:
 *   1) 多项式乘法 / 卷积 (本文件);
 *   2) 生成函数运算 (EGF/闭式, N4-K / N2-J / N5-M);
 *   3) 分治 FFT (CDQ)、多项式逆/exp/ln、字符串匹配等。
 *
 * 其它 NTT 友好模数(可替换 MOD/G):
 *   1004535809(原根3), 469762049(3), 167772161(3) 等。
 * 前提条件：
 *   - MOD 必须为 NTT 友好质数（形如 2^k·c+1 且有原根，如 998244353 原根 3）；
 *   - 变换长度取 ≥|a|+|b|-1 的 2 的幂，且 ≤ 该质数支持的最大 2 的幂（998244353 为 2^23）；
 *   - 输入系数需 < MOD；结果为模 MOD 的卷积。
*/

const int MOD = 998244353;
const int G = 3;

// 快速幂
ll qpow(ll a, ll b, ll mod = MOD) {
    ll res = 1; a %= mod;
    while (b) {
        if (b & 1) res = res * a % mod;
        a = a * a % mod;
        b >>= 1;
    }
    return res;
}

// 迭代版 NTT (位反转 + 蝶形)
void ntt(vector<int>& a, bool invert) {
    int n = (int)a.size();

    // 位反转置换
    for (int i = 1, j = 0; i < n; i++) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) swap(a[i], a[j]);
    }

    for (int len = 2; len <= n; len <<= 1) {
        ll wlen = qpow(G, (MOD - 1) / len);
        if (invert) wlen = qpow(wlen, MOD - 2); // 逆变换用原根的逆
        for (int i = 0; i < n; i += len) {
            ll w = 1;
            for (int j = 0; j < len / 2; j++) {
                int u = a[i + j];
                int v = (ll)a[i + j + len / 2] * w % MOD;
                a[i + j] = (u + v) % MOD;
                a[i + j + len / 2] = (u - v + MOD) % MOD;
                w = w * wlen % MOD;
            }
        }
    }

    if (invert) {
        ll inv_n = qpow(n, MOD - 2);
        for (int& x : a) x = (ll)x * inv_n % MOD;
    }
}

// 卷积 a * b, 结果长度 = |a| + |b| - 1
vector<int> convolution(vector<int> a, vector<int> b) {
    if (a.empty() || b.empty()) return {};
    int need = (int)a.size() + (int)b.size() - 1;
    int n = 1;
    while (n < need) n <<= 1;
    a.resize(n);
    b.resize(n);
    ntt(a, false);
    ntt(b, false);
    for (int i = 0; i < n; i++) a[i] = (ll)a[i] * b[i] % MOD;
    ntt(a, true);
    a.resize(need);
    return a;
}

// 使用示例:
//   vector<int> A = {1, 2, 3}, B = {4, 5};      // (1+2x+3x^2)(4+5x) = 4+13x+22x^2+15x^3
//   vector<int> C = convolution(A, B);          // {4, 13, 22, 15}
// ============================================================================
