#include <bits/stdc++.h>
using namespace std;

/**
 * Tarjan 算法合集 - 同算法多用途
 * 同一个 Tarjan 思想，可用于多种图论问题：
 *   1. TarjanSCC  : 求强连通分量(SCC)，用于 缩点 / 2-SAT / 求SCC
 *   2. CutPoint   : 求割点
 *   3. Bridge     : 求桥（记录桥的端点对 (u,v)）
 *   4. BridgeEdge : 边ID版求桥（记录每条边是否为桥，可处理重边/按边编号查询）
 * 复杂度均为 O(N + M)
 * 前提条件：
 *   - SCC 用于有向图；割点/桥用于无向图；
 *   - 边ID版 BridgeEdge 可正确处理重边；基础版 Bridge 遇重边需留意；
 *   - 图不连通时对每个连通分量分别 DFS；
 *   - dfn/low 等数组需开到 n+1。
*/

// ============ 1. 强连通分量 (SCC) - Tarjan ============
struct TarjanSCCState {
    int n, timer, sccCnt;
    vector<vector<int>> adj;
    vector<int> dfn, low, belong;
    vector<bool> instk;
    stack<int> st;
};

void tarjanSccInit(TarjanSCCState& g, int n) {
    g.n = n; g.timer = 0; g.sccCnt = 0;
    g.adj.assign(n + 1, {});
    g.dfn.assign(n + 1, 0);
    g.low.assign(n + 1, 0);
    g.belong.assign(n + 1, 0);
    g.instk.assign(n + 1, false);
    while (!g.st.empty()) g.st.pop();
}

void tarjanSccAddEdge(TarjanSCCState& g, int u, int v) {
    g.adj[u].push_back(v);
}

void tarjanSccDfs(TarjanSCCState& g, int u) {
    g.dfn[u] = g.low[u] = ++g.timer;
    g.st.push(u); g.instk[u] = true;
    for (int v : g.adj[u]) {
        if (!g.dfn[v]) {
            tarjanSccDfs(g, v);
            g.low[u] = min(g.low[u], g.low[v]);
        } else if (g.instk[v]) {
            g.low[u] = min(g.low[u], g.dfn[v]);
        }
    }
    if (g.dfn[u] == g.low[u]) {
        g.sccCnt++;
        int v;
        do {
            v = g.st.top(); g.st.pop();
            g.instk[v] = false;
            g.belong[v] = g.sccCnt;
        } while (v != u);
    }
}

void tarjanSccSolve(TarjanSCCState& g) {
    for (int i = 1; i <= g.n; i++)
        if (!g.dfn[i]) tarjanSccDfs(g, i);
}

// ============ 2. 割点 (Articulation Point) ============
struct CutPointState {
    int n, timer;
    vector<vector<int>> adj;
    vector<int> dfn, low;
    vector<bool> isCut;
};

void cutPointInit(CutPointState& g, int n) {
    g.n = n; g.timer = 0;
    g.adj.assign(n + 1, {});
    g.dfn.assign(n + 1, 0);
    g.low.assign(n + 1, 0);
    g.isCut.assign(n + 1, false);
}

void cutPointAddEdge(CutPointState& g, int u, int v) {
    g.adj[u].push_back(v);
    g.adj[v].push_back(u);
}

void cutPointDfs(CutPointState& g, int u, int fa) {
    g.dfn[u] = g.low[u] = ++g.timer;
    int child = 0;
    for (int v : g.adj[u]) {
        if (v == fa) continue;
        if (!g.dfn[v]) {
            cutPointDfs(g, v, u);
            child++;
            g.low[u] = min(g.low[u], g.low[v]);
            if (fa != u && g.low[v] >= g.dfn[u])
                g.isCut[u] = true;
        } else {
            g.low[u] = min(g.low[u], g.dfn[v]);
        }
    }
    if (fa == u && child >= 2)
        g.isCut[u] = true;
}

void cutPointSolve(CutPointState& g) {
    for (int i = 1; i <= g.n; i++)
        if (!g.dfn[i]) cutPointDfs(g, i, i);
}

// ============ 3. 桥 (Bridge) ============
struct BridgeState {
    int n, timer;
    vector<vector<int>> adj;
    vector<int> dfn, low;
    vector<pair<int, int>> bridges; // 存储所有桥
};

void bridgeInit(BridgeState& g, int n) {
    g.n = n; g.timer = 0;
    g.adj.assign(n + 1, {});
    g.dfn.assign(n + 1, 0);
    g.low.assign(n + 1, 0);
    g.bridges.clear();
}

void bridgeAddEdge(BridgeState& g, int u, int v) {
    g.adj[u].push_back(v);
    g.adj[v].push_back(u);
}

