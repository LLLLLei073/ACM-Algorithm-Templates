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

struct CentroidDecomp {
    int n;
    vector<vector<int>> adj;
    vector<int> sz, dead, cdParent;
    vector<vector<int>> anc, ancDist, branch;

    CentroidDecomp(int _n) : n(_n), adj(_n + 1), sz(_n + 1), dead(_n + 1, 0),
        cdParent(_n + 1, 0), anc(_n + 1), ancDist(_n + 1), branch(_n + 1) {}

    void addEdge(int u, int v) { adj[u].push_back(v); adj[v].push_back(u); }

    void dfsSize(int u, int p) {
        sz[u] = 1;
        for (int v : adj[u]) if (v != p && !dead[v]) { dfsSize(v, u); sz[u] += sz[v]; }
    }
    int findCentroid(int u, int p, int total) {
        for (int v : adj[u])
            if (v != p && !dead[v] && sz[v] * 2 > total)
                return findCentroid(v, u, total);
        return u;
    }
    // 把子树挂到重心 c 下：记录 (c, dist, 分支id=br)
    void collect(int u, int p, int c, int d, int br) {
        anc[u].push_back(c); ancDist[u].push_back(d); branch[u].push_back(br);
        for (int v : adj[u]) if (v != p && !dead[v]) collect(v, u, c, d + 1, br);
    }
    int decompose(int u) {
        dfsSize(u, -1);
        int c = findCentroid(u, -1, sz[u]);
        dead[c] = 1;
        anc[c].push_back(c); ancDist[c].push_back(0); branch[c].push_back(-1);
        for (int v : adj[c]) if (!dead[v]) collect(v, c, c, 1, v);
        for (int v : adj[c]) if (!dead[v]) cdParent[decompose(v)] = c;
        return c;
    }
    int build(int root = 1) {
        int r = decompose(root);
        cdParent[r] = 0;
        return r;
    }
};
