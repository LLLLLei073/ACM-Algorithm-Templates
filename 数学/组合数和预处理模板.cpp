#include <bits/stdc++.h>
using namespace std;
typedef long long ll;
const int MOD = 1e9 + 7;

/**
 * 组合数预处理模板
 * O(N) 预处理 fac[i], inv[i], finv[i]，O(1) 查询组合数/排列数/卡特兰数
 * 适用于模数为质数 (常用 MOD = 1e9+7 或 998244353)
 *
 * 核心公式:
 *   fac[n]  = fac[n-1] * n % MOD
 *   inv[1]  = 1, inv[i] = (MOD - MOD/i) * inv[MOD%i] % MOD  (线性递推)
 *   finv[n] = finv[n-1] * inv[n] % MOD
 *   C(n,k)  = fac[n] * finv[k] % MOD * finv[n-k] % MOD       (组合数)
 *   A(n,k)  = fac[n] * finv[n-k] % MOD                       (排列数)
 *   Cat(n)  = C(2n, n) / (n+1) = C(2n, n) * inv[n+1] % MOD   (卡特兰数)
 *   多重集排列 = n! / (c1! * c2! * ...)                       (multinomial)
 *
 * 同算法多用途:
 *   - 逆元 3 种求法 (费马/扩展欧几里得/线性递推) 详见 数论合集;
 *   - 卡特兰数用于括号/栈/嵌套区间计数。
 * 前提条件：
 *   - 模数必须为质数（线性逆元/费马）；
 *   - C(n,k) 要求 n < mod；大 n 小 mod 时用 Lucas；
 *   - Precompute 数组大小为 n+1，查询下标需 ≤ n；
 *   - 乘法注意 (mod-1)² 用 ll 防溢出。
*/

struct Precompute {
    vector<ll> fac, inv, finv;
    int n, mod;

    Precompute(int _n, int _mod = MOD) : n(_n), mod(_mod) {
        fac.resize(n + 1);
        inv.resize(n + 1);
        finv.resize(n + 1);

        fac[0] = fac[1] = 1;
        inv[1] = 1;
        finv[0] = finv[1] = 1;

        for (int i = 2; i <= n; i++) {
            fac[i]  = fac[i - 1] * i % mod;
            inv[i]  = (mod - mod / i) * inv[mod % i] % mod;
            finv[i] = finv[i - 1] * inv[i] % mod;
        }
    }

    // 组合数 C(n, k)
    ll C(int n, int k) {
        if (k < 0 || k > n) return 0;
        return fac[n] * finv[k] % mod * finv[n - k] % mod;
    }

    // 排列数 A(n, k)
    ll A(int n, int k) {
        if (k < 0 || k > n) return 0;
        return fac[n] * finv[n - k] % mod;
    }

    // 卡特兰数 Cat(n) = C(2n,n) / (n+1)
    ll catalan(int n) {
        return C(2 * n, n) * inv[n + 1] % mod;
    }

    // 多重集排列: n! / (c1! * c2! * ...)
    ll multinomial(int n, const vector<int>& cnt) {
        ll res = fac[n];
        for (int c : cnt)
            res = res * finv[c] % mod;
        return res;
    }
};

/**
 * 快速幂
 */
ll qpow(ll a, ll b, ll mod) {
    ll res = 1; a %= mod;
    while (b) {
        if (b & 1) res = res * a % mod;
        a = a * a % mod;
        b >>= 1;
    }
    return res;
}

/**
 * 组合数 — 单次查询 O(k) (不需要预处理阶乘)
 * 每步用 qpow 求 i 的逆元 (费马小定理, 模数需为质数)
 */
ll C_single(int n, int k, int mod = MOD) {
    if (k < 0 || k > n) return 0;
    if (k > n - k) k = n - k;
    ll res = 1;
    for (int i = 1; i <= k; i++) {
        res = res * (n - k + i) % mod;
        res = res * qpow(i, mod - 2, mod) % mod;
    }
    return res;
}

/**
 * 组合数 — Lucas 定理 (模数较小且为质数时使用)
 * C(n, k) % p = C(n/p, k/p) * C(n%p, k%p) % p
 * C 为对 0..p 预处理的 Precompute 对象: Precompute C(p);
 */
ll lucas(ll n, ll k, int p, Precompute& C) {
    if (k < 0 || k > n) return 0;
    if (k == 0 || k == n) return 1;
    return C.C(n % p, k % p) * lucas(n / p, k / p, p, C) % p;
}

/**
 * 费马小定理求单个逆元: a^(p-2) ≡ a^{-1} (mod p), p 为质数
 */
ll invSingle(ll a, ll mod = MOD) {
    return qpow(a, mod - 2, mod);
}

/**
 * 扩展欧几里得求单个逆元 (a 与 mod 互质即可，不要求 mod 为质数)
 */
ll invExgcd(ll a, ll mod) {
    ll x, y;
    function<ll(ll, ll, ll&, ll&)> exgcd =
        [&](ll a, ll b, ll& x, ll& y) -> ll {
            if (!b) { x = 1; y = 0; return a; }
            ll d = exgcd(b, a % b, y, x);
            y -= a / b * x;
            return d;
        };
    exgcd(a, mod, x, y);
    return (x % mod + mod) % mod;
}

// ============================================================================
// 应用示例: 26省赛D题 区间选择嵌套计数
// ============================================================================
// 题目：n ≤ 100，选若干不相交区间 [l,r] (1≤l<r≤n)，要求：
//       存在 a 个区间满足 l递增 且 r递减 (嵌套)
//       存在 b 个区间满足 l递增 且 r递增 (不交递增)
//       求合法方案数 mod 1e9+7
//
// 算法：组合DP — dp[pos][i][j][k][flag] (状态压缩, n≤100 较小, 用组合数预处理)
// 核心思路：
// - 每个端点最多被一个区间占用
// - 等价于匹配 2k 个位置成 k 个区间
// - 嵌套关系 = 匹配 (i,j) 满足 i<j 且对应端点位置交错
// - 用 DP + 组合数枚举
//
// 计数公式 (选 k = max(a,b) 到 n/2 个区间):
//   ways     = C(n, 2k)                      从 n 个位置选 2k 个端点
//   pairWays = catalan(k) * k!               2k 个端点配对成 k 个不相交区间
//   choose   = C(k, a) * C(k-a, b)           从中选 a 个嵌套 + b 个不交递增
//   合法要求: a + b ≤ k
// ----------------------------------------------------------------------------
ll solveD(int n, int a, int b) {
    Precompute comb(n * 2);
    ll ans = 0;
    for (int k = max(a, b); 2 * k <= n; k++) {
        if (a + b > k) continue;
        ll ways = comb.C(n, 2 * k);
        ll pairWays = comb.catalan(k) * comb.fac[k] % MOD;
        ll choose = comb.C(k, a) * comb.C(k - a, b) % MOD;
        ans = (ans + ways * pairWays % MOD * choose % MOD) % MOD;
    }
    return ans;
}
