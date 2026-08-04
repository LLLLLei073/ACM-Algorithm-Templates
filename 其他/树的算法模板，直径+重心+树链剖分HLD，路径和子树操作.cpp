#include <bits/stdc++.h>
using namespace std;

/**
 * 树的基础算法
 * 包含：树的直径、树的重心、树的重链剖分
 * 前提条件：
 *   - 树须连通无环；
 *   - 直径：边权非负用两次 DFS，带负权用树形 DP；
 *   - 重心需比较子树与"父侧"块大小；
 *   - HLD 需连通且根确定，配合线段树做路径/子树操作。
*/

// ==============================
// 1. 树的直径 (两次DFS / 树形DP)
// ==============================

// 方法1: 两次DFS (适用于边权非负)
pair<int, int> treeDiameterDFS(const vector<vector<int>>& adj, int start) {
    int n = adj.size();
    vector<int> dist(n);
    function<void(int, int, int)> dfs = [&](int u, int fa, int d) {
        dist[u] = d;
        for (int v : adj[u])
            if (v != fa) dfs(v, u, d + 1);
    };
    dfs(start, -1, 0);
    int u = max_element(dist.begin(), dist.end()) - dist.begin();
    dfs(u, -1, 0);
    int v = max_element(dist.begin(), dist.end()) - dist.begin();
    return {u, v}; // 返回直径的两个端点
}

// 方法2: 树形DP (适用于带负权边)
int treeDiameterDP(const vector<vector<pair<int, int>>>& adj) {
    int ans = 0;
    function<int(int, int)> dfs = [&](int u, int fa) {
        int d1 = 0, d2 = 0; // 最长和次长向下距离
        for (auto [v, w] : adj[u]) {
            if (v == fa) continue;
            int d = dfs(v, u) + w;
            if (d > d1) { d2 = d1; d1 = d; }
            else if (d > d2) d2 = d;
        }
        ans = max(ans, d1 + d2);
        return d1;
    };
    dfs(1, 0);
    return ans;
}

// ==============================
// 2. 树的重心
// 删除重心后，剩余最大连通块最小
// ==============================
int treeCentroid(const vector<vector<int>>& adj) {
    int n = adj.size() - 1;
    int centroid = -1, minMax = n;
    vector<int> sz(n + 1);
    function<void(int, int)> dfs = [&](int u, int fa) {
        sz[u] = 1;
        int maxSub = 0;
        for (int v : adj[u]) {
            if (v == fa) continue;
            dfs(v, u);
            sz[u] += sz[v];
            maxSub = max(maxSub, sz[v]);
        }
        maxSub = max(maxSub, n - sz[u]);
        if (maxSub < minMax) {
            minMax = maxSub;
            centroid = u;
        }
    };
    dfs(1, 0);
    return centroid;
}

// ==============================
// 3. 树链剖分 (Heavy-Light Decomposition)
// 用于路径操作、子树操作
// ==============================
// 纯数据聚合: HLD 状态 (无方法)
struct HLDState {
    int n, timer = 0;
    vector<vector<int>> adj;
    vector<int> fa, dep, sz, son;   // 树基础信息
    vector<int> top, dfn, rnk;       // 剖分信息
};

void hldInit(HLDState& h, int n) {
    h.n = n; h.timer = 0;
    h.adj.assign(n + 1, {});
    h.fa.assign(n + 1, 0);
    h.dep.assign(n + 1, 0);
    h.sz.assign(n + 1, 0);
    h.son.assign(n + 1, 0);
    h.top.assign(n + 1, 0);
    h.dfn.assign(n + 1, 0);
    h.rnk.assign(n + 1, 0);
}

void hldAddEdge(HLDState& h, int u, int v) {
    h.adj[u].push_back(v);
    h.adj[v].push_back(u);
}

// 第一遍DFS: 求fa, dep, sz, son(重儿子)
void hldDfs1(HLDState& h, int u, int f) {
    h.fa[u] = f; h.dep[u] = h.dep[f] + 1;
    h.sz[u] = 1;
    for (int v : h.adj[u]) {
        if (v == f) continue;
        hldDfs1(h, v, u);
        h.sz[u] += h.sz[v];
        if (h.sz[v] > h.sz[h.son[u]]) h.son[u] = v;
    }
}

