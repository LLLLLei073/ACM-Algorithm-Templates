#include <bits/stdc++.h>
using namespace std;

/**
 * 经典DP模板合集
 * 包含：01背包、完全背包、多重背包、LCS、LIS、编辑距离
 * 前提条件：
 *   - 背包容量/价值用 int 或 ll（视数据范围）；
 *   - 01 背包**本身不要求输入有序**；需要排序时用 struct Stuff{ w, v } 保证 w/v 绑定不串位；
 *   - "恰好装满"用 -INF(NEG) 初始化且只从可达态转移；
 *   - 完全背包 j 正序、多重背包先二进制拆分再按 01 做；
 *   - LCS/编辑距离 O(nm)，n,m 需适中；LIS O(n log n)。
*/

// ==============================
// 0. 物品结构体: w=重量, v=价值
//    重量/价值成对存放, 排序时不会错位。需要按序处理时直接 sort(items) 即可。
//    注: 标准 01/完全/多重背包的 DP 本身不要求输入有序; 某些变体(如带依赖、
//        需按重量从小到大处理)才会用到排序, 用本结构体排序后 w 和 v 始终绑定。
// ==============================
struct Stuff {
    int w, v;                                 // 重量, 价值
    bool operator<(const Stuff& o) const { return w < o.w; } // 默认按重量升序
};

// ==============================
// 1. 01背包 (每件物品最多选一次)
// dp[j] = max(dp[j], dp[j - w] + v)
// ==============================
int knapsack01(const vector<Stuff>& items, int cap) {
    vector<int> dp(cap + 1, 0);
    for (auto& it : items)
        for (int j = cap; j >= it.w; j--)
            dp[j] = max(dp[j], dp[j - it.w] + it.v);
    return dp[cap];
}

// 01背包 - 恰好装满: dp[k] = 恰好装到重量 k 时的最大价值
// 初始化 dp[0]=0, dp[j>0]=NEG(不可达); 转移仅从可达状态更新(避免从不可达态累加)。
// 返回 dp 数组(下标 0..cap); 若 dp[k] < 0 表示无法恰好装满 k。
// 同算法多用途: 同样写法适用于完全/多重背包的"恰好装满"(把 j 循环方向改对即可);
// 若求"恰好装满的最小价值" 把 max 改 min 并把 NEG 换成 INF。
vector<long long> knapsack01Exact(const vector<Stuff>& items, int cap) {
    const long long NEG = -4e18;
    vector<long long> dp(cap + 1, NEG);
    dp[0] = 0;
    for (auto& it : items)
        for (int j = cap; j >= it.w; j--)
            if (dp[j - it.w] != NEG)
                dp[j] = max(dp[j], dp[j - it.w] + it.v);
    return dp;
}

// 01背包 - 恰好装满 cap 的最大价值; 装不满返回哨兵(负无穷)。
long long knapsack01ExactValue(const vector<Stuff>& items, int cap) {
    return knapsack01Exact(items, cap)[cap];
}

// ==============================
// 2. 完全背包 (每种物品无限次)
// 把01背包的 j 倒序变成正序即可
// ==============================
int knapsackComplete(const vector<Stuff>& items, int cap) {
    vector<int> dp(cap + 1, 0);
    for (auto& it : items)
        for (int j = it.w; j <= cap; j++)  // 注意：正序
            dp[j] = max(dp[j], dp[j - it.w] + it.v);
    return dp[cap];
}

// ==============================
// 3. 多重背包 (每种物品有 cnt[i] 个)
// 二进制拆分优化: O(n*C*log(sum))
// ==============================
int knapsackMultiple(const vector<Stuff>& items, const vector<int>& cnt, int cap) {
    vector<int> dp(cap + 1, 0);
    int n = items.size();
    vector<Stuff> bin; // 二进制拆分后的 01 物品
    for (int i = 0; i < n; i++) {
        int c = cnt[i];
        for (int k = 1; k <= c; k <<= 1) {
            bin.push_back({items[i].w * k, items[i].v * k});
            c -= k;
        }
        if (c > 0) bin.push_back({items[i].w * c, items[i].v * c});
    }
    for (auto& it : bin)
        for (int j = cap; j >= it.w; j--)
            dp[j] = max(dp[j], dp[j - it.w] + it.v);
    return dp[cap];
}

