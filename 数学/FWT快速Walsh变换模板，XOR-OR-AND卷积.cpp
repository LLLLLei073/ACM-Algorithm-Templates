#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * XOR-FWT（快速 Walsh 变换）- 异或卷积
 *
 * 用途（牛客多校7 F 题 Ghost 入侵协议 等）：异或卷积 c_k = Σ_{i⊕j=k} a_i·b_j，
 *   以及判断某向量是否在异或张成空间中（通过 FWT 后的零位判定）。
 *
 * 前提条件：
 *   - 变换长度 n 必须为 2 的幂；
 *   - 模数 MOD 为任意质数（不要求 NTT 友好）；
 *   - 元素取值 [0, MOD)。
 * 复杂度：O(n log n)。
 */

const int MOD = 998244353;

ll qpow(ll a, ll b) {
    ll r = 1; a %= MOD;
    while (b) { if (b & 1) r = r * a % MOD; a = a * a % MOD; b >>= 1; }
    return r;
}

// XOR-FWT 原地变换；invert=true 时做逆变换
void fwtXor(vector<int>& a, bool invert) {
    int n = a.size();
    for (int len = 2; len <= n; len <<= 1) {
        int half = len >> 1;
        for (int i = 0; i < n; i += len) {
            for (int j = 0; j < half; j++) {
                int u = a[i + j], v = a[i + j + half];
                a[i + j] = (u + v) % MOD;
                a[i + j + half] = (u - v + MOD) % MOD;
            }
        }
    }
    if (invert) {
        ll inv = qpow(n, MOD - 2);
        for (int& x : a) x = x * inv % MOD;
    }
}

// 异或卷积 c[k] = Σ_{i⊕j=k} a[i]*b[j]
vector<int> xorConvolution(vector<int> a, vector<int> b) {
    int n = 1;
    while (n < (int)max(a.size(), b.size())) n <<= 1;
    a.resize(n); b.resize(n);
    fwtXor(a, false);
    fwtXor(b, false);
    for (int i = 0; i < n; i++) a[i] = (ll)a[i] * b[i] % MOD;
    fwtXor(a, true);
    return a;
}

// OR-FWT（顺带提供或卷积）
void fwtOr(vector<int>& a, bool invert) {
    int n = a.size();
    for (int len = 2; len <= n; len <<= 1) {
        int half = len >> 1;
        for (int i = 0; i < n; i += len)
            for (int j = 0; j < half; j++) {
                if (!invert) a[i + j + half] = (a[i + j + half] + a[i + j]) % MOD;
                else a[i + j + half] = (a[i + j + half] - a[i + j] + MOD) % MOD;
            }
    }
}

// AND-FWT（顺带提供与卷积）
void fwtAnd(vector<int>& a, bool invert) {
    int n = a.size();
    for (int len = 2; len <= n; len <<= 1) {
        int half = len >> 1;
        for (int i = 0; i < n; i += len)
            for (int j = 0; j < half; j++) {
                if (!invert) a[i + j] = (a[i + j] + a[i + j + half]) % MOD;
                else a[i + j] = (a[i + j] - a[i + j + half] + MOD) % MOD;
            }
    }
}
