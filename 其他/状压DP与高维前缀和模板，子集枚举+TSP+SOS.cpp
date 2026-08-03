#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * 状压 DP 与高维前缀和（SOS DP）模板
 * ------------------------------------------------
 * 要点:
 *   1) 状压 DP: 用整数 mask 表示集合, dp[mask][...] 通过"枚举子集/添加元素"转移。
 *     枚举 mask 的非空真子集: for (int sub = mask; sub; sub = (sub - 1) & mask)。
 *   2) TSP（旅行商 / Hamilton 回路）: dp[mask][i] = 从起点出发, 恰好经过 mask 中的点、
 *     且最后停在 i 的最短路。
 *   3) SOS DP（高维前缀和 / 子集卷积前缀和）: 逐位累加, 用于"对每个集合求其所有
 *     子集/超集贡献之和"的计数优化。
 * 复杂度:
 *   - TSP: O(n^2 * 2^n)
 *   - SOS: O(nbits * 2^nbits)
 * 用途（同算法多用途）:
 *   - 状压: 哈密顿回路/路径、集合划分、带点集/子集条件的 DP、独立集/覆盖计数;
 *   - SOS: 容斥后按子集统计、N4-C（重排测试点）等"对每个 mask 统计其所有子集/超集
 *     贡献"的计数场景（直接枚举子集是 O(3^n), SOS 压到 O(n * 2^n)）。
 * 前提条件：
 *   - n 通常 ≤20（2^n 的状态数与内存）；
 *   - SOS 高维前缀和循环顺序：先枚举位、再枚举 mask（子集和/超集和方向不同）；
 *   - TSP 需 n≤20。
*/

// =====================================================================
// 1. TSP / 最短 Hamilton 回路（n <= 20 左右, O(n^2 * 2^n)）
//    dp[mask][i]: 从 0 出发, 走遍 mask 中所有点且最后停在 i 的最短路
//    答案: min_i dp[full-1][i] + g[i][0]（回到起点构成回路）
// =====================================================================
ll tsp(int n, const vector<vector<ll>>& g) {
    int full = 1 << n;
    const ll INF = (1LL << 60);
    vector<vector<ll>> dp(full, vector<ll>(n, INF));
    dp[1][0] = 0;                          // 起点 0, 集合 {0}
    for (int mask = 1; mask < full; mask++) {
        if (!(mask & 1)) continue;         // 必须经过起点 0（可选优化）
        for (int i = 0; i < n; i++) {
            if (!(mask & (1 << i)) || dp[mask][i] == INF) continue;
            for (int j = 0; j < n; j++) {
                if (mask & (1 << j)) continue;               // j 未访问
                dp[mask | (1 << j)][j] =
                    min(dp[mask | (1 << j)][j], dp[mask][i] + g[i][j]);
            }
        }
    }
    ll ans = INF;
    for (int i = 1; i < n; i++)
        ans = min(ans, dp[full - 1][i] + g[i][0]);  // 回到 0 成回路
    return ans;
    // 若只求 Hamilton 路径（不用回起点）, 去掉 + g[i][0] 再取 min 即可。
}

// 子集枚举辅助（通常直接写在 for 里）:
//   for (int sub = mask; sub; sub = (sub - 1) & mask) { ... }   // mask 的非空真子集

// =====================================================================
// 2. SOS DP（高维前缀和）
//    子集和: f[mask] = Σ_{sub ⊆ mask} g[sub]   （g 为初始数组, 就地累加到 f）
//    超集和: f[mask] = Σ_{sup ⊇ mask} g[sup]
// =====================================================================
void sosSubset(vector<ll>& f, int nbits) {
    // 子集和: 若 mask 含第 b 位, 则 f[mask] += f[mask 去掉第 b 位]
    for (int b = 0; b < nbits; b++)
        for (int mask = 0; mask < (1 << nbits); mask++)
            if (mask & (1 << b))
                f[mask] += f[mask ^ (1 << b)];
}

void sosSuperset(vector<ll>& f, int nbits) {
    // 超集和: 与子集和相反, 若 mask 不含第 b 位, 则 f[mask] += f[mask 加上第 b 位]
    for (int b = 0; b < nbits; b++)
        for (int mask = 0; mask < (1 << nbits); mask++)
            if (!(mask & (1 << b)))
                f[mask] += f[mask | (1 << b)];
}

// =====================================================================
// 应用注释: N4-C（重排测试点）一类计数问题
//   若需求"对每个 mask 统计其所有子集/超集的贡献", 直接枚举子集是 O(3^n),
//   SOS 将其压到 O(n * 2^n)。例如:
//     - 子集条件求和、带容斥的集合计数;
//     - 图论中"对每个点集求连通子图数"可先做子集和再配合其它 DP 递推;
//     - 集合覆盖/背包式的"选若干元素"计数, 若约束只在子集关系上, 用 SOS 统一前缀和。
// =====================================================================
