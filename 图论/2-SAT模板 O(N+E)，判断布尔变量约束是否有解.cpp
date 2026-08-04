#include <bits/stdc++.h>
using namespace std;

/**
 * ⚠ 同算法多用途: 本模板基于 Tarjan SCC(见 Tarjan算法 文件)实现，2-SAT 是 Tarjan SCC 的一种应用。
 * 2-SAT 模板 (2-Satisfiability)
 * 判断布尔变量约束是否有解
 * 建图: 每个变量 x 拆成两个点 (x 和 x+n)
 *   合取范式 (a ∨ b): 连边 ¬a->b, ¬b->a
 * 用 Tarjan SCC 判强连通分量: 若 x 与 ¬x 在同一 SCC 中则无解
 * 时间复杂度: O(N + E)
 * 参考题目: HDU3062
 * 前提条件：
 *   - 变量编号 1..n，拆成 2n 个节点；
 *   - 有解 ⟺ x 与 ¬x 不在同一 SCC（基于 Tarjan SCC）；
 *   - 适用于布尔变量的逻辑约束可满足性判定。
*/

struct TwoSATState {
    int n, timer, sccCnt;
    vector<vector<int>> adj;
    vector<int> dfn, low, belong;
    vector<bool> instk;
    stack<int> st;
};

void twoSatInit(TwoSATState& g, int n) {
    g.n = n; g.timer = 0; g.sccCnt = 0;
    g.adj.assign(2 * n + 1, {});
    g.dfn.assign(2 * n + 1, 0);
    g.low.assign(2 * n + 1, 0);
    g.belong.assign(2 * n + 1, 0);
    g.instk.assign(2 * n + 1, false);
    while (!g.st.empty()) g.st.pop();
}

int twoSatNotVar(TwoSATState& g, int x) {
    return x > g.n ? x - g.n : x + g.n;
}

// 添加约束 (a = valA) ∨ (b = valB)
// val 为 1 表示 true, 0 表示 false
void twoSatAddClause(TwoSATState& g, int a, bool valA, int b, bool valB) {
    // 变量编码: true -> i, false -> i+n
    a = valA ? a : a + g.n;
    b = valB ? b : b + g.n;
    // ¬a -> b
    g.adj[twoSatNotVar(g, a)].push_back(b);
    // ¬b -> a
    g.adj[twoSatNotVar(g, b)].push_back(a);
}

// 强制 a (即 ¬a -> a)
void twoSatSetTrue(TwoSATState& g, int a) {
    g.adj[twoSatNotVar(g, a)].push_back(a);
}

// a 和 b 不能同时为真 (即 ¬a ∨ ¬b)
void twoSatAddNAND(TwoSATState& g, int a, int b) {
    twoSatAddClause(g, a, 0, b, 0);
}

void twoSatDfs(TwoSATState& g, int u) {
    g.dfn[u] = g.low[u] = ++g.timer;
    g.st.push(u); g.instk[u] = true;
    for (int v : g.adj[u]) {
        if (!g.dfn[v]) {
            twoSatDfs(g, v);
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

// 返回是否有解
bool twoSatSolve(TwoSATState& g) {
    for (int i = 1; i <= 2 * g.n; i++)
        if (!g.dfn[i]) twoSatDfs(g, i);
    for (int i = 1; i <= g.n; i++)
        if (g.belong[i] == g.belong[i + g.n])
            return false; // 无解
    return true;
}

// 获取一组可行赋值 (solve() 返回 true 后才可调用)
vector<bool> twoSatGetAssignment(TwoSATState& g) {
    vector<bool> res(g.n + 1);
    for (int i = 1; i <= g.n; i++)
        res[i] = g.belong[i] < g.belong[i + g.n]; // 选拓扑序大的(SCC编号小的)
    return res;
}

// 使用示例:
// TwoSATState sat; twoSatInit(sat, 5);  // 5个变量
// twoSatAddClause(sat, 1, 1, 2, 0);  // x1=true 或 x2=false
// twoSatAddClause(sat, 2, 1, 3, 1);  // x2=true 或 x3=true
// if (twoSatSolve(sat)) {
//     auto ans = twoSatGetAssignment(sat);
// }
