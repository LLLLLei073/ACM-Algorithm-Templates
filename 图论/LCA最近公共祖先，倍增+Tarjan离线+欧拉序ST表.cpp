#include <bits/stdc++.h>
using namespace std;

/**
 * LCA 最近公共祖先 - 三种实现对比
 * ┌─────────────┬────────────────┬──────────────┬──────────────────────────────┐
 * │ 方法        │ 预处理         │ 单次查询     │ 适用场景                      │
 * ├─────────────┼────────────────┼──────────────┼──────────────────────────────┤
 * │ 节1 倍增法  │ O(n log n)     │ O(log n)     │ 在线查询；附带 dist /         │
 * │ (Binary)    │                │              │ kthAncestor / kthOnPath       │
 * ├─────────────┼────────────────┼──────────────┼──────────────────────────────┤
 * │ 节2 Tarjan  │ O(n)           │ O(1) 均摊    │ 离线批量查询，总复杂度 O(n+q)│
 * │ (离线+并查) │ (一次DFS+并查集)│ (并查集)     │ 所有查询须在 solve 前给出    │
 * ├─────────────┼────────────────┼──────────────┼──────────────────────────────┤
 * │ 节3 欧拉序  │ O(n log n)     │ O(1)         │ 查询量极大时最快             │
 * │ +ST表(RMQ)  │                │              │ 欧拉序上取深度最小的节点      │
 * └─────────────┴────────────────┴──────────────┴──────────────────────────────┘
 * 前提条件：
 *   - 必须是树（连通无环）；
 *   - 需明确根（默认 1）；
 *   - 倍增/欧拉+ST 需 O(n log n) 预处理；
 *   - Tarjan 离线须先把全部询问 addQuery 录完，再 solve 一次得到全部答案。
*/

// ============================================================================
// 节1 倍增在线 O(logN)/查询
// ============================================================================
/**
 * LCA 最近公共祖先 (倍增法 Binary Lifting)
 * 预处理: O(n log n), 查询: O(log n)
 */
struct LCAState {
    int n, LOG;
    vector<vector<int>> adj, up;
    vector<int> depth;
};

void lcaInit(LCAState& g, int n) {
    g.n = n;
    g.LOG = __lg(n) + 1;
    g.adj.assign(n + 1, {});
    g.up.assign(n + 1, vector<int>(g.LOG));
    g.depth.assign(n + 1, 0);
}

void lcaAddEdge(LCAState& g, int u, int v) {
    g.adj[u].push_back(v);
    g.adj[v].push_back(u);
}

void lcaDfs(LCAState& g, int u, int fa) {
    g.up[u][0] = fa;
    for (int i = 1; i < g.LOG; i++)
        g.up[u][i] = g.up[g.up[u][i - 1]][i - 1];
    for (int v : g.adj[u]) {
        if (v == fa) continue;
        g.depth[v] = g.depth[u] + 1;
        lcaDfs(g, v, u);
    }
}

void lcaBuild(LCAState& g, int root = 1) {
    lcaDfs(g, root, root);
}

int lcaQuery(LCAState& g, int u, int v) {
    if (g.depth[u] < g.depth[v]) swap(u, v);
    int diff = g.depth[u] - g.depth[v];
    for (int i = 0; i < g.LOG; i++)
        if (diff & (1 << i)) u = g.up[u][i];
    if (u == v) return u;
    for (int i = g.LOG - 1; i >= 0; i--) {
        if (g.up[u][i] != g.up[v][i]) {
            u = g.up[u][i];
            v = g.up[v][i];
        }
    }
    return g.up[u][0];
}

// 两点距离
int lcaDist(LCAState& g, int u, int v) {
    return g.depth[u] + g.depth[v] - 2 * g.depth[lcaQuery(g, u, v)];
}

// 从 u 向上走 k 步
int lcaKthAncestor(LCAState& g, int u, int k) {
    for (int i = 0; i < g.LOG; i++)
        if (k & (1 << i)) u = g.up[u][i];
    return u;
}

// 路径 u->v 上第 k 个节点 (从 u 开始，k=0 是 u)
int lcaKthOnPath(LCAState& g, int u, int v, int k) {
    int lca = lcaQuery(g, u, v);
    int d1 = g.depth[u] - g.depth[lca];
    if (k <= d1) return lcaKthAncestor(g, u, k);
    int d2 = g.depth[v] - g.depth[lca];
    return lcaKthAncestor(g, v, d1 + d2 - k);
}

// ============================================================================
// 节2 Tarjan 离线 O(N+Q)
// ============================================================================
/**
 * LCA - Tarjan 离线算法
 * 处理所有查询总复杂度 O(n + q) (使用并查集)
 * 注意：必须先 addQuery 录入全部查询，再 solve
 */
