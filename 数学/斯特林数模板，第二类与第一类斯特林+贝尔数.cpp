#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * 斯特林数 - 第二类 / 第一类 + 贝尔数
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

int stirlingN;
ll stirlingMod;
vector<vector<ll>> stirlingS2, stirlingS1;
vector<ll> stirlingFac, stirlingInvfac;

ll stirlingQpow(ll a, ll b) {
    ll r = 1; a %= stirlingMod;
    while (b) { if (b & 1) r = r * a % stirlingMod; a = a * a % stirlingMod; b >>= 1; }
    return r;
}

void stirlingInit(int _n, ll _mod) {
    stirlingN = _n;
    stirlingMod = _mod;
    stirlingFac.assign(stirlingN + 2, 1);
    for (int i = 1; i <= stirlingN + 1; i++) stirlingFac[i] = stirlingFac[i - 1] * i % stirlingMod;
    stirlingInvfac.assign(stirlingN + 2, 1);
    stirlingInvfac[stirlingN + 1] = stirlingQpow(stirlingFac[stirlingN + 1], stirlingMod - 2);
    for (int i = stirlingN; i >= 0; i--) stirlingInvfac[i] = stirlingInvfac[i + 1] * (i + 1) % stirlingMod;

    stirlingS2.assign(stirlingN + 1, vector<ll>(stirlingN + 1, 0));
    stirlingS1.assign(stirlingN + 1, vector<ll>(stirlingN + 1, 0));
    stirlingS2[0][0] = 1;
    stirlingS1[0][0] = 1;
    for (int i = 1; i <= stirlingN; i++) {
        for (int k = 1; k <= i; k++) {
            stirlingS2[i][k] = (stirlingS2[i - 1][k - 1] + (ll)k * stirlingS2[i - 1][k]) % stirlingMod;
            stirlingS1[i][k] = (stirlingS1[i - 1][k - 1] + (ll)(i - 1) * stirlingS1[i - 1][k]) % stirlingMod;
        }
    }
}

ll stirlingC(int x, int k) {
    if (k < 0 || k > x || x > stirlingN + 1) return 0;
    return stirlingFac[x] * stirlingInvfac[k] % stirlingMod * stirlingInvfac[x - k] % stirlingMod;
}

ll stirlingCombSmall(ll x, int k) {
    if (k < 0 || x < k) return 0;
    ll num = 1, den = 1;
    for (int i = 0; i < k; i++) {
        num = num * ((x - i) % stirlingMod) % stirlingMod;
        den = den * (i + 1) % stirlingMod;
    }
    return num * stirlingQpow(den, stirlingMod - 2) % stirlingMod;
}

ll stirlingBell(int k) {
    ll r = 0;
    for (int j = 0; j <= k; j++) r = (r + stirlingS2[k][j]) % stirlingMod;
    return r;
}

ll stirlingPowSum(ll m, ll x) {
    if (m > stirlingN) m = stirlingN;
    ll res = 0;
    for (int k = 0; k <= m; k++) {
        ll term = stirlingS2[m][k] * stirlingFac[k] % stirlingMod * stirlingCombSmall(x + 1, k + 1) % stirlingMod;
        res = (res + term) % stirlingMod;
    }
    return res;
}

// ============================================================================
// 使用示例:
//   stirlingInit(20);
//   stirlingS2[10][3];          // 10 个元素分成 3 个非空集合
//   stirlingS1[10][3];          // 10 个元素排成 3 个环
//   stirlingBell(10);           // 贝尔数
//   stirlingPowSum(5, 100);     // Σ_{i=1..100} i^5 mod
// ============================================================================
