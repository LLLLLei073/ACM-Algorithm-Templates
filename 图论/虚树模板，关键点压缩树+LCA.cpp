#include <bits/stdc++.h>
using namespace std;

/**
 * 虚树（Virtual Tree）
 *
 * 用途（牛客多校7 J 题 寂海余脉 等）：树上有少量"关键点"的查询，把关键点
 * 及其两两 LCA 提取出来建一棵压缩树（虚树），规模 O(k)，在上面做树形 DP。
 *
 * 前提条件：
 *   - 原树已建好 LCA（倍增/欧拉序+ST），dfs 序与深度已知；
 *   - 关键点编号合法、去重后按 dfs 序排序；
 *   - 虚树边权/信息需根据原树补充（如路径长度、路径最值等）。
 * 复杂度：建虚树 O(k log k)（含排序）；单次查询 O(k)。
 */

struct VirtualTree {
    int n;
    vector<vector<int>> adj;       // 原树
    vector<int> dfn, dep, fa;      // dfs序、深度、父亲
    vector<vector<int>> up;        // 倍增 LCA
    int LOG, timer;

    VirtualTree(int _n) : n(_n), adj(_n + 1), dfn(_n + 1), dep(_n + 1), fa(_n + 1), timer(0) {
        LOG = __lg(n) + 1;
        up.assign(n + 1, vector<int>(LOG));
    }

    void addEdge(int u, int v) { adj[u].push_back(v); adj[v].push_back(u); }

    void dfs(int u, int p) {
        dfn[u] = ++timer;
        fa[u] = p;
        dep[u] = dep[p] + 1;
        up[u][0] = p;
        for (int i = 1; i < LOG; i++)
            up[u][i] = up[up[u][i - 1]][i - 1];
        for (int v : adj[u])
            if (v != p) dfs(v, u);
    }

    void build(int root = 1) { dfs(root, 0); }

    int lca(int u, int v) {
        if (dep[u] < dep[v]) swap(u, v);
        int d = dep[u] - dep[v];
        for (int i = 0; i < LOG; i++)
            if (d >> i & 1) u = up[u][i];
        if (u == v) return u;
        for (int i = LOG - 1; i >= 0; i--)
            if (up[u][i] != up[v][i]) { u = up[u][i]; v = up[v][i]; }
        return up[u][0];
    }

    // 给定关键点集合 keys，构建虚树；返回虚树的邻接表（虚树边）
    // vtree[u] = {v, ...} 表示虚树中 u->v 的边
    // 调用后需手动清空 vtree 中用到的节点
    vector<vector<int>> vtree;
    vector<int> usedNodes;

    void buildVirtualTree(vector<int> keys) {
        sort(keys.begin(), keys.end(), [&](int a, int b) { return dfn[a] < dfn[b]; });
        keys.erase(unique(keys.begin(), keys.end()), keys.end());
        // 加入所有相邻 LCA
        vector<int> stk;
        vtree.assign(n + 1, {});
        usedNodes.clear();
        for (int i = 0; i + 1 < (int)keys.size(); i++)
            keys.push_back(lca(keys[i], keys[i + 1]));
        sort(keys.begin(), keys.end(), [&](int a, int b) { return dfn[a] < dfn[b]; });
        keys.erase(unique(keys.begin(), keys.end()), keys.end());

        for (int u : keys) {
            usedNodes.push_back(u);
            while (!stk.empty() && dep[stk.back()] >= dep[u]) {
                int v = stk.back();
                if (!stk.empty() && dep[stk.back()] > dep[u]) {
                    vtree[u].push_back(v);
                }
                stk.pop_back();
            }
            stk.push_back(u);
        }
        // 栈中剩余连边
        while (!stk.empty() && stk.back() != keys[0]) {
            int v = stk.back(); stk.pop_back();
            if (!stk.empty()) vtree[stk.back()].push_back(v);
        }
    }

    void clearVTree() {
        for (int u : usedNodes) vtree[u].clear();
        usedNodes.clear();
    }
};
