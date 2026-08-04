#include <bits/stdc++.h>
using namespace std;
typedef long long ll;
const ll INF = 1e18;

/**
 * Dinic 最大流算法
 * 时间复杂度: O(V^2 * E)，实际通常很快
 * 前提条件：
 *   - 节点编号 1..n，容量/流量用 ll；
 *   - Dinic 依赖反向边（模板内置 addEdge 会建）；
 *   - MCMF 要求图上无负权圈，反向边 cost 取负；
 *   - 匈牙利：左部节点各自连向可匹配的右部节点。
*/

// ============ Dinic 最大流 ============
struct DinicEdge {
    int to, rev;
    ll cap;
};

struct DinicState {
    int n;
    vector<vector<DinicEdge>> adj;
    vector<int> level, ptr;
};

void dinicInit(DinicState& g, int n) {
    g.n = n;
    g.adj.assign(n + 1, {});
    g.level.assign(n + 1, 0);
    g.ptr.assign(n + 1, 0);
}

void dinicAddEdge(DinicState& g, int u, int v, ll cap) {
    g.adj[u].push_back({v, (int)g.adj[v].size(), cap});
    g.adj[v].push_back({u, (int)g.adj[u].size() - 1, 0}); // 反向边
}

// 添加无向边(两个方向各cap)
void dinicAddUndirectedEdge(DinicState& g, int u, int v, ll cap) {
    g.adj[u].push_back({v, (int)g.adj[v].size(), cap});
    g.adj[v].push_back({u, (int)g.adj[u].size() - 1, cap});
}

bool dinicBfs(DinicState& g, int src, int sink) {
    fill(g.level.begin(), g.level.end(), -1);
    queue<int> q;
    g.level[src] = 0;
    q.push(src);
    while (!q.empty()) {
        int u = q.front(); q.pop();
        for (auto& e : g.adj[u]) {
            if (e.cap > 0 && g.level[e.to] == -1) {
                g.level[e.to] = g.level[u] + 1;
                q.push(e.to);
            }
        }
    }
    return g.level[sink] != -1;
}

ll dinicDfs(DinicState& g, int u, int sink, ll flow) {
    if (u == sink) return flow;
    for (int& i = g.ptr[u]; i < (int)g.adj[u].size(); i++) {
        auto& e = g.adj[u][i];
        if (e.cap > 0 && g.level[e.to] == g.level[u] + 1) {
            ll pushed = dinicDfs(g, e.to, sink, min(flow, e.cap));
            if (pushed > 0) {
                e.cap -= pushed;
                g.adj[e.to][e.rev].cap += pushed;
                return pushed;
            }
        }
    }
    return 0;
}

ll dinicMaxFlow(DinicState& g, int src, int sink) {
    ll flow = 0;
    while (dinicBfs(g, src, sink)) {
        fill(g.ptr.begin(), g.ptr.end(), 0);
        while (ll pushed = dinicDfs(g, src, sink, INF))
            flow += pushed;
    }
    return flow;
}

// ============ MCMF 最小费用最大流 ============
/**
 * 最小费用最大流 (MCMF) - SPFA版
 */
struct MCMFEdge {
    int to, rev;
    ll cap, cost;
};

struct MCMFState {
    int n;
    vector<vector<MCMFEdge>> adj;
};

void mcmfInit(MCMFState& g, int n) {
    g.n = n;
    g.adj.assign(n + 1, {});
}

void mcmfAddEdge(MCMFState& g, int u, int v, ll cap, ll cost) {
    g.adj[u].push_back({v, (int)g.adj[v].size(), cap, cost});
    g.adj[v].push_back({u, (int)g.adj[u].size() - 1, 0, -cost});
}

