#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * ***26省赛第F题 - 前缀和不可被r整除的最小修改代价***
 * 题目：给定序列a_i (0 ≤ a_i < r)，每个位置有修改代价c_i。
 *       可付费将任意a_i改为任意值(模r意义下)。
 *       求最小代价使得所有前缀和 s_i mod r ≠ 0。
 *
 * 算法：DP + 同余状态（本文件给出正确但为 O(n·r) 的版本）
 *   dp[i][res] = 处理前 i 个位置、第 i 个前缀和 mod r = res 的最小代价。
 *   要求每个前缀和都 ≠ 0，故 dp[i][0] 恒为 INF。
 *   转移（对第 i 个元素 a_{i-1}）：
 *     - 不改：nxt = (prev + a_i) % r，要求 nxt ≠ 0，代价 0；
 *     - 修改：可令前缀和变为任意 res ∈ [1, r)，代价 c_i。
 *   答案 = min_{res∈[1,r)} dp[n][res]。
 *
 * 注：r 可达 1e9，O(n·r) 在大 r 下不可行；原作者笔记中的"堆贪心"
 *     经对拍证实是错的（会低估代价），故此处以正确 DP 为准。
 *     大 r 的 O(n log n) 优化暂未完成（见文件底部思路）。复杂度 O(n·r) 时间 / O(r) 空间。
 * 前提条件：
 *   - 已改为正确 O(n·r) DP：r 很大（如 1e9）时不可行；
 *   - dp[i][0] 恒为 INF（前缀和不能为 0）；
 *   - 大 r 的 O(n log n) 优化尚未完成。
*/

ll minCostPrefixNotDivisible(const vector<int>& a, const vector<int>& c, int r) {
    int n = (int)a.size();
    const ll INF = (1LL << 60);
    vector<ll> dp(r, INF), ndp(r, INF);
    dp[0] = 0; // 起始前缀和为 0（本身不构成"禁止"，约束只针对位置 1..n）
    for (int i = 0; i < n; i++) {
        fill(ndp.begin(), ndp.end(), INF);
        for (int prev = 0; prev < r; prev++) {
            if (dp[prev] == INF) continue;
            // 不改 a_i
            int nxt = (prev + a[i]) % r;
            if (nxt != 0) ndp[nxt] = min(ndp[nxt], dp[prev]);
            // 修改 a_i -> 前缀和可取任意 [1, r)
            for (int res = 1; res < r; res++)
                ndp[res] = min(ndp[res], dp[prev] + c[i]);
        }
        dp.swap(ndp);
    }
    ll ans = INF;
    for (int res = 1; res < r; res++) ans = min(ans, dp[res]);
    return ans;
}

// ============================================================================
// 大 r 优化思路（未完成）：
//   修改位置 k 等价于给前缀和 S_k..S_n 同时加一个可自由选择的增量 δ。
//   目标是 min 选点代价，使每个前缀 S_i + (累计δ) ≠ 0。
//   可考虑"每个前缀被某个修改覆盖"的区间覆盖模型 / 贪心 + 可持久化堆，
//   但需处理"中间前缀被 δ 破坏"的约束，难度较高，暂以 O(n·r) DP 为准。
// ============================================================================
