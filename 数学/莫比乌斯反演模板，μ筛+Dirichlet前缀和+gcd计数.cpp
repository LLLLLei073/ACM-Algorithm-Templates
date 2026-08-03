#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * 莫比乌斯反演 — μ 函数 + Dirichlet 前缀/后缀和 + gcd 计数
 *
 * 核心: [gcd = 1] = Σ_{d | gcd} μ(d), 把"gcd 条件"转成"整除条件"后批量求和。
 *
 * 同算法多用途:
 *   1) gcd 计数: coprimePairs(n,m) = Σ_{i≤n,j≤m} [gcd(i,j)=1] (整除分块 O(√n));
 *   2) Dirichlet 前缀和 (因子和) / 后缀和 (倍数和), O(n log log n);
 *   3) 结合 dsu on tree / 虚树做树上莫比乌斯统计 (H2-shu论、N5-F);
 *   4) 一般积性函数 (μ/φ/σ) 均可线性筛预处理。
 * 前提条件：
 *   - 数组规模 O(n)，注意内存；
 *   - 核心式 [gcd(i,j)=1]=Σ_{d|gcd} μ(d)；
 *   - 整除分块需要 μ 的前缀和数组；
 *   - 因子和/倍数和是原位累加，注意用 ll 防溢出。
*/

// 线性筛求 μ[1..n]
vector<int> mobiusSieve(int n) {
    vector<int> mu(n + 1), primes;
    vector<bool> isComp(n + 1, false);
    mu[1] = 1;
    for (int i = 2; i <= n; i++) {
        if (!isComp[i]) { primes.push_back(i); mu[i] = -1; }
        for (int p : primes) {
            if (1LL * i * p > n) break;
            isComp[i * p] = true;
            if (i % p == 0) { mu[i * p] = 0; break; } // 含平方因子
            mu[i * p] = -mu[i];
        }
    }
    return mu;
}

// n 以内质数表 (供 Dirichlet 前缀/后缀和使用)
vector<int> primesUpTo(int n) {
    vector<bool> isComp(n + 1, false);
    vector<int> primes;
    for (int i = 2; i <= n; i++) {
        if (!isComp[i]) primes.push_back(i);
        for (int p : primes) {
            if (1LL * i * p > n) break;
            isComp[i * p] = true;
            if (i % p == 0) break;
        }
    }
    return primes;
}

// Dirichlet 前缀和 (因子和): g[n] = Σ_{d|n} f[d]。原地修改 f。
// 对每个质数 p, 从小到大 i: f[i*p] += f[i]。
void divisorPrefix(vector<ll>& f, const vector<int>& primes) {
    int n = (int)f.size() - 1;
    for (int p : primes)
        for (int i = 1; 1LL * i * p <= n; i++)
            f[i * p] += f[i];
}

// Dirichlet 后缀和 (倍数和): g[n] = Σ_{n|d, d≤N} f[d]。原地修改 f。
// 对每个质数 p, 从大到小 i: f[i] += f[i*p]。
void multipleSuffix(vector<ll>& f, const vector<int>& primes) {
    int n = (int)f.size() - 1;
    for (int p : primes)
        for (int i = n / p; i >= 1; i--)
            f[i] += f[i * p];
}

// Σ_{i=1..n} Σ_{j=1..m} [gcd(i,j)=1] = Σ_{d} μ(d) floor(n/d) floor(m/d)
// 整除分块 O(√min(n,m))。prefMu 为 μ 的前缀和。
ll coprimePairs(ll n, ll m, const vector<int>& prefMu) {
    if (n > m) swap(n, m);
    ll res = 0;
    for (ll l = 1, r; l <= n; l = r + 1) {
        ll qn = n / l, qm = m / l;
        r = min(n / qn, m / qm);
        res += (prefMu[r] - prefMu[l - 1]) * qn * qm;
    }
    return res;
}

// ============================================================================
// 使用示例:
//   int N = 100000;
//   vector<int> mu = mobiusSieve(N);
//   vector<int> prefMu(N + 1);
//   for (int i = 1; i <= N; i++) prefMu[i] = prefMu[i-1] + mu[i];
//   ll c = coprimePairs(10, 10, prefMu);   // [gcd=1] 的对数
//
//   vector<ll> f(N + 1, 1);               // 如 f[d] = floor(N/d)
//   vector<int> pr = primesUpTo(N);
//   multipleSuffix(f, pr);                // f[n] = Σ_{n|d} floor(N/d)
// ============================================================================
