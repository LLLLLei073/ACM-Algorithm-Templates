#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * 斯特林数 — 第二类 / 第一类 + 贝尔数
 *
 * 第二类斯特林数 S(n,k): n 个有标号元素划分成 k 个非空集合的方案数。
 *   S(n,k) = S(n-1,k-1) + k·S(n-1,k), 边界 S(0,0)=1。
 * 第一类斯特林数 s(n,k) (无符号): n 个有标号元素排列成 k 个非空环的方案数。
 *   s(n,k) = s(n-1,k-1) + (n-1)·s(n-1,k), 边界 s(0,0)=1。
 * 贝尔数 B(n) = Σ_{k=0..n} S(n,k): n 个元素的全划分方案数。
 *
 * 同算法多用途:
 *   1) 幂和转组合: x^m = Σ_{k=0..m} S(m,k)·k!·C(x,k), 用于 Σ i^m;
 *   2) 计数题的第二类斯特林 (集合划分, H1-I);
 *   3) 单行/单列可用 NTT + 卷积 O(n log n) 求解 (本文件给 O(n²) 基础版)。
 * 前提条件：
 *   - 本模板为 O(n²) DP，n 需适中；
 *   - 模数须为质数（求逆元用费马）；
 *   - combSmall 要求 x+1 < mod，否则需 Lucas。
*/

struct Stirling {
    int n;
    ll mod;
    vector<vector<ll>> s2, s1; // 第二类 / 第一类 (无符号)
    vector<ll> fac, invfac;    // 阶乘 / 阶乘逆元 (用于幂和)

    Stirling(int _n, ll _mod = 1e9 + 7) : n(_n), mod(_mod) {
        init();
    }

    void init() {
        fac.assign(n + 2, 1);
        for (int i = 1; i <= n + 1; i++) fac[i] = fac[i - 1] * i % mod;
        invfac.assign(n + 2, 1);
        invfac[n + 1] = qpow(fac[n + 1], mod - 2);
        for (int i = n; i >= 0; i--) invfac[i] = invfac[i + 1] * (i + 1) % mod;

        s2.assign(n + 1, vector<ll>(n + 1, 0));
        s1.assign(n + 1, vector<ll>(n + 1, 0));
        s2[0][0] = 1;
        s1[0][0] = 1;
        for (int i = 1; i <= n; i++) {
            for (int k = 1; k <= i; k++) {
                s2[i][k] = (s2[i - 1][k - 1] + (ll)k * s2[i - 1][k]) % mod;
                s1[i][k] = (s1[i - 1][k - 1] + (ll)(i - 1) * s1[i - 1][k]) % mod;
            }
        }
    }

    ll qpow(ll a, ll b) const {
        ll r = 1; a %= mod;
        while (b) { if (b & 1) r = r * a % mod; a = a * a % mod; b >>= 1; }
        return r;
    }

    ll C(int x, int k) const {
        if (k < 0 || k > x || x > n + 1) return 0;
        return fac[x] * invfac[k] % mod * invfac[x - k] % mod;
    }

    // 通用组合数 C(x,k) mod p, k 较小时 O(k); 要求 x < p (常用范围)
    // 若 x ≥ p 需用 Lucas (见 组合数和预处理模板)。本函数供 powSum 使用。
    ll combSmall(ll x, int k) const {
        if (k < 0 || x < k) return 0;
        ll num = 1, den = 1;
        for (int i = 0; i < k; i++) {
            num = num * ((x - i) % mod) % mod;
            den = den * (i + 1) % mod;
        }
        return num * qpow(den, mod - 2) % mod;
    }

    // 贝尔数 B(k) = Σ_{j=0..k} S(k,j)
    ll bell(int k) const {
        ll r = 0;
        for (int j = 0; j <= k; j++) r = (r + s2[k][j]) % mod;
        return r;
    }

    // Σ_{i=1..x} i^m  (m ≤ n, x 任意 < mod), 用第二类斯特林:
    //   i^m = Σ_{k=0..m} S(m,k)·k!·C(i,k), 而 Σ_{i=0..x} C(i,k) = C(x+1,k+1)
    ll powSum(ll m, ll x) const {
        if (m > n) m = n; // 越界保护
        ll res = 0;
        for (int k = 0; k <= m; k++) {
            ll term = s2[m][k] * fac[k] % mod * combSmall(x + 1, k + 1) % mod;
            res = (res + term) % mod;
        }
        return res;
    }
};

// ============================================================================
// 使用示例:
//   Stirling st(20);
//   st.s2[10][3];          // 10 个元素分成 3 个非空集合
//   st.s1[10][3];          // 10 个元素排成 3 个环
//   st.bell(10);           // 贝尔数
//   st.powSum(5, 100);     // Σ_{i=1..100} i^5 mod
// ============================================================================
