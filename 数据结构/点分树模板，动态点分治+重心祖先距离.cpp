#include <bits/stdc++.h>
using namespace std;

/**
 * 点分树（Centroid Decomposition Tree / 动态点分治）
 *
 * 用途（杭电多校5 K 题 树形广播 等）：对树上所有点，以每个"重心祖先"为枢纽维护
 * 距离轴上的信息；一次修改/查询经过 O(log n) 个重心，配合线段树/可持久化结构
 * 支持"距离约束"类动态问题（如 覆盖距离 ≤ r、区间覆盖取最新）。
 *
 * 核心：把原树按重心递归拆分。每个原树节点 u 在 O(log n) 个重心上有记录
 *   anc[u]     ：u 的所有重心祖先（含 u 所在最小子树的重心……自底向上到根重心）；
 *   ancDist[u] ：u 到各重心祖先的距离；
 *   branch[u]  ：u 相对各重心属于哪一个"分支子树"（u 恰为该重心时为 -1），
 *                用于查询时排除与 u 同分支的伪候选。
 *
 * 前提条件：
 *   - 输入为树（n 个点，无重边，编号 1..n）；
 *   - 空间 O(n log n)（anc/ancDist/branch 各存 n log n 个 int）。
 * 复杂度：建树 O(n log n)。
 */

struct CentroidDecompData {
    int n;
    vector<vector<int>> adj;
    vector<int> sz, dead, cdParent;
    vector<vector<int>> anc, ancDist, branch;
};

void cdInit(CentroidDecompData& cd, int _n) {
    cd.n = _n;
    cd.adj.assign(_n + 1, {});
    cd.sz.assign(_n + 1, 0);
    cd.dead.assign(_n + 1, 0);
    cd.cdParent.assign(_n + 1, 0);
    cd.anc.assign(_n + 1, {});
    cd.ancDist.assign(_n + 1, {});
    cd.branch.assign(_n + 1, {});
}

void cdAddEdge(CentroidDecompData& cd, int u, int v) {
    cd.adj[u].push_back(v);
    cd.adj[v].push_back(u);
}

void cdDfsSize(CentroidDecompData& cd, int u, int p) {
    cd.sz[u] = 1;
    for (int v : cd.adj[u]) if (v != p && !cd.dead[v]) { cdDfsSize(cd, v, u); cd.sz[u] += cd.sz[v]; }
}

int cdFindCentroid(CentroidDecompData& cd, int u, int p, int total) {
    for (int v : cd.adj[u])
        if (v != p && !cd.dead[v] && cd.sz[v] * 2 > total)
            return cdFindCentroid(cd, v, u, total);
    return u;
}

void cdCollect(CentroidDecompData& cd, int u, int p, int c, int d, int br) {
    cd.anc[u].push_back(c); cd.ancDist[u].push_back(d); cd.branch[u].push_back(br);
    for (int v : cd.adj[u]) if (v != p && !cd.dead[v]) cdCollect(cd, v, u, c, d + 1, br);
}

int cdDecompose(CentroidDecompData& cd, int u) {
    cdDfsSize(cd, u, -1);
    int c = cdFindCentroid(cd, u, -1, cd.sz[u]);
    cd.dead[c] = 1;
    cd.anc[c].push_back(c); cd.ancDist[c].push_back(0); cd.branch[c].push_back(-1);
    for (int v : cd.adj[c]) if (!cd.dead[v]) cdCollect(cd, v, c, c, 1, v);
    for (int v : cd.adj[c]) if (!cd.dead[v]) cd.cdParent[cdDecompose(cd, v)] = c;
    return c;
}

int cdBuild(CentroidDecompData& cd, int root = 1) {
    int r = cdDecompose(cd, root);
    cd.cdParent[r] = 0;
    return r;
}
