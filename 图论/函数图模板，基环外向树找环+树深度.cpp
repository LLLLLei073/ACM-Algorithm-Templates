#include <bits/stdc++.h>
using namespace std;

/**
 * 函数图（Functional Graph / 基环外向树）— 每个点恰有一条出边
 *
 * 用途（杭电多校5 I 题 自乘 等）：数组 a 可看成函数 f(i)=a[i]，f 的迭代（自乘）对应
 * 函数图上的跳跃。每个连通块 = 一个有向环 + 若干棵指向环的树。
 *
 * 提供：
 *   - 拓扑剪枝找环（indegree 归零法）：onCycle[] 标记环上点；
 *   - 每个点所属环编号、在环上的位置、环的节点表；
 *   - 到环的距离 distToCycle[u]（树点），可配合倍增做任意 k 次迭代。
 *
 * 前提条件：
 *   - 1..n，每个点出度为 1（to[u] ∈ [1,n]）；
 *   - 节点编号从 1 开始。
 * 复杂度：O(n)。
 */

struct FunctionalGraph {
    int n;
    vector<int> to;          // to[u] = u 的出边目标
    vector<int> cycId;       // 所在环编号（树点也归到其入环的环）
    vector<int> posOnCycle;  // 环上从"环代表元"开始的位置
    vector<int> distToCycle; // 树点：到环的距离；环点：0
    vector<vector<int>> cycles; // cycles[c] = 第 c 个环的节点（按环序）

    FunctionalGraph(int _n) : n(_n), to(_n + 1), cycId(_n + 1, -1),
        posOnCycle(_n + 1, -1), distToCycle(_n + 1, 0) {}

    void build() {
        vector<int> indeg(n + 1, 0);
        for (int u = 1; u <= n; u++) indeg[to[u]]++;
        vector<char> onCycle(n + 1, 1);
        queue<int> q;
        for (int u = 1; u <= n; u++) if (indeg[u] == 0) q.push(u);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            onCycle[u] = 0;
            if (--indeg[to[u]] == 0) q.push(to[u]);
        }
        // 环上点按顺序编号
        cycles.clear();
        vector<char> vis(n + 1, 0);
        for (int s = 1; s <= n; s++) {
            if (!onCycle[s] || vis[s]) continue;
            int cid = cycles.size();
            int cur = s;
            vector<int> cyc;
            int pos = 0;
            while (!vis[cur]) {
                vis[cur] = 1;
                cycId[cur] = cid; posOnCycle[cur] = pos++;
                cyc.push_back(cur);
                cur = to[cur];
            }
            cycles.push_back(cyc);
        }
        // 树点的 distToCycle 与 cycId：从环向外 BFS/DFS
        // 反向建图
        vector<vector<int>> radj(n + 1);
        for (int u = 1; u <= n; u++) radj[to[u]].push_back(u);
        queue<int> bq;
        for (int c = 0; c < (int)cycles.size(); c++)
            for (int x : cycles[c]) bq.push(x);
        while (!bq.empty()) {
            int u = bq.front(); bq.pop();
            for (int v : radj[u]) {
                if (cycId[v] != -1) continue; // 已在环
                cycId[v] = cycId[u];
                distToCycle[v] = distToCycle[u] + 1;
                bq.push(v);
            }
        }
    }
};