// ==============================
// (兼容) 旧式两数组接口: 由 weight/value 数组构造 vector<Stuff> 后转调 struct 版
// ==============================
vector<Stuff> makeItems(const vector<int>& weight, const vector<int>& value) {
    vector<Stuff> items;
    for (size_t i = 0; i < weight.size(); i++)
        items.push_back({weight[i], value[i]});
    return items;
}
int knapsack01(const vector<int>& weight, const vector<int>& value, int cap) {
    return knapsack01(makeItems(weight, value), cap);
}
vector<long long> knapsack01Exact(const vector<int>& weight, const vector<int>& value, int cap) {
    return knapsack01Exact(makeItems(weight, value), cap);
}
long long knapsack01ExactValue(const vector<int>& weight, const vector<int>& value, int cap) {
    return knapsack01Exact(makeItems(weight, value), cap)[cap];
}
int knapsackComplete(const vector<int>& weight, const vector<int>& value, int cap) {
    return knapsackComplete(makeItems(weight, value), cap);
}
int knapsackMultiple(vector<int> weight, vector<int> value, vector<int> cnt, int cap) {
    return knapsackMultiple(makeItems(weight, value), cnt, cap);
}

// ==============================
// 4. 最长公共子序列 (LCS)
// dp[i][j] = s1前i个与s2前j个的LCS长度
// ==============================
int lcs(const string& s1, const string& s2) {
    int n = s1.size(), m = s2.size();
    vector<vector<int>> dp(n + 1, vector<int>(m + 1, 0));
    for (int i = 1; i <= n; i++) {
        for (int j = 1; j <= m; j++) {
            if (s1[i - 1] == s2[j - 1])
                dp[i][j] = dp[i - 1][j - 1] + 1;
            else
                dp[i][j] = max(dp[i - 1][j], dp[i][j - 1]);
        }
    }
    return dp[n][m];
}

// 输出LCS字符串
string lcsString(const string& s1, const string& s2) {
    int n = s1.size(), m = s2.size();
    vector<vector<int>> dp(n + 1, vector<int>(m + 1, 0));
    for (int i = 1; i <= n; i++)
        for (int j = 1; j <= m; j++)
            if (s1[i - 1] == s2[j - 1])
                dp[i][j] = dp[i - 1][j - 1] + 1;
            else
                dp[i][j] = max(dp[i - 1][j], dp[i][j - 1]);

    // 回溯
    string res;
    int i = n, j = m;
    while (i > 0 && j > 0) {
        if (s1[i - 1] == s2[j - 1]) {
            res.push_back(s1[i - 1]);
            i--; j--;
        } else if (dp[i - 1][j] > dp[i][j - 1]) {
            i--;
        } else {
            j--;
        }
    }
    reverse(res.begin(), res.end());
    return res;
}

// ==============================
// 5. 最长上升子序列 (LIS) — O(n log n)
// ==============================
int lis(const vector<int>& a) {
    int n = a.size();
    vector<int> dp; // dp[len] = 长度为len的LIS的最小末尾值
    for (int x : a) {
        auto it = lower_bound(dp.begin(), dp.end(), x);
        if (it == dp.end())
            dp.push_back(x);
        else
            *it = x;
    }
    return dp.size();
}

// 输出一个LIS (需要额外的pre数组)
vector<int> lisTrack(const vector<int>& a) {
    int n = a.size();
    vector<int> dp, idx, pre(n, -1);
    for (int i = 0; i < n; i++) {
        auto it = lower_bound(dp.begin(), dp.end(), a[i]);
        int pos = it - dp.begin();
        if (it == dp.end()) {
            dp.push_back(a[i]);
            idx.push_back(i);
        } else {
            *it = a[i];
            idx[pos] = i;
        }
        if (pos > 0) pre[i] = idx[pos - 1];
    }
    // 回溯
    vector<int> res;
    for (int i = idx.back(); i != -1; i = pre[i])
        res.push_back(a[i]);
    reverse(res.begin(), res.end());
    return res;
}