void bridgeDfs(BridgeState& g, int u, int fa) {
    g.dfn[u] = g.low[u] = ++g.timer;
    for (int v : g.adj[u]) {
        if (v == fa) continue;
        if (!g.dfn[v]) {
            bridgeDfs(g, v, u);
            g.low[u] = min(g.low[u], g.low[v]);
            if (g.low[v] > g.dfn[u])
                g.bridges.push_back({u, v});
        } else {
            g.low[u] = min(g.low[u], g.dfn[v]);
        }
    }
}

void bridgeSolve(BridgeState& g) {
    for (int i = 1; i <= g.n; i++)
        if (!g.dfn[i]) bridgeDfs(g, i, i);
}

// ============ 4. 边ID版桥 BridgeEdge (处理重边/按边编号查询) ============
// 与第3节的 Bridge 区别：以 {to, edge_id} 存边，跳过父边 faEdge 而非父节点，
// 因此两条端点为 (u,v) 的重边有不同编号，不会被误判为桥。
struct BridgeEdgeState {
    int n, timer;
    vector<vector<pair<int,int>>> adj; // {to, edge_id}
    vector<int> dfn, low;
    vector<bool> isBridge; // isBridge[e] = 边 e 是否为桥
};

void bridgeEdgeInit(BridgeEdgeState& g, int n, int m) {
    g.n = n; g.timer = 0;
    g.adj.assign(n + 1, {});
    g.dfn.assign(n + 1, 0);
    g.low.assign(n + 1, 0);
    g.isBridge.assign(m + 1, false);
}

void bridgeEdgeAddEdge(BridgeEdgeState& g, int u, int v, int eid) {
    g.adj[u].push_back({v, eid});
    g.adj[v].push_back({u, eid});
}

void bridgeEdgeDfs(BridgeEdgeState& g, int u, int faEdge) {
    g.dfn[u] = g.low[u] = ++g.timer;
    for (auto [v, eid] : g.adj[u]) {
        if (eid == faEdge) continue;
        if (!g.dfn[v]) {
            bridgeEdgeDfs(g, v, eid);
            g.low[u] = min(g.low[u], g.low[v]);
            if (g.low[v] > g.dfn[u]) g.isBridge[eid] = true;
        } else {
            g.low[u] = min(g.low[u], g.dfn[v]);
        }
    }
}

void bridgeEdgeSolve(BridgeEdgeState& g) {
    for (int i = 1; i <= g.n; i++)
        if (!g.dfn[i]) bridgeEdgeDfs(g, i, -1);
}

// ============================================================================
// 应用示例: 26省赛B题 区间桥边权和
// ============================================================================
/*
题目：给定无向图+边权+m条边编号1..m，q个查询[l,r]，
      求仅保留该区间内边时，所有桥的权值和 (mod 2^64)
算法：Tarjan求桥 + 树状数组离线区间贡献
n ≤ 500, m,q ≤ 10^5

核心思路：
1. n 很小 -> 可对整体图跑 Tarjan 得到所有桥
2. 对每条桥边 i，找让它"不再是桥"的最小区间
3. 转换为二维数点：每条桥边对包含它且不含破坏边的区间有贡献
4. 离线 BIT：树状数组维护区间贡献

核心代码（边ID版桥 BridgeEdge 即上文第4节，此处为完整求解框架）：

typedef unsigned long long ull;

// 树状数组 - 单点更新、区间查询 O(log n)
struct Fenwick {
    vector<ull> tree; int n;
    Fenwick(int _n) : n(_n) { tree.resize(n + 1); }
    void add(int x, ull v) {
        for (; x <= n; x += x & -x) tree[x] += v;
    }
    ull sum(int x) {
        ull res = 0;
        for (; x > 0; x -= x & -x) res += tree[x];
        return res;
    }
    ull query(int l, int r) { return sum(r) - sum(l - 1); }
};

// Tarjan 求桥 - 边从 1..m 编号（即上文 BridgeEdge）
struct Bridge {
    int n, timer = 0;
    vector<vector<pair<int,int>>> adj; // {to, edge_id}
    vector<int> dfn, low;
    vector<bool> isBridge; // isBridge[e] = 边e是否为桥

    Bridge(int _n, int m) : n(_n), adj(n + 1),
        dfn(n + 1), low(n + 1), isBridge(m + 1, false) {}

    void addEdge(int u, int v, int eid) {
        adj[u].push_back({v, eid});
        adj[v].push_back({u, eid});
    }

    void dfs(int u, int faEdge) {
        dfn[u] = low[u] = ++timer;
        for (auto [v, eid] : adj[u]) {
            if (eid == faEdge) continue;
            if (!dfn[v]) {
                dfs(v, eid);
                low[u] = min(low[u], low[v]);
                if (low[v] > dfn[u]) isBridge[eid] = true;
            } else {
                low[u] = min(low[u], dfn[v]);
            }
        }
    }

    void solve() {
        for (int i = 1; i <= n; i++)
            if (!dfn[i]) dfs(i, -1);
    }
};
*/
