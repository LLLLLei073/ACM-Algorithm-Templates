#include <bits/stdc++.h>
using namespace std;
typedef long long ll;
typedef unsigned long long ull;
typedef __int128 i128;

/**
 * Pollard-Rho 大整数质因数分解
 *
 * 用途（牛客多校7 B 题 Simple Math 5 等）：分解 1e18 以内的大整数。
 * 配合 Miller-Rabin 素性测试（见 数学/Miller-Rabin 模板）使用。
 *
 * 前提条件：
 *   - 输入 n ≥ 2，不超过 unsigned long long 范围；
 *   - 使用 __int128 做模乘防溢出；
 *   - 对小素数先试除，再对剩余部分跑 Pollard-Rho。
 * 复杂度：期望 O(n^{1/4}) 每个因子。
 */

// 快速幂（__int128）
i128 pow128(i128 a, i128 b, i128 mod) {
    i128 r = 1; a %= mod;
    while (b) { if (b & 1) r = r * a % mod; a = a * a % mod; b >>= 1; }
    return r;
}

// Miller-Rabin 确定性判定（n < 2^64）
bool isPrime(ull n) {
    if (n <= 1) return false;
    if (n <= 3) return true;
    if (n % 2 == 0) return false;
    ull d = n - 1;
    int r = 0;
    while (d % 2 == 0) { d /= 2; r++; }
    for (ull a : {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31}) {
        if (a >= n) continue;
        i128 x = pow128(a, d, n);
        if (x == 1 || x == n - 1) continue;
        bool composite = true;
        for (int i = 0; i < r - 1; i++) {
            x = x * x % n;
            if (x == n - 1) { composite = false; break; }
        }
        if (composite) return false;
    }
    return true;
}

// Pollard-Rho 找一个非平凡因子
ull pollardRho(ull n) {
    if (n % 2 == 0) return 2;
    mt19937_64 rng(chrono::steady_clock::now().time_since_epoch().count());
    while (true) {
        ull c = rng() % (n - 1) + 1;
        ull x = rng() % n, y = x;
        ull d = 1;
        auto f = [&](ull x) -> ull { return ((__int128)x * x + c) % n; };
        for (int step = 1; ; step <<= 1) {
            x = y;
            for (int i = 0; i < step; i++) y = f(y);
            ull prod = 1;
            for (int i = 0; i < step; i++) {
                ull diff = (y > x) ? y - x : x - y;
                if (diff == 0) break;
                prod = (__int128)prod * diff % n;
                if (i % 128 == 127) {
                    d = __gcd(prod, n);
                    if (d > 1) return d;
                }
                y = f(y);
            }
            d = __gcd(prod, n);
            if (d > 1) return d;
        }
    }
}

// 分解 n，返回所有质因子（含重复），升序
vector<ull> factorize(ull n) {
    vector<ull> res;
    // 试除小素数
    for (ull p = 2; p * p <= n && p < 1000000; p++) {
        while (n % p == 0) { res.push_back(p); n /= p; }
    }
    if (n == 1) { sort(res.begin(), res.end()); return res; }
    // 对剩余大数递归分解
    auto rec = [&](auto& self, ull m) -> void {
        if (m == 1) return;
        if (isPrime(m)) { res.push_back(m); return; }
        ull d = pollardRho(m);
        self(self, d);
        self(self, m / d);
    };
    rec(rec, n);
    sort(res.begin(), res.end());
    return res;
}
