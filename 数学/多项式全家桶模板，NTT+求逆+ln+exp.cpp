#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * 多项式全家桶 — 卷积 / 求逆 / ln / exp（NTT 实现，模 998244353）
 *
 * 前提条件：
 *   - MOD=998244353 为 NTT 友好质数（2^23·119+1，原根 3），长度取 2 的幂且 ≤2^23；
 *   - polyInv(a,n)：要求 a[0] ≠ 0；
 *   - polyLn(a,n)：要求 a[0] == 1；
 *   - polyExp(a,n)：要求 a[0] == 0；
 *   - 所有运算均在模 MOD 下进行，系数取 [0,MOD)。
 * 复杂度：均为 O(n log n)（牛顿迭代 + NTT）。
 * 用途：生成函数运算、线性递推、组合计数（杭电多校5 A 题等幂和/EGF 类问题）。
 */

const int MOD = 998244353, G = 3;

ll qpow(ll a, ll b) {
    ll r = 1; a %= MOD;
    while (b) { if (b & 1) r = r * a % MOD; a = a * a % MOD; b >>= 1; }
    return r;
}

// 迭代版 NTT
void ntt(vector<int>& a, bool invert) {
    int n = a.size();
    for (int i = 1, j = 0; i < n; i++) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) swap(a[i], a[j]);
    }
    for (int len = 2; len <= n; len <<= 1) {
        ll wlen = qpow(G, (MOD - 1) / len);
        if (invert) wlen = qpow(wlen, MOD - 2);
        for (int i = 0; i < n; i += len) {
            ll w = 1;
            for (int j = 0; j < len / 2; j++) {
                int u = a[i + j], v = a[i + j + len / 2] * w % MOD;
                a[i + j] = (u + v) % MOD;
                a[i + j + len / 2] = (u - v + MOD) % MOD;
                w = w * wlen % MOD;
            }
        }
    }
    if (invert) { ll inv = qpow(n, MOD - 2); for (int& x : a) x = x * inv % MOD; }
}

// 卷积, 结果长度 = |a|+|b|-1
vector<int> polyMul(const vector<int>& a, const vector<int>& b) {
    if (a.empty() || b.empty()) return {};
    int need = a.size() + b.size() - 1, n = 1;
    while (n < need) n <<= 1;
    vector<int> fa(a.begin(), a.end()), fb(b.begin(), b.end());
    fa.resize(n); fb.resize(n);
    ntt(fa, false); ntt(fb, false);
    for (int i = 0; i < n; i++) fa[i] = (ll)fa[i] * fb[i] % MOD;
    ntt(fa, true);
    fa.resize(need);
    return fa;
}

// 多项式求逆: b(x)*a(x) ≡ 1 (mod x^n)。要求 a[0] ≠ 0。牛顿迭代 b <- b*(2 - a*b)
vector<int> polyInv(const vector<int>& a, int n) {
    assert(a[0] != 0);
    vector<int> b(1, qpow(a[0], MOD - 2));
    while ((int)b.size() < n) {
        int m = min((int)b.size() * 2, n);
        vector<int> fa(a.begin(), a.begin() + min((int)a.size(), m));
        fa.resize(m);
        vector<int> ab = polyMul(fa, b);
        ab.resize(m);
        for (int i = 0; i < m; i++) ab[i] = (MOD - ab[i]) % MOD;
        ab[0] = (ab[0] + 2) % MOD; // 2 - a*b
        b = polyMul(b, ab);
        b.resize(m);
    }
    b.resize(n);
    return b;
}

// 求导
vector<int> polyDeriv(const vector<int>& a) {
    int n = a.size();
    vector<int> r(max(0, n - 1));
    for (int i = 1; i < n; i++) r[i - 1] = (ll)a[i] * i % MOD;
    return r;
}

// 积分（需要 1..n 的逆元表）
vector<int> polyInteg(const vector<int>& a, int n) {
    static vector<int> inv; // inv[i] = i^{-1}
    while ((int)inv.size() <= n) {
        int i = (int)inv.size();
        if (i <= 1) inv.push_back(i ? 1 : 0);
        else inv.push_back((ll)(MOD - MOD / i) * inv[MOD % i] % MOD);
    }
    vector<int> r(n, 0);
    for (int i = 1; i <= (int)a.size() && i < n; i++)
        r[i] = (ll)a[i - 1] * inv[i] % MOD;
    return r;
}

// 多项式 ln: 要求 a[0] == 1。ln(a) = ∫ a'/a
vector<int> polyLn(const vector<int>& a, int n) {
    assert(a[0] == 1);
    vector<int> d = polyDeriv(a);
    vector<int> ia = polyInv(a, n);
    vector<int> prod = polyMul(d, ia);
    prod.resize(max(0, n - 1));
    return polyInteg(prod, n);
}

// 多项式 exp: 要求 a[0] == 0。牛顿迭代 b <- b*(1 - ln(b) + a)
vector<int> polyExp(const vector<int>& a, int n) {
    assert(a[0] == 0);
    vector<int> b(1, 1);
    while ((int)b.size() < n) {
        int m = min((int)b.size() * 2, n);
        vector<int> lb = polyLn(b, m);
        vector<int> f(m, 0);
        for (int i = 0; i < m; i++) {
            int ai = (i < (int)a.size()) ? a[i] : 0;
            f[i] = (ai - lb[i] + MOD) % MOD;
        }
        f[0] = (f[0] + 1) % MOD; // 1 - ln(b) + a
        b = polyMul(b, f);
        b.resize(m);
    }
    b.resize(n);
    return b;
}
