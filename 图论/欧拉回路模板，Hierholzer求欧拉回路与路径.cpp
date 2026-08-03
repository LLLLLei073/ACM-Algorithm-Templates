#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * 欧拉回路 / 欧拉路径 — Hierholzer 算法 — 同算法多用途
 *
 * 判定（图需忽略孤立点后连通）：
 *   无向图：奇度点 0 个 → 存在欧拉回路；奇度点恰 2 个 → 存在欧拉路径（起点=其中一个奇度点）。
 *   有向图：所有点 入度=出度 → 存在欧拉回路；
 *           恰一个点 出度=入度+1（起点）、恰一个点 入度=出度+1（终点）→ 存在欧拉路径。
 *
 * 求法：Hierholzer —— DFS 沿边推进，用邻接表头指针 head[] 跳过已用完的边，
 * 再用 used[edgeId] 按边编号去重，可正确处理重边/平行边（同端点多条边各只走一次）。
 * 遍历到死胡同后把点"逆序压入" path，最后 reverse 即得正序路径。
 *
 * 复杂度：O(V + E)
 * 用途：恢复排列/顺序（如 26省赛 N5-C：每张卡片两端印有数字，数字为点、卡片为边，
 *       求一条欧拉路径即可还原卡片的排列顺序）；单词接龙、数独、一笔画等。
 * 前提条件：
 *   - 忽略孤立点后图须连通；
 *   - 无向图：所有点度数为偶（回路）/ 恰 2 个奇度点（路径）；
 *   - 有向图：所有点入度=出度（回路）/ 恰一个出度多 1、一个入度多 1（路径）；
 *   - 按边 id 存边以正确处理重边。
*/

struct Euler {
    int n;
    vector<vector<pair<int,int>>> adj; // {to, edgeId}
    vector<int> head;                  // 邻接表头指针：跳过已用边
    vector<bool> used;                 // used[eid] 该边是否已走
    vector<int> path;                  // 逆序存储，最后 reverse

    Euler(int _n, int m = 0) : n(_n), adj(_n + 1),
        head(_n + 1, 0), used(m + 1, false) {}

    void addEdge(int u, int v, int eid) {          // 无向边（存两个方向，共用 eid）
        adj[u].push_back({v, eid});
        adj[v].push_back({u, eid});
    }

    void addDirectedEdge(int u, int v, int eid) {  // 有向边
        adj[u].push_back({v, eid});
    }

    // 是否存在欧拉回路/欧拉路径（忽略孤立点后需连通）
    bool hasPath(bool directed) {
        return findStart(directed) != -1;
    }

    // 求一条欧拉回路/路径，返回正序点序列；不存在则返回空。
    // directed: 有向图传 true；start: 起点，-1 自动选择。
    vector<int> eulerPath(bool directed, int start = -1) {
        int m = 0;
        for (int u = 1; u <= n; u++) m += (int)adj[u].size();
        if (!directed) m /= 2; // 无向边两个方向算一条

        if (start == -1) start = findStart(directed);
        if (start == -1) return {};

        path.clear();
        fill(used.begin(), used.end(), false);
        fill(head.begin(), head.end(), 0);
        hierholzer(start);
        reverse(path.begin(), path.end());

        if ((int)path.size() != m + 1) return {}; // 边没走完：无欧拉回路/路径
        return path;
    }

    // 自动确定起点；返回 -1 表示不存在。有回路时返回任意有边点。
    int findStart(bool directed) {
        int first = -1;
        for (int u = 1; u <= n; u++)
            if (!adj[u].empty()) { first = u; break; }
        if (first == -1) return -1;
        if (!connected(directed, first)) return -1;

        if (!directed) {
            int odd = 0, oddNode = -1;
            for (int u = 1; u <= n; u++) {
                if (adj[u].empty()) continue;
                if ((int)adj[u].size() & 1) { odd++; oddNode = u; }
            }
            if (odd == 0) return first;     // 欧拉回路：任意起点
            if (odd == 2) return oddNode;   // 欧拉路径：从奇度点出发
            return -1;
        } else {
            vector<int> in(n + 1, 0), out(n + 1, 0);
            for (int u = 1; u <= n; u++) {
                out[u] = (int)adj[u].size();
                for (auto [v, id] : adj[u]) in[v]++;
            }
            int st = -1, en = -1;
            for (int u = 1; u <= n; u++) {
                if (in[u] == out[u]) continue;
                if (out[u] == in[u] + 1) { if (st != -1) return -1; st = u; }
                else if (in[u] == out[u] + 1) { if (en != -1) return -1; en = u; }
                else return -1;
            }
            if (st == -1 && en == -1) return first; // 欧拉回路
            if (st != -1 && en != -1) return st;    // 欧拉路径：从出度多1的点出发
            return -1;
        }
    }

private:
    void hierholzer(int u) {
        // head 指针：每个点的邻接表只扫描一次
        for (int &i = head[u]; i < (int)adj[u].size(); i++) {
            auto [v, id] = adj[u][i];
            if (used[id]) continue;
            used[id] = true;
            hierholzer(v);
        }
        path.push_back(u); // 逆序压入
    }

    // 弱连通性检查（忽略孤立点）
    bool connected(bool directed, int s) {
        vector<bool> vis(n + 1, false);
        queue<int> q; q.push(s); vis[s] = true;
        while (!q.empty()) {
            int u = q.front(); q.pop();
            for (auto [v, id] : adj[u]) if (!vis[v]) { vis[v] = true; q.push(v); }
        }
        for (int u = 1; u <= n; u++)
            if (!adj[u].empty() && !vis[u]) return false;
        return true;
    }
};
