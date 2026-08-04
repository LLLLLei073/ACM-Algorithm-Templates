#include <bits/stdc++.h>
using namespace std;

/**
 * ⚠ 同算法多用途: 与 Tarjan SCC 功能等价(另一种实现，两次DFS+反图)，SCC 缩点后做 DAG DP。Kahn 拓扑序部分见 拓扑排序模板。
 * Kosaraju 算法 - 求有向图强连通分量 (SCC)
 * 思路:
 *   1. 对原图 DFS，记录出栈顺序 (post-order)
 *   2. 逆序遍历出栈顺序，在反图上 DFS，每次遍历到的节点属于同一个 SCC
 * 时间复杂度: O(n + m)
 *
 * 与 Tarjan 对比: Kosaraju 需要两次 DFS + 反图，常数略大
 *   但逻辑更直观，容易理解和实现
 * 前提条件：
 *   - 只适用于有向图；
 *   - 需同时维护原图 adj 与反图 radj；
 *   - 两次 DFS：原图求出栈序，反图按逆序求 SCC；
 *   - 缩点后 DAG 上 DP 需先算好入度（拓扑序）。
*/

// ==============================================
// 版本1: 仅求 SCC 个数和每个节点所属分量
// ==============================================
struct KosarajuState {
    int n;
    vector<vector<int>> adj, radj; // 原图和反图
    vector<int> comp;  // comp[i] = 节点 i 所属的 SCC 编号
    vector<bool> vis;
    vector<int> order; // dfs 出栈序
};

void kosarajuInit(KosarajuState& g, int n) {
    g.n = n;
    g.adj.assign(n + 1, {});
    g.radj.assign(n + 1, {});
    g.comp.assign(n + 1, 0);
    g.vis.assign(n + 1, false);
    g.order.clear();
}

void kosarajuAddEdge(KosarajuState& g, int u, int v) {
    g.adj[u].push_back(v);
    g.radj[v].push_back(u); // 反图
}

// 第一次 DFS: 在原图上求拓扑序
void kosarajuDfs1(KosarajuState& g, int u) {
    g.vis[u] = true;
    for (int v : g.adj[u])
        if (!g.vis[v]) kosarajuDfs1(g, v);
    g.order.push_back(u); // 出栈时记录
}

// 第二次 DFS: 在反图上标记 SCC
void kosarajuDfs2(KosarajuState& g, int u, int sccId) {
    g.comp[u] = sccId;
    for (int v : g.radj[u])
        if (!g.comp[v]) kosarajuDfs2(g, v, sccId);
}

// 返回 SCC 个数
int kosarajuSolve(KosarajuState& g) {
    // Step 1
    for (int i = 1; i <= g.n; i++)
        if (!g.vis[i]) kosarajuDfs1(g, i);

    // Step 2: 逆序遍历
    int sccCnt = 0;
    for (int i = g.n - 1; i >= 0; i--) {
        int u = g.order[i];
        if (!g.comp[u]) kosarajuDfs2(g, u, ++sccCnt);
    }
    return sccCnt;
}

// 判断整个图是否强连通
bool kosarajuIsStronglyConnected(KosarajuState& g) {
    int cnt = kosarajuSolve(g);
    return cnt == 1;
}

// ==============================================
// 版本2: SCC 缩点 + DAG 最长路 DP
// 先求 SCC，将每个 SCC 缩成一个点，在新 DAG 上 DP
// ==============================================
struct KosarajuShrinkState {
    int n;
    vector<vector<int>> adj, radj;
    vector<int> comp, w; // w: 每个节点的点权
    vector<bool> vis;
    vector<int> order;
};

void kosarajuShrinkInit(KosarajuShrinkState& g, int n) {
    g.n = n;
    g.adj.assign(n + 1, {});
    g.radj.assign(n + 1, {});
    g.comp.assign(n + 1, 0);
    g.w.assign(n + 1, 0);
    g.vis.assign(n + 1, false);
    g.order.clear();
}

void kosarajuShrinkAddEdge(KosarajuShrinkState& g, int u, int v) {
    g.adj[u].push_back(v);
    g.radj[v].push_back(u);
}

void kosarajuShrinkDfs1(KosarajuShrinkState& g, int u) {
    g.vis[u] = true;
    for (int v : g.adj[u])
        if (!g.vis[v]) kosarajuShrinkDfs1(g, v);
    g.order.push_back(u);
}

void kosarajuShrinkDfs2(KosarajuShrinkState& g, int u, int sccId) {
    g.comp[u] = sccId;
    for (int v : g.radj[u])
        if (!g.comp[v]) kosarajuShrinkDfs2(g, v, sccId);
}

// 返回 SCC 个数，comp 存储每个节点的 SCC 编号
int kosarajuShrinkSolve(KosarajuShrinkState& g) {
    for (int i = 1; i <= g.n; i++)
        if (!g.vis[i]) kosarajuShrinkDfs1(g, i);

    int sccCnt = 0;
    for (int i = g.n - 1; i >= 0; i--) {
        int u = g.order[i];
        if (!g.comp[u]) kosarajuShrinkDfs2(g, u, ++sccCnt);
    }
    return sccCnt;
}

// DAG 缩点后的 DP (求最长路/最大权值)
// compW[sccId] = SCC内所有节点的权值之和
vector<int> kosarajuShrinkShrinkAndDP(KosarajuShrinkState& g) {
    int sccCnt = kosarajuShrinkSolve(g);

    // compW[i] = 第 i 个 SCC 的总权值
    vector<int> compW(sccCnt + 1, 0);
    for (int i = 1; i <= g.n; i++)
        compW[g.comp[i]] += g.w[i];

    // 建 DAG: 对每条原图的边，若两端不在同一 SCC 则连边
    vector<vector<int>> dag(sccCnt + 1);
    vector<int> indeg(sccCnt + 1, 0);
    set<pair<int, int>> added; // 去重 (可能有多条边连接同一对 SCC)

    for (int u = 1; u <= g.n; u++) {
        for (int v : g.adj[u]) {
            if (g.comp[u] != g.comp[v] &&
                !added.count({g.comp[u], g.comp[v]})) {
                dag[g.comp[u]].push_back(g.comp[v]);
                indeg[g.comp[v]]++;
                added.insert({g.comp[u], g.comp[v]});
            }
        }
    }

    // 拓扑序 DP
    vector<int> dp = compW;
    queue<int> q;
    for (int i = 1; i <= sccCnt; i++)
        if (indeg[i] == 0) q.push(i);

    while (!q.empty()) {
        int u = q.front(); q.pop();
        for (int v : dag[u]) {
            dp[v] = max(dp[v], dp[u] + compW[v]);
            if (--indeg[v] == 0) q.push(v);
        }
    }

    return dp; // dp[i] = 以 SCC i 结尾的最大路径权值和
}