// 第二遍DFS: 求top, dfn(DFS序), rnk(DFS序对应节点)
void hldDfs2(HLDState& h, int u, int tp) {
    h.top[u] = tp;
    h.dfn[u] = ++h.timer;
    h.rnk[h.timer] = u;
    if (h.son[u]) hldDfs2(h, h.son[u], tp); // 先走重儿子保证重链 DFS 序连续
    for (int v : h.adj[u]) {
        if (v == h.fa[u] || v == h.son[u]) continue;
        hldDfs2(h, v, v);
    }
}

void hldBuild(HLDState& h, int root = 1) {
    hldDfs1(h, root, 0);
    hldDfs2(h, root, root);
}

// 路径 u-v 上的操作: 对路径上所有节点做 op
// op 作用于 dfn 序区间 [l, r] (保证 l <= r)
void hldPathProcess(HLDState& h, int u, int v, function<void(int, int)> op) {
    while (h.top[u] != h.top[v]) {
        if (h.dep[h.top[u]] < h.dep[h.top[v]]) swap(u, v);
        op(h.dfn[h.top[u]], h.dfn[u]); // 当前链
        u = h.fa[h.top[u]];
    }
    if (h.dep[u] > h.dep[v]) swap(u, v);
    op(h.dfn[u], h.dfn[v]);
}

// 子树 u 上的操作 (子树在 dfn 序上是连续的)
void hldSubtreeProcess(HLDState& h, int u, function<void(int, int)> op) {
    op(h.dfn[u], h.dfn[u] + h.sz[u] - 1);
}

// LCA (使用重链剖分)
int hldLca(HLDState& h, int u, int v) {
    while (h.top[u] != h.top[v]) {
        if (h.dep[h.top[u]] < h.dep[h.top[v]]) swap(u, v);
        u = h.fa[h.top[u]];
    }
    return h.dep[u] < h.dep[v] ? u : v;
}

/**
 * 重链剖分配上线段树后可实现:
 * - 路径修改/查询 (O(log^2 n) 或 O(log n))
 * - 子树修改/查询 (O(log n))
 * 用法: 将区间操作委托给 HLD 的 op 函数
 */

// =====================================================================
// 应用示例: 26省赛A题 公司调度(树最长链/直径 + 贪心分配时间)
// 题目: 树(n≤5e5) 每个节点有类型 A(工作 a 小时)或 B(工作 b 小时, a<b)。
//       给每个节点分配开始时间 s_i, 一个员工 satisfied 当且仅当存在邻居
//       开始时间严格更早 且 存在邻居结束时间严格更晚。
//       求最少 dissatisfied 人数。
// 注明: 用到了树的直径/最长链思想 —— 沿树的最长链阶梯式分配时间即可
//       达到下界: 链首与链尾各有一人必不满(无更早/更晚邻居), n>1 时
//       dissatisfied ≥ 2。工人类别 B 工时更长, 放在路径末端让结束更晚。
// 算法: 树的 DFS + 贪心(沿直径/最长链阶梯分配)。
// =====================================================================

typedef long long ll;

// 沿最长链方向 DFS, 阶梯式分配开始时间
void dfsAssign(int u, int fa, const vector<vector<int>>& adj,
               const string& type, int a, int b,
               vector<ll>& startTime, ll& curTime) {
    int workHours = (type[u] == 'A') ? a : b;
    startTime[u] = curTime;
    curTime += workHours; // 下一个人开始得更晚

    for (int v : adj[u]) {
        if (v == fa) continue;
        dfsAssign(v, u, adj, type, a, b, startTime, curTime);
    }
}

// 求从 start 出发最远的点 (BFS, 两次 BFS 即可得直径端点)
int bfsFarthest(const vector<vector<int>>& adj, int start) {
    int n = adj.size();
    vector<int> dist(n, -1);
    queue<int> q;
    q.push(start); dist[start] = 0;
    int far = start;
    while (!q.empty()) {
        int u = q.front(); q.pop();
        for (int v : adj[u]) {
            if (dist[v] == -1) {
                dist[v] = dist[u] + 1;
                q.push(v);
                if (dist[v] > dist[far]) far = v;
            }
        }
    }
    return far;
}
