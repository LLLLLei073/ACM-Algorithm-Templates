#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * Raney 引理 (Raney's Lemma) — 循环移位与正前缀和
 *
 * 引理: 设 a_1..a_n 为整数，每个 a_i ≤ 1，且总和 Σa_i = 1。
 *       则存在【唯一】一个循环移位，使得所有前缀和 > 0。
 * 推广: 若每个 a_i ≤ 1 且总和 = k ≥ 1，则恰好有 k 个循环移位使所有前缀和 > 0。
 *
 * 同算法多用途:
 *   1) 找"唯一好移位"  —— 正前缀和构造 / 判定 (posShift);
 *   2) 加油站问题       —— 环形数组总和非负时找起点, 沿环走前缀和恒 ≥ 0 (nonNegShift);
 *   3) 计数             —— Bertrand 投票定理 (ballot), 是卡特兰数的推广来源。
 *
 * 用途示例:
 *   - 括号序列 / 卡特兰数: p = q+1 时 Ballot(q+1,q) = Catalan(q);
 *   - 判定一个循环排列是否"可行" (前缀约束类构造题)。
 * 前提条件：
 *   - posShift 唯一正前缀和移位：每项 ≤1 且总和 =1（否则可能有多个/无好移位）；
 *   - nonNegShift（加油站）：要求总和 ≥0；
 *   - ballot：要求 p>q，且模数为质数（用费马逆元）。
*/

// ============================================================================
// 1. 正前缀和循环移位 —— 使旋转后所有前缀和 > 0 (严格)
//    适用: 总和 ≥ 1。当"每项 ≤ 1 且总和 = 1"时，由 Raney 引理该起点唯一。
//    原理: 前缀和 P_0=0, P_i=Σa_0..a_{i-1}; 从"最后一个最小前缀"处开始。
//          非环绕前缀 P_j-P_s ≥ 1 (s 是最后最小值 → P_j > P_s, 整数),
//          环绕前缀 P_j+P_n-P_s ≥ 1 (P_n = 总和 ≥ 1)。
// ============================================================================
int posShift(const vector<int>& a) {
    int n = (int)a.size();
    long long cur = 0, mn = LLONG_MAX;
    int s = 0;
    for (int i = 0; i < n; i++) {
        if (cur <= mn) { mn = cur; s = i; } // 记录最后一次出现的最小前缀
        cur += a[i];
    }
    return s % n; // 从 s 开始的循环移位 (0-indexed)
}

// 方便函数: 返回旋转后的新序列
vector<int> rotated(const vector<int>& a, int s) {
    int n = (int)a.size();
    vector<int> res(n);
    for (int i = 0; i < n; i++) res[i] = a[(s + i) % n];
    return res;
}

// ============================================================================
// 2. 加油站问题 —— 使旋转后所有前缀和 ≥ 0 (非负)
//    适用: 总和 ≥ 0。从"最小前缀之后"开始。
// ============================================================================
int nonNegShift(const vector<int>& a) {
    int n = (int)a.size();
    long long cur = 0, mn = 0; // P_0 = 0
    int s = 0;
    for (int i = 0; i < n; i++) {
        cur += a[i];
        if (cur < mn) { mn = cur; s = i + 1; } // 起点在最小前缀之后
    }
    return s % n;
}

// ============================================================================
// 3. 计数应用 —— Bertrand 投票定理 (Ballot Theorem)
//    含 p 个 1、q 个 0 的序列 (p > q)，满足每个前缀中 1 的个数 > 0 的个数
//    (等价于: p 个 +1、q 个 -1，所有前缀和 > 0 的排列数):
//
//        Ballot(p,q) = (p-q)/(p+q) * C(p+q, q)
//
//    特例: p = q+1 (总和 = 1) 时, Ballot(q+1, q) = Catalan(q)。
//    证明思路即 Raney 引理: 每个"和为1且每项≤1"的序列恰有 1 个好移位。
//    注: 大范围 n 可用 数学/组合数和预处理模板.cpp 的 Precompute 提速 (O(1) 查 C)。
// ============================================================================

// 快速幂 (a^b % mod)
ll qpow(ll a, ll b, ll mod) {
    ll res = 1; a %= mod;
    while (b) {
        if (b & 1) res = res * a % mod;
        a = a * a % mod;
        b >>= 1;
    }
    return res;
}

// 单次组合数 C(n,k) % mod，O(k log mod)，mod 为质数时用费马小定理求逆元
ll combSingle(ll n, ll k, ll mod) {
    if (k < 0 || k > n) return 0;
    k = min(k, n - k);
    ll num = 1, den = 1;
    for (ll i = 0; i < k; i++) {
        num = num * ((n - i) % mod) % mod;
        den = den * ((i + 1) % mod) % mod;
    }
    return num * qpow(den, mod - 2, mod) % mod;
}

// Ballot(p,q) mod MOD: p 个 1、q 个 0 (p>q)，所有前缀中 1 多于 0 的排列数
ll ballot(ll p, ll q, ll mod) {
    ll c = combSingle(p + q, q, mod);
    ll frac = (p - q) % mod * qpow((p + q) % mod, mod - 2, mod) % mod;
    return frac * c % mod;
}

// ============================================================================
// 使用示例:
//   vector<int> a = {-1, 1, 1};                 // 每项 ≤ 1, 总和 = 1
//   int s = posShift(a);                        // s = 1
//   // 旋转后 [1, 1, -1] → 前缀和 1, 2, 1 全 > 0 (由 Raney 引理唯一)
//
//   vector<int> b = {-3, 2, 2, 2};              // 总和 ≥ 0, 加油站问题
//   int g = nonNegShift(b);                     // 从 g 开始走前缀和恒 ≥ 0
//
//   ll ans = ballot(4, 2, MOD);                 // 6 个排列中含 4 个 1 且前缀 1 多于 0 的个数
// ============================================================================
