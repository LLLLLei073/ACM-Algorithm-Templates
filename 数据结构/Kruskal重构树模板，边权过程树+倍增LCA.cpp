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
 *     → maxEdgeOnPath(u, v) = val[lca(u, v)]
 *   - "只走边权 ≤ w 的边, u 能到达的点集" = 重构树中 u 沿祖先跳,
 *     满足 val[祖先] ≤ w 的最高祖先的整棵子树
 *     → findRootByWeight(u, w) 返回该祖先, 其子树即可达点集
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
struct KruskalTree {
    int n;                          // 原图点数
    vector<array<int,3>> edges;     // 边集 {w, u, v} (w 为边权)
    vector<vector<int>> tree;       // 重构树邻接表 (1-indexed, 含虚点)
    vector<int> val;                // 点权: 原叶子为 0, 虚点为边权
    vector<int> parent;             // 重构树父亲
    int tot;                        // 当前节点总数 (虚点从 n+1 开始)
    int root;                       // 重构树根 (连通图下 = 最后建立的虚点)

    static constexpr int LOG = 20;  // 2^20 覆盖 5e5 量级; 更大 N 时调大
    vector<array<int, LOG>> up;     // up[x][k]: x 的 2^k 级祖先
    vector<int> depth;
    vector<int> dsu;                // 建树用的并查集

    int findDsu(int x) {
        return dsu[x] == x ? x : dsu[x] = findDsu(dsu[x]);
    }

    // 建树: n 个原图点 + 边集 e
    void build(int n_, const vector<array<int,3>>& e) {
        n = n_;
        edges = e;
        sort(edges.begin(), edges.end());        // 按边权升序 → 大根重构树

        int maxNode = 2 * n + 5;                 // 重构树节点数 ≤ 2n-1
        tree.assign(maxNode, {});
        val.assign(maxNode, 0);
        parent.assign(maxNode, 0);
        dsu.resize(maxNode);
        iota(dsu.begin(), dsu.end(), 0);
        up.assign(maxNode, {});
        depth.assign(maxNode, 0);

        tot = n;
        for (auto& [w, u, v] : edges) {
            u = findDsu(u); v = findDsu(v);
            if (u == v) continue;
            ++tot;
            val[tot] = w;                        // 虚点点权 = 当前边权
            tree[tot].push_back(u);
            tree[tot].push_back(v);
            parent[u] = parent[v] = tot;         // u、v 成为 tot 的孩子
            dsu[u] = dsu[v] = dsu[tot] = tot;    // 连通块代表点更新为虚点
        }
        root = tot;

        // 倍增: 父节点标号恒大于子节点, 从大到小递推 depth
        for (int x = tot; x >= 1; x--) {
            up[x][0] = parent[x];
            depth[x] = parent[x] ? depth[parent[x]] + 1 : 0;
        }
        for (int k = 1; k < LOG; k++)
            for (int x = 1; x <= tot; x++)
                up[x][k] = up[up[x][k - 1]][k - 1];
    }

    // 重构树上 LCA (倍增)
    int lca(int u, int v) {
        if (depth[u] < depth[v]) swap(u, v);
        int d = depth[u] - depth[v];
        for (int k = 0; k < LOG; k++)
            if (d >> k & 1) u = up[u][k];
        if (u == v) return u;
        for (int k = LOG - 1; k >= 0; k--)
            if (up[u][k] != up[v][k]) {
                u = up[u][k];
                v = up[v][k];
            }
        return up[u][0];
    }

    // u→v 路径上最小可能的最大边权 (瓶颈)
    int maxEdgeOnPath(int u, int v) {
        return val[lca(u, v)];
    }

    // 只走边权 ≤ w 的边, u 能到达的"最高祖先" (该祖先的子树即可达点集)
    int findRootByWeight(int u, int w) {
        for (int k = LOG - 1; k >= 0; k--) {
            int a = up[u][k];
            if (a && val[a] <= w) u = a;
        }
        return u;
    }
};

/**
 * 使用示例:
 *   int n, m; cin >> n >> m;
 *   vector<array<int,3>> edges(m);
 *   for (auto& [w, u, v] : edges) cin >> u >> v >> w;
 *   KruskalTree kt;
 *   kt.build(n, edges);
 *   cout << kt.maxEdgeOnPath(1, n) << '\n';          // 最小瓶颈
 *   int g = kt.findRootByWeight(1, w);               // 阈值 ≤ w 可达代表点
 *   // 可达点集 = g 的子树 (遍历 kt.tree[g])。
 */
