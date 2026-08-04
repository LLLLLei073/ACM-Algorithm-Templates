#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * Kruskal 重构树 (Kruskal Reconstruction Tree)
 * 把 Kruskal 合并过程建成一棵树, 将"图上路径最大边权"问题变成树上问题
 *
 * 建法:
 *   - 原图 n 个点作为叶子 (点权 0);
 *   - 边按权值升序做 Kruskal: 每次合并两个连通块 (根 u, 根 v), 新建虚点
 *     tot, 点权 = 当前边权 w, 令 u、v 成为 tot 的两个孩子;
 *   - 结果是一棵"大根堆"式树: 越往上点权越大。
 *
 * 关键性质 (原图为连通图时):
 *   - "从 u 到 v 路径上最小可能的最大边权" (瓶颈) = 重构树上 LCA(u, v) 的点权
 *     -> maxEdgeOnPath(u, v) = val[lca(u, v)]
 *   - "只走边权 ≤ w 的边, u 能到达的点集" = 重构树中 u 沿祖先跳,
 *     满足 val[祖先] ≤ w 的最高祖先的整棵子树
 *     -> findRootByWeight(u, w) 返回该祖先, 其子树即可达点集
 *   - 两点 "是否只用 ≤ w 的边可达" ⇔ LCA(u, v) 点权 ≤ w
 *
 * 同算法多用途:
 *   1) 图上任意两点最小瓶颈路径 / 最小化最大边权 (即 MST 上路径最大边)
 *   2) 边权限制下的连通块 / 可达性查询 (离线 + 重构树 + 子树统计)
 *   3) 配合树上启发式合并 / 线段树合并做"阈值受限"统计
 *
 * 复杂度: 排序 O(m log m) + 建树 O(m α(n)) + 倍增预处理 O((n+m) log n),
 *         单次 LCA / 询问 O(log n)。
 * 注意: 本模板针对连通图; 图不连通时重构树为多棵森林,
 *       跨连通块的 LCA/可达性无意义 (可对每个连通块单独建或加超级根)。
 * 前提条件：
 *   - 面向无向图，按边权升序建树；
 *   - 原图连通时，"路径上最大最小边权" = 重构树上两点 LCA 的点权；
 *   - 原图不连通时为森林，需分别处理（或加虚拟根）。
*/

struct KruskalTreeData {
    int n = 0;
    vector<array<int,3>> edges;
    vector<vector<int>> tree;
    vector<int> val;
    vector<int> parent;
    int tot = 0;
    int root = 0;
    static constexpr int LOG = 20;
    vector<array<int, LOG>> up;
    vector<int> depth;
    vector<int> dsu;
};

int kruskalFindDsu(KruskalTreeData& kd, int x) {
    return kd.dsu[x] == x ? x : kd.dsu[x] = kruskalFindDsu(kd, kd.dsu[x]);
}

void kruskalBuild(KruskalTreeData& kd, int n_, const vector<array<int,3>>& e) {
    kd.n = n_;
    kd.edges = e;
    sort(kd.edges.begin(), kd.edges.end());

    int maxNode = 2 * kd.n + 5;
    kd.tree.assign(maxNode, {});
    kd.val.assign(maxNode, 0);
    kd.parent.assign(maxNode, 0);
    kd.dsu.resize(maxNode);
    iota(kd.dsu.begin(), kd.dsu.end(), 0);
    kd.up.assign(maxNode, {});
    kd.depth.assign(maxNode, 0);

    kd.tot = kd.n;
    for (auto& [w, u, v] : kd.edges) {
        u = kruskalFindDsu(kd, u); v = kruskalFindDsu(kd, v);
        if (u == v) continue;
        ++kd.tot;
        kd.val[kd.tot] = w;
        kd.tree[kd.tot].push_back(u);
        kd.tree[kd.tot].push_back(v);
        kd.parent[u] = kd.parent[v] = kd.tot;
        kd.dsu[u] = kd.dsu[v] = kd.dsu[kd.tot] = kd.tot;
    }
    kd.root = kd.tot;

    for (int x = kd.tot; x >= 1; x--) {
        kd.up[x][0] = kd.parent[x];
        kd.depth[x] = kd.parent[x] ? kd.depth[kd.parent[x]] + 1 : 0;
    }
    for (int k = 1; k < KruskalTreeData::LOG; k++)
        for (int x = 1; x <= kd.tot; x++)
            kd.up[x][k] = kd.up[kd.up[x][k - 1]][k - 1];
}

int kruskalLca(KruskalTreeData& kd, int u, int v) {
    if (kd.depth[u] < kd.depth[v]) swap(u, v);
    int d = kd.depth[u] - kd.depth[v];
    for (int k = 0; k < KruskalTreeData::LOG; k++)
        if (d >> k & 1) u = kd.up[u][k];
    if (u == v) return u;
    for (int k = KruskalTreeData::LOG - 1; k >= 0; k--)
        if (kd.up[u][k] != kd.up[v][k]) {
            u = kd.up[u][k];
            v = kd.up[v][k];
        }
    return kd.up[u][0];
}

int kruskalMaxEdgeOnPath(KruskalTreeData& kd, int u, int v) {
    return kd.val[kruskalLca(kd, u, v)];
}

int kruskalFindRootByWeight(KruskalTreeData& kd, int u, int w) {
    for (int k = KruskalTreeData::LOG - 1; k >= 0; k--) {
        int a = kd.up[u][k];
        if (a && kd.val[a] <= w) u = a;
    }
    return u;
}

/**
 * 使用示例:
 *   int n, m; cin >> n >> m;
 *   vector<array<int,3>> edges(m);
 *   for (auto& [w, u, v] : edges) cin >> u >> v >> w;
 *   KruskalTreeData kd;
 *   kruskalBuild(kd, n, edges);
 *   cout << kruskalMaxEdgeOnPath(kd, 1, n) << '\n';
 *   int g = kruskalFindRootByWeight(kd, 1, w);
 *   // 可达点集 = g 的子树 (遍历 kd.tree[g])。
 */
