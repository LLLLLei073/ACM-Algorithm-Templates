#include <bits/stdc++.h>
using namespace std;

/**
 * ***26summer第I题 - 拼好题（青蛙跳跃+边定向）***
 * ★ 未解决：定向后"发散性"（反射群/Coxeter 结构）判定未完成，orientEdges 的调整逻辑为空，仅思路笔记。
 * 题目：n只青蛙在数轴上，朋友关系构成简单连通无向图。
 *       必须为每条边定向使每个顶点有至少一条出边。
 *       每只青蛙选一条出边指向的青蛙作为目标。
 *       每时刻所有青蛙同时跳跃到关于目标的对称点。
 *       要求无论青蛙如何选择目标，每只青蛙都能距离初始位置任意远。
 *       Σn, Σm ≤ 2e5
 *
 * 算法：图论 / 定向 / 对称性分析
 *
 * 核心思路：
 * - 跳跃操作：i跳到关于j的对称点 → 新位置 = 2*x_j - x_i
 * - 这是线性变换，涉及坐标的反射
 * - "距离初始位置任意远"要求系统有发散性质
 * - 关键条件：图必须可以定向为functional graph
 *   (每个点恰好一条出边 → 每个点有出度≥1)
 *
 * 定向条件分析：
 * - "每个顶点都有至少一条出边" → 图的定向必须有最小出度≥1
 * - 这等价于图的每个连通分量有环（否则边不够）
 * - 连通图的m ≥ n，总是可以做此定向的
 * - 但需要额外约束使青蛙发散
 *
 * 发散条件：
 * - 如果目标图有长度>1的环，则青蛙位置趋于发散
 * - 如果目标图形成2-环（互相指向），距离保持有界
 * - 需要避免"目标对"形成的不动点
 *
 * 算法步骤：
 * 1. 对每个连通分量，生成DFS树
 * 2. 将树边从父→子定向
 * 3. 返祖边/非树边反向(子→祖先)以创建环
 * 4. 保证所有点出度≥1且图中存在需要的结构
 * 前提条件（★ 未解决草稿）：
 *   - 定向使每点出度≥1 的思路已给，但"发散性（反射群/Coxeter）"判定未完成；
 *   - 代码不保证正确，勿直接用于提交。
*/

vector<pair<int,int>> orientEdges(int n, const vector<pair<int,int>>& edges,
                                   const vector<int>& m_adj) {
    // 构建邻接表
    vector<vector<int>> adj(n + 1);
    for (auto [u, v] : edges) {
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    // DFS树定向
    vector<bool> vis(n + 1, false);
    vector<pair<int,int>> directed;

    function<void(int, int)> dfs = [&](int u, int parent) {
        vis[u] = true;
        for (int v : adj[u]) {
            if (v == parent) continue;
            if (!vis[v]) {
                // 树边: u → v
                directed.push_back({u, v});
                dfs(v, u);
            } else if (vis[v]) {
                // 返祖边: v → u (创建环)
                // 需要去重
                directed.push_back({v, u});
            }
        }
    };

    dfs(1, 0);

    // 检查每个点是否有出边
    vector<int> outDeg(n + 1, 0);
    for (auto [u, v] : directed) outDeg[u]++;

    // 如果有出度为0的点且存在未使用的边方向可调整
    for (auto [u, v] : edges) {
        if (outDeg[u] == 0) {
            // 翻转某条涉及u的边
            // ...调整逻辑
        }
    }

    return directed;
}

/**
 * 发散性的充分条件：
 * - 定向后的图中存在长度≥3的有向环
 * - 或者存在两个不相交的有向环
 * - 跳跃操作关于环上点反射时，坐标趋于无穷
 *
 * 数学原理：反射群。如果定向图包含Coxeter群
 * 的生成元，则迭代反射导致发散。
 */
