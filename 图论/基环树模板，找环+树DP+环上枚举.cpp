#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * 基环树 (Pseudo-Forest) 模板 - 同算法多用途
 * 基环树 = 一棵树 + 一条额外边，恰好形成一个环；环上每个节点各挂着一棵（或若干棵）子树。
 * 常见结构：n 个点 n 条边的连通图即基环树；多棵树 + 多个环则称基环森林。
 *
 * 核心思路分两步：
 *   ① 找环 - 拓扑剪枝：
 *      反复删除所有 度=1 的叶子节点（deg[u]==1 就入队删除），
 *      删到最后仍在图中的节点就是环上节点（onCycle=true）。
 *   ② 树 DP + 环上 DP：
 *      - 对环外每一棵子树做树形 DP，得到环上节点"带上子树贡献"的状态（f0/f1）；
 *      - 再在环上做 DP。环是循环结构，有两条经典处理路线（见文末应用注释）：
 *          a) 环上枚举方向/枚举断边：枚举环上某条边的两种方向或某个点选/不选，
 *             把环拆成普通结构分别求解，取最优/求期望；
 *          b) 破环成链：把环复制成两倍长序列，做区间/线性 DP 覆盖所有起点。
 *
 * 复杂度：找环 O(n)，树DP O(n)，环上 DP O(L) 或 O(L^2)（L 为环长）。
 * 参考题目：H3-1009（基环树期望/定向）、洛谷 P2607 骑士（环形最大独立集）等。
 * 前提条件：
 *   - 无向连通图含唯一环（或多环的基环森林按分量处理）；
 *   - 先拓扑剪枝（删 deg=1 叶子）找环，再对挂树做 treeDP，最后在环上 DP/枚举方向；
 *   - 环上 DP 常用"破环成链复制两倍"。
*/

struct PseudoForestState {
    int n;
    vector<vector<pair<int,int>>> adj; // {to, edgeId/权值}，无向边存两次
    vector<bool> onCycle;              // 是否在环上
    vector<int> cycle;                 // 环上节点集合（无序）
    vector<int> deg;                   // 当前度数（拓扑剪枝动态维护）
    vector<ll> val;                    // 点权（调用前按题意赋值，默认 0）
    vector<ll> f0, f1;                 // f0: 不选 u 的最优; f1: 选 u 的最优
};

void pseudoForestInit(PseudoForestState& g, int n) {
    g.n = n;
    g.adj.assign(n + 1, {});
    g.onCycle.assign(n + 1, true);
    g.cycle.clear();
    g.deg.assign(n + 1, 0);
    g.val.assign(n + 1, 0);
    g.f0.assign(n + 1, 0);
    g.f1.assign(n + 1, 0);
}

void pseudoForestAddEdge(PseudoForestState& g, int u, int v, int w = 1) {
    g.adj[u].push_back({v, w});
    g.adj[v].push_back({u, w});
    g.deg[u]++; g.deg[v]++;
}

// ① 找环 - 拓扑剪枝（无向基环树：反复删 度=1 的叶子）
// 有向基环树（每点入度=1/出度=1）同理：把 deg 换成入度即可。
void pseudoForestFindCycle(PseudoForestState& g) {
    queue<int> q;
    for (int i = 1; i <= g.n; i++)
        if (g.deg[i] == 1) q.push(i);
    while (!q.empty()) {
        int u = q.front(); q.pop();
        g.onCycle[u] = false;              // 叶子被删掉，不在环上
        for (auto [v, w] : g.adj[u]) {
            if (g.onCycle[v] && --g.deg[v] == 1)
                q.push(v);
        }
    }
    g.cycle.clear();
    for (int i = 1; i <= g.n; i++)
        if (g.onCycle[i]) g.cycle.push_back(i);
}

