#include <bits/stdc++.h>
using namespace std;
typedef long long ll;
typedef __int128 i128;

/**
 * Stern-Brocot 树 — 区间内"分子最小"分数（杭电多校5 B 题 希望灯塔）
 *
 * 问题：给定两个既约正分数 lo = a/b < hi = c/d，求严格位于 (a/b, c/d) 内、
 *       分子最小的分数 (p, q)。（若同分子多个，取任意合法分母即可。）
 *
 * 原理：Stern-Brocot 树中任意两个分数节点的最近公共祖先(LCA)的分子，
 *       恰为夹在二者之间所有分数里最小的分子。沿树从 0/1 与 1/0 出发，
 *       用"中项 + 连分数跳跃"在 O(log) 次内逼近到该 LCA。
 *
 * 前提条件：
 *   - lo < hi，且均为正既约分数；
 *   - 各数可到 1e9，内部用 __int128 防溢出；
 *   - 区间 (a/b, c/d) 必须非空（a/b < c/d）。
 * 复杂度：O(log(分子分母))。
 *
 * 注：本文件给出的是通用"最小分子分数"求解；原题还有等价的
 *     魔改扩展欧几里得 / 连分数解法，此处实现 Stern-Brocot 版本。
 */

// 返回 (p, q)：位于 (a/b, c/d) 内分子最小的分数（既约保证）
pair<ll, ll> minNumeratorFraction(ll a, ll b, ll c, ll d) {
    assert((i128)a * d < (i128)b * c); // 需 a/b < c/d
    i128 lx = 0, ly = 1;   // 当前下界 lo = lx/ly
    i128 hx = 1, hy = 0;   // 当前上界 hi = hx/hy
    while (true) {
        i128 mx = lx + hx, my = ly + hy; // 中项
        bool below = (i128)a * my < (i128)b * mx; // a/b < m
        bool above = (i128)mx * d < (i128)c * my; // m < c/d
        if (below && above) return {(ll)mx, (ll)my}; // m 即 LCA / 最小分子分数
        if (!below) {
            // m <= a/b，下界右移：lo += t*hi，t 取使 lo 仍 <= a/b 的最大值
            i128 num = (i128)a * ly - (i128)lx * b;
            i128 den = (i128)hx * b - (i128)a * hy;
            i128 t = num / den;
            if (t < 1) t = 1;
            lx += t * hx; ly += t * hy;
        } else {
            // m >= c/d，上界左移：hi += t*lo
            i128 num = (i128)hx * d - (i128)c * hy;
            i128 den = (i128)c * ly - (i128)lx * d;
            i128 t = num / den;
            if (t < 1) t = 1;
            hx += t * lx; hy += t * ly;
        }
    }
}

// ============================================================================
// 自测（暴力对照）：g++ -std=c++17 -D LOCAL_TEST 本文件
// ============================================================================
#ifdef LOCAL_TEST
ll bruteMinNumerator(ll a, ll b, ll c, ll d) {
    // 直接找最小分子 N：区间 (a/b, c/d) 内是否存在 N/D
    for (ll N = 1; N <= 2000; N++) {
        // 需要整数 D: a/b < N/D < c/d  <=>  D < N*b/a 且 D > N*d/c
        // 用整数判断：a*D < N*b 且 N*d < c*D
        for (ll D = 1; D <= 2000; D++) {
            if ((i128)a * D < (i128)N * b && (i128)N * d < (i128)c * D)
                return N;
        }
    }
    return -1;
}
int main() {
    srand(123);
    for (int t = 0; t < 20000; t++) {
        ll a = rand() % 10, b = rand() % 10 + 1;
        ll c = rand() % 10, d = rand() % 10 + 1;
        // 需要 a/b < c/d 且区间内分子 <= 2000 存在
        if (!((i128)a * d < (i128)b * c)) continue;
        ll bf = bruteMinNumerator(a, b, c, d);
        if (bf == -1) continue;
        auto [p, q] = minNumeratorFraction(a, b, c, d);
        // 检查 p 在区间内且 p == bf
        if (p != bf) {
            printf("FAIL a=%lld b=%lld c=%lld d=%lld got_p=%lld got_q=%lld bf=%lld\n", a, b, c, d, p, q, bf);
            return 1;
        }
        // 检查 p/q 确实在区间内
        if (!((i128)a * q < (i128)b * p && (i128)p * d < (i128)c * q)) {
            printf("NOT IN RANGE a=%lld b=%lld c=%lld d=%lld p=%lld q=%lld\n", a, b, c, d, p, q);
            return 1;
        }
    }
    printf("Stern-Brocot minNumeratorFraction == brute (20000 random): OK\n");
    return 0;
}
#endif