struct LCATarjanState {
    vector<vector<int>> adj;
    vector<vector<pair<int, int>>> queries; // queries[u] = {{v, query_id}}
    vector<int> parent, ans;
    vector<bool> vis;
};

void lcaTarjanInit(LCATarjanState& g, int n) {
    g.adj.assign(n + 1, {});
    g.queries.assign(n + 1, {});
    g.parent.resize(n + 1);
    iota(g.parent.begin(), g.parent.end(), 0);
    g.vis.assign(n + 1, false);
}

int lcaTarjanFind(LCATarjanState& g, int x) {
    return g.parent[x] == x ? x : g.parent[x] = lcaTarjanFind(g, g.parent[x]);
}

void lcaTarjanAddEdge(LCATarjanState& g, int u, int v) {
    g.adj[u].push_back(v);
    g.adj[v].push_back(u);
}

void lcaTarjanAddQuery(LCATarjanState& g, int u, int v, int id) {
    g.queries[u].push_back({v, id});
    g.queries[v].push_back({u, id});
}

void lcaTarjanDfs(LCATarjanState& g, int u, int fa) {
    g.vis[u] = true;
    for (int v : g.adj[u]) {
        if (v == fa) continue;
        lcaTarjanDfs(g, v, u);
        g.parent[v] = u; // 合并到父节点
    }
    for (auto [v, id] : g.queries[u]) {
        if (g.vis[v]) {
            g.ans[id] = lcaTarjanFind(g, v);
        }
    }
}

vector<int> lcaTarjanSolve(LCATarjanState& g, int n, int q, int root = 1) {
    g.ans.resize(q);
    lcaTarjanDfs(g, root, root);
    return g.ans;
}

// ============================================================================
// 节3 欧拉序+ST表 O(1)/查询
// ============================================================================
/**
 * LCA - Euler Tour + ST表 (欧拉序 + RMQ)
 * 预处理: O(n log n), 单次查询: O(1)
 * 比倍增法查询更快，适合查询量极大时使用
 * 原理: 树的欧拉序列上任意两点 u,v 的 LCA 是 u,v 首次出现位置间深度最小的节点
 */
struct LCASTState {
    int n;
    vector<vector<int>> adj;
    vector<int> euler;      // 欧拉序
    vector<int> first;      // 每个节点在欧拉序中首次出现的位置
    vector<int> depth;      // 每个节点的深度
    vector<int> log2;

    // ST 表: st[i][j] = 欧拉序 [i, i+2^j-1] 中深度最小的节点
    vector<vector<int>> st;
};

void lcaStInit(LCASTState& g, int n) {
    g.n = n;
    g.adj.assign(n + 1, {});
    g.first.assign(n + 1, -1);
    g.depth.assign(n + 1, 0);
}

void lcaStAddEdge(LCASTState& g, int u, int v) {
    g.adj[u].push_back(v);
    g.adj[v].push_back(u);
}

// DFS 生成欧拉序列
void lcaStDfs(LCASTState& g, int u, int fa) {
    g.first[u] = g.euler.size();
    g.euler.push_back(u);

    for (int v : g.adj[u]) {
        if (v == fa) continue;
        g.depth[v] = g.depth[u] + 1;
        lcaStDfs(g, v, u);
        g.euler.push_back(u); // 回溯时也加入
    }
}

void lcaStBuild(LCASTState& g, int root = 1) {
    g.depth[root] = 0;
    lcaStDfs(g, root, 0);

    int sz = g.euler.size();

    // 预处理 log2
    g.log2.resize(sz + 1);
    g.log2[1] = 0;
    for (int i = 2; i <= sz; i++)
        g.log2[i] = g.log2[i / 2] + 1;

    int K = g.log2[sz] + 1;
    g.st.assign(sz, vector<int>(K));

    for (int i = 0; i < sz; i++)
        g.st[i][0] = g.euler[i];

    for (int j = 1; j < K; j++) {
        for (int i = 0; i + (1 << j) - 1 < sz; i++) {
            int a = g.st[i][j - 1];
            int b = g.st[i + (1 << (j - 1))][j - 1];
            g.st[i][j] = g.depth[a] < g.depth[b] ? a : b;
        }
    }
}

// 查询 LCA, O(1)
int lcaStQuery(LCASTState& g, int u, int v) {
    int l = g.first[u], r = g.first[v];
    if (l > r) swap(l, r);     // [l, r] 区间
    int k = g.log2[r - l + 1];
    int a = g.st[l][k];
    int b = g.st[r - (1 << k) + 1][k];
    return g.depth[a] < g.depth[b] ? a : b;
}