// 环上节点按顺序取出（从 cycle[0] 出发沿环走一圈），方便破环成链。
vector<int> pseudoForestCycleOrder(PseudoForestState& g) {
    vector<int> ord;
    if (g.cycle.empty()) return ord;
    int s = g.cycle[0], u = s, pre = -1;
    do {
        ord.push_back(u);
        int nxt = -1;
        for (auto [v, w] : g.adj[u]) {
            if (g.onCycle[v] && v != pre) { nxt = v; break; }
        }
        if (nxt == -1) break; // 极端情况（环长1/平行边）：只剩来路
        pre = u; u = nxt;
    } while (u != s);
    return ord;
}

// ============ ② 树 DP 模板（通用接口） ============
// 演示：树上最大独立集（选点不相邻）。请按题目修改状态与转移。
// 跑完 pseudoForestRunTreeDP() 后，f0/f1 即环上节点"带上挂树贡献"的状态，
// 可继续在环上做 DP。
void pseudoForestTreeDP(PseudoForestState& g, int u, int pa) {
    g.f0[u] = 0;
    g.f1[u] = g.val[u];
    for (auto [v, w] : g.adj[u]) {
        if (v == pa || g.onCycle[v]) continue; // 不进环，只处理挂树
        pseudoForestTreeDP(g, v, u);
        g.f0[u] += max(g.f0[v], g.f1[v]);
        g.f1[u] += g.f0[v];
    }
}

// 对每个环上节点，处理整棵挂树；之后 f0/f1 即可作为环上点状态使用。
void pseudoForestRunTreeDP(PseudoForestState& g) {
    g.f0.assign(g.n + 1, 0);
    g.f1.assign(g.n + 1, 0);
    for (int r : g.cycle) pseudoForestTreeDP(g, r, 0);
}

// ============================================================================
// 应用示例 ① 环上枚举方向（如 H3-1009 基环树期望/定向）
// ============================================================================
/*
题目背景：基环树上的很多问题，需要"枚举环上某条边的方向 / 枚举断哪条边"，
把环"剪开"变成一棵普通树后分别求解，环上枚举产生有限种情形，取最优或求期望。

典型做法（以环形"打家劫舍"类问题为例）：
  1. pseudoForestFindCycle(g) 找到环，pseudoForestCycleOrder(g) 得到环序 ord[0..L-1]；
  2. pseudoForestRunTreeDP(g)：每个环点带着其挂树的 f0/f1 状态；
  3. 枚举断在 ord[0] 与 ord[L-1] 之间这条环边的两种"方向"：
       情形A: 强制不选 ord[0]，则在 ord[1..L-1] 上做链式 DP（首尾不再相邻，安全）；
       情形B: 强制不选 ord[L-1]，则在 ord[0..L-2] 上做链式 DP；
       ans = max(情形A, 情形B)。
  这样就把环的循环依赖拆成两条独立的链式 DP，O(L)。
*/

// ============================================================================
// 应用示例 ② 破环成链 + 环形 DP（基环树最大独立集，"骑士"类问题）
// ============================================================================
/*
题目：n 个点 n 条边的基环森林，每条边两端点不能同时选，点带权，求最大权和。
思路：环上点的状态已把挂树贡献并入 g.f0（不选）/ g.f1（选），
      环上相邻点不能同时选 -> 复制环成链，枚举环首选/不选两种情形做线性 DP。

void solveRingMaxIndependentSet(PseudoForestState& g) {
    vector<int> ord = pseudoForestCycleOrder(g);
    int L = ord.size();
    auto calc = [&](int firstState) { // 0: 首不选  1: 首选
        vector<ll> dp0(L, -4e18), dp1(L, -4e18);
        if (firstState == 0) dp0[0] = g.f0[ord[0]];
        else dp1[0] = g.f1[ord[0]];
        for (int i = 1; i < L; i++) {
            dp0[i] = max(dp0[i-1], dp1[i-1]) + g.f0[ord[i]];
            dp1[i] = dp0[i-1] + g.f1[ord[i]];
        }
        return firstState == 0 ? max(dp0[L-1], dp1[L-1]) : dp0[L-1];
    };
    ll best = max(calc(0), calc(1));
    // best 即该基环连通块的最大独立集，多块相加得答案。
}
*/