// 返回 {最大流量, 最小费用}
pair<ll, ll> mcmfMinCostMaxFlow(MCMFState& g, int src, int sink) {
    ll flow = 0, cost = 0;
    vector<ll> dist(g.n + 1);
    vector<int> preV(g.n + 1), preE(g.n + 1);
    vector<bool> inq(g.n + 1);

    while (true) {
        fill(dist.begin(), dist.end(), INF);
        fill(inq.begin(), inq.end(), false);
        dist[src] = 0;
        queue<int> q;
        q.push(src);
        inq[src] = true;

        while (!q.empty()) {
            int u = q.front(); q.pop();
            inq[u] = false;
            for (int i = 0; i < (int)g.adj[u].size(); i++) {
                auto& e = g.adj[u][i];
                if (e.cap > 0 && dist[e.to] > dist[u] + e.cost) {
                    dist[e.to] = dist[u] + e.cost;
                    preV[e.to] = u;
                    preE[e.to] = i;
                    if (!inq[e.to]) {
                        q.push(e.to);
                        inq[e.to] = true;
                    }
                }
            }
        }

        if (dist[sink] == INF) break; // 无法增广

        ll pushed = INF;
        for (int v = sink; v != src; v = preV[v])
            pushed = min(pushed, g.adj[preV[v]][preE[v]].cap);

        for (int v = sink; v != src; v = preV[v]) {
            auto& e = g.adj[preV[v]][preE[v]];
            e.cap -= pushed;
            g.adj[v][e.rev].cap += pushed;
        }

        flow += pushed;
        cost += pushed * dist[sink];
    }
    return {flow, cost};
}

// ============ 匈牙利二分图匹配 ============
/**
 * 二分图最大匹配 - 匈牙利算法
 * 时间复杂度: O(VE)
 */
struct HungarianState {
    int n, m; // 左部点数, 右部点数
    vector<vector<int>> adj;
    vector<int> match;
    vector<bool> vis;
};

void hungarianInit(HungarianState& g, int n, int m) {
    g.n = n; g.m = m;
    g.adj.assign(n + 1, {});
    g.match.assign(m + 1, 0);
    g.vis.assign(m + 1, false);
}

void hungarianAddEdge(HungarianState& g, int u, int v) {
    g.adj[u].push_back(v);
}

bool hungarianDfs(HungarianState& g, int u) {
    for (int v : g.adj[u]) {
        if (g.vis[v]) continue;
        g.vis[v] = true;
        if (!g.match[v] || hungarianDfs(g, g.match[v])) {
            g.match[v] = u;
            return true;
        }
    }
    return false;
}

int hungarianSolve(HungarianState& g) {
    int res = 0;
    for (int i = 1; i <= g.n; i++) {
        fill(g.vis.begin(), g.vis.end(), false);
        if (hungarianDfs(g, i)) res++;
    }
    return res;
}

/**
 * 二分图最大匹配 - Dinic (跑得更快)
 * 直接使用上面的Dinic，建立二分图: S->左部->右部->T
 */

// ============================================================================
// 应用示例: 最大权闭合子图 (Maximum Weight Closure) - 最小割建模
// ============================================================================
/**
 * 要点：
 *   "选 A 就必须选 B"（依赖关系 A->B）-> 求收益最大的闭合点集。
 *   最小割建模：
 *     - 超源点 S(0) -> 正权点 i，容量 = w[i]
 *     - 负权点 i -> 超汇点 T(n+1)，容量 = −w[i]
 *     - 依赖边 A->B，容量 = INF（保证依赖不被割断：选A不选B会被切一条INF边，不可行）
 *   答案 = 正权和 − 最小割(S, T)
 *
 * 复杂度：一次 Dinic（O(V^2 * E)，实际通常很快）
 * 参考：HDU3879、洛谷 P3410（传照片）等。
 */
ll maxWeightClosure(int n, const vector<ll>& w, const vector<pair<int,int>>& dep) {
    // 点编号 1..n；超源 0，超汇 n+1
    int S = 0, T = n + 1;
    DinicState din; dinicInit(din, n + 2);
    ll posSum = 0;
    for (int i = 1; i <= n; i++) {
        if (w[i] > 0) {
            dinicAddEdge(din, S, i, w[i]);   // 正权点连源
            posSum += w[i];
        } else if (w[i] < 0) {
            dinicAddEdge(din, i, T, -w[i]);  // 负权点连汇
        }
    }
    for (auto [u, v] : dep)
        dinicAddEdge(din, u, v, INF);        // 依赖 u->v：选了 u 必须选 v
    return posSum - dinicMaxFlow(din, S, T);
}
