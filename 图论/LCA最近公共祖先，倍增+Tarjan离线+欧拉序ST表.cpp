#include <bits/stdc++.h>
using namespace std;

/**
 * LCA 最近公共祖先 — 三种实现对比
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
struct LCA {
    int n, LOG;
    vector<vector<int>> adj, up;
    vector<int> depth;

    LCA(int _n) : n(_n) {
        LOG = __lg(n) + 1;
        adj.resize(n + 1);
        up.assign(n + 1, vector<int>(LOG));
        depth.resize(n + 1, 0);
    }

    void addEdge(int u, int v) {
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    void dfs(int u, int fa) {
        up[u][0] = fa;
        for (int i = 1; i < LOG; i++)
            up[u][i] = up[up[u][i - 1]][i - 1];
        for (int v : adj[u]) {
            if (v == fa) continue;
            depth[v] = depth[u] + 1;
            dfs(v, u);
        }
    }

    void build(int root = 1) {
        dfs(root, root);
    }

    int query(int u, int v) {
        if (depth[u] < depth[v]) swap(u, v);
        int diff = depth[u] - depth[v];
        for (int i = 0; i < LOG; i++)
            if (diff & (1 << i)) u = up[u][i];
        if (u == v) return u;
        for (int i = LOG - 1; i >= 0; i--) {
            if (up[u][i] != up[v][i]) {
                u = up[u][i];
                v = up[v][i];
            }
        }
        return up[u][0];
    }

    // 两点距离
    int dist(int u, int v) {
        return depth[u] + depth[v] - 2 * depth[query(u, v)];
    }

    // 从 u 向上走 k 步
    int kthAncestor(int u, int k) {
        for (int i = 0; i < LOG; i++)
            if (k & (1 << i)) u = up[u][i];
        return u;
    }

    // 路径 u->v 上第 k 个节点 (从 u 开始，k=0 是 u)
    int kthOnPath(int u, int v, int k) {
        int lca = query(u, v);
        int d1 = depth[u] - depth[lca];
        if (k <= d1) return kthAncestor(u, k);
        int d2 = depth[v] - depth[lca];
        return kthAncestor(v, d1 + d2 - k);
    }
};

// ============================================================================
// 节2 Tarjan 离线 O(N+Q)
// ============================================================================
/**
 * LCA — Tarjan 离线算法
 * 处理所有查询总复杂度 O(n + q) (使用并查集)
 * 注意：必须先 addQuery 录入全部查询，再 solve
 */
struct LCA_Tarjan {
    vector<vector<int>> adj;
    vector<vector<pair<int, int>>> queries; // queries[u] = {{v, query_id}}
    vector<int> parent, ans;
    vector<bool> vis;

    LCA_Tarjan(int n) : adj(n + 1), queries(n + 1), parent(n + 1), vis(n + 1, false) {
        iota(parent.begin(), parent.end(), 0);
    }

    int find(int x) {
        return parent[x] == x ? x : parent[x] = find(parent[x]);
    }

    void addEdge(int u, int v) {
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    void addQuery(int u, int v, int id) {
        queries[u].push_back({v, id});
        queries[v].push_back({u, id});
    }

    void dfs(int u, int fa) {
        vis[u] = true;
        for (int v : adj[u]) {
            if (v == fa) continue;
            dfs(v, u);
            parent[v] = u; // 合并到父节点
        }
        for (auto [v, id] : queries[u]) {
            if (vis[v]) {
                ans[id] = find(v);
            }
        }
    }

    vector<int> solve(int n, int q, int root = 1) {
        ans.resize(q);
        dfs(root, root);
        return ans;
    }
};

// ============================================================================
// 节3 欧拉序+ST表 O(1)/查询
// ============================================================================
/**
 * LCA — Euler Tour + ST表 (欧拉序 + RMQ)
 * 预处理: O(n log n), 单次查询: O(1)
 * 比倍增法查询更快，适合查询量极大时使用
 * 原理: 树的欧拉序列上任意两点 u,v 的 LCA 是 u,v 首次出现位置间深度最小的节点
 */
struct LCA_ST {
    int n;
    vector<vector<int>> adj;
    vector<int> euler;      // 欧拉序
    vector<int> first;      // 每个节点在欧拉序中首次出现的位置
    vector<int> depth;      // 每个节点的深度
    vector<int> log2;

    // ST 表: st[i][j] = 欧拉序 [i, i+2^j-1] 中深度最小的节点
    vector<vector<int>> st;

    LCA_ST(int _n) : n(_n), adj(n + 1),
        first(n + 1, -1), depth(n + 1) {}

    void addEdge(int u, int v) {
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    // DFS 生成欧拉序列
    void dfs(int u, int fa) {
        first[u] = euler.size();
        euler.push_back(u);

        for (int v : adj[u]) {
            if (v == fa) continue;
            depth[v] = depth[u] + 1;
            dfs(v, u);
            euler.push_back(u); // 回溯时也加入
        }
    }

    void build(int root = 1) {
        depth[root] = 0;
        dfs(root, 0);

        int sz = euler.size();

        // 预处理 log2
        log2.resize(sz + 1);
        log2[1] = 0;
        for (int i = 2; i <= sz; i++)
            log2[i] = log2[i / 2] + 1;

        int K = log2[sz] + 1;
        st.assign(sz, vector<int>(K));

        for (int i = 0; i < sz; i++)
            st[i][0] = euler[i];

        for (int j = 1; j < K; j++) {
            for (int i = 0; i + (1 << j) - 1 < sz; i++) {
                int a = st[i][j - 1];
                int b = st[i + (1 << (j - 1))][j - 1];
                st[i][j] = depth[a] < depth[b] ? a : b;
            }
        }
    }

    // 查询 LCA, O(1)
    int query(int u, int v) {
        int l = first[u], r = first[v];
        if (l > r) swap(l, r);     // [l, r] 区间
        int k = log2[r - l + 1];
        int a = st[l][k];
        int b = st[r - (1 << k) + 1][k];
        return depth[a] < depth[b] ? a : b;
    }
};
