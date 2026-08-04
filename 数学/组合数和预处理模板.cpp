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

vector<ll> combFac, combInv, combFinv;
int combN, combMod;

void combInit(int _n, int _mod) {
    combN = _n;
    combMod = _mod;
    combFac.resize(combN + 1);
    combInv.resize(combN + 1);
    combFinv.resize(combN + 1);

    combFac[0] = combFac[1] = 1;
    combInv[1] = 1;
    combFinv[0] = combFinv[1] = 1;

    for (int i = 2; i <= combN; i++) {
        combFac[i]  = combFac[i - 1] * i % combMod;
        combInv[i]  = (combMod - combMod / i) * combInv[combMod % i] % combMod;
        combFinv[i] = combFinv[i - 1] * combInv[i] % combMod;
    }
}

ll combC(int n, int k) {
    if (k < 0 || k > n) return 0;
    return combFac[n] * combFinv[k] % combMod * combFinv[n - k] % combMod;
}

ll combA(int n, int k) {
    if (k < 0 || k > n) return 0;
    return combFac[n] * combFinv[n - k] % combMod;
}

ll combCatalan(int n) {
    return combC(2 * n, n) * combInv[n + 1] % combMod;
}

ll combMultinomial(int n, const vector<int>& cnt) {
    ll res = combFac[n];
    for (int c : cnt)
        res = res * combFinv[c] % combMod;
    return res;
}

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
 * 组合数 - 单次查询 O(k) (不需要预处理阶乘)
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
 * 组合数 - Lucas 定理 (模数较小且为质数时使用)
 * C(n, k) % p = C(n/p, k/p) * C(n%p, k%p) % p
 * 调用前需 combInit(p, p) 预处理
 */
ll lucas(ll n, ll k, int p) {
    if (k < 0 || k > n) return 0;
    if (k == 0 || k == n) return 1;
    return combC(n % p, k % p) * lucas(n / p, k / p, p) % p;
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
// 算法：组合DP - dp[pos][i][j][k][flag] (状态压缩, n≤100 较小, 用组合数预处理)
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
    combInit(n * 2, MOD);
    ll ans = 0;
    for (int k = max(a, b); 2 * k <= n; k++) {
        if (a + b > k) continue;
        ll ways = combC(n, 2 * k);
        ll pairWays = combCatalan(k) * combFac[k] % MOD;
        ll choose = combC(k, a) * combC(k - a, b) % MOD;
        ans = (ans + ways * pairWays % MOD * choose % MOD) % MOD;
    }
    return ans;
}