// ==============================
// 6. 编辑距离 (Levenshtein Distance)
// 允许插入、删除、替换，每步代价为1
// ==============================
int editDistance(const string& s1, const string& s2) {
    int n = s1.size(), m = s2.size();
    vector<vector<int>> dp(n + 1, vector<int>(m + 1));
    for (int i = 0; i <= n; i++) dp[i][0] = i;
    for (int j = 0; j <= m; j++) dp[0][j] = j;
    for (int i = 1; i <= n; i++) {
        for (int j = 1; j <= m; j++) {
            if (s1[i - 1] == s2[j - 1])
                dp[i][j] = dp[i - 1][j - 1];
            else
                dp[i][j] = min({dp[i - 1][j], dp[i][j - 1], dp[i - 1][j - 1]}) + 1;
        }
    }
    return dp[n][m];
}

// =====================================================================
// 应用示例: 26省赛M题 LIS+LDS+Dilworth定理(排列扩展性)
// 题目: 对排列 P 的每个前缀求 f(P(i)) = 最大可添加的互异实数个数 k,
//       使得在末尾追加 k 个数后 LIS 与 LDS 长度保持不变。
// 注明:
//   - 题中的 LIS 函数与上方模板完全相同(直接复用上文 lis(), O(n log n));
//   - Dilworth 定理: 偏序集的最小链覆盖数 = 最大反链数。LIS 与 LDS 正是
//     (值, 下标) 偏序下的链/反链, 本解法用 LIS/LDS 长度刻画每个位置在
//     链覆盖中的深度, 从而判断前缀可扩展的"空隙"数量。
// =====================================================================

// O(n log n) LDS (严格递减; 与模板 LIS 完全对称)
int lds(const vector<int>& a) {
    vector<int> b;
    for (int x : a) {
        // 严格递减: 找第一个 >= x 的位置替换(从大到小维护)
        auto it = lower_bound(b.begin(), b.end(), x, greater<int>());
        if (it == b.end()) b.push_back(x);
        else *it = x;
    }
    return b.size();
}

/**
 * computeF: 对排列 P 的每个前缀求最大可添加数 f。
 * dpL[i]  = 以 i 结尾的 LIS 长度 (左到右)
 * dpDL[i] = 以 i 结尾的 LDS 长度 (左到右)
 * 结合 Dilworth 分解, 前缀中可自由扩展的元素数
 * 由 LIS/LDS 深度的"空隙"决定。
 */
vector<int> computeF(const vector<int>& P) {
    int n = P.size();
    vector<int> ans(n);
    vector<int> dpL(n), dpR(n), dpDL(n), dpDR(n);

    // LIS 左到右
    vector<int> lis_dp;
    for (int i = 0; i < n; i++) {
        auto it = lower_bound(lis_dp.begin(), lis_dp.end(), P[i]);
        dpL[i] = it - lis_dp.begin() + 1;
        if (it == lis_dp.end()) lis_dp.push_back(P[i]);
        else *it = P[i];
    }

    // LDS 左到右
    vector<int> lds_dp;
    for (int i = 0; i < n; i++) {
        auto it = lower_bound(lds_dp.begin(), lds_dp.end(), P[i], greater<int>());
        dpDL[i] = it - lds_dp.begin() + 1;
        if (it == lds_dp.end()) lds_dp.push_back(P[i]);
        else *it = P[i];
    }

    // 对每个前缀 i, f = 可以额外添加的元素数
    for (int i = 0; i < n; i++) {
        ans[i] = max(0, i + 1 - dpL[i] - dpDL[i] + 1);
    }

    return ans;
}
