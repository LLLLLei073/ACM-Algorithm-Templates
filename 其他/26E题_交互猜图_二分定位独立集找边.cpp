#include <bits/stdc++.h>
using namespace std;

/**
 * ***26省赛第E题 - 交互猜图，判断独立集找边***
 * 题目：交互题。每轮询问一个顶点集S是否为独立集(无内部边)。
 *       用 ≤ n + m(2 + ceil(log2 n)) 次询问找出所有边。
 *       n ≤ 500, 图是自适应的。
 *
 * ★ 未解决：正确解法需维护"真正独立(而非仅无已知边)"的候选集合，否则
 *   候选内部隐藏的未知边会污染询问结果。本文件保留思路笔记，尚未给出
 *   满足询问预算的正确实现，请勿直接用于提交。
 *
 * 算法思路（二分/分治定位每条边）：
 * - 关键难点：被询问的集合必须保证内部确实无边，否则"非独立"可能是
 *   集合内部的未知边造成的，而不是与锚点的边。
 * - 可行路线一：递减处理顶点，用已知边对已处理顶点做贪心着色，
 *   使每个颜色类真正独立；对每个颜色类 K 用二分找 v 的邻居
 *   （ask({v}∪K前缀) 为假 ⟺ v 有边进入该前缀）。
 * - 可行路线二：递归 solve(S)，先确保 S 内部边全部被找到，再把 S
 *   划分成独立类处理跨边。总询问量需控制在 O(m log n)。
 * 前提条件（★ 未解决草稿）：
 *   - 正确做法需保证被询问集合内部真正独立，否则内部未知边会污染结果；
 *   - 询问预算 n + m(2+log n)，本文件仅思路笔记，勿直接提交。
*/

// 交互框架 (需要根据实际交互库调整)
// 每次询问: ? k v1 v2 ... vk → 返回1(独立集)或0(不是)
// 回答: ! m u1 v1 u2 v2 ... um vm

// 伪代码模板:
/*
int n; cin >> n;

// 策略: 对每个点 i, 找出它和 i+1..n 中的哪些点有边
vector<pair<int,int>> edges;

vector<int> candidates;
for (int j = 1; j <= n; j++) candidates.push_back(j);

for (int i = 1; i <= n; i++) {
    // 二分找 i 的所有大于它的邻居
    int lo = i + 1, hi = n;
    while (lo <= hi) {
        // 询问 {i} ∪ {lo..mid}
        int mid = (lo + hi) / 2;
        vector<int> query = {i};
        for (int x = lo; x <= mid; x++) query.push_back(x);
        // ask(query) ...
        bool hasEdge = !ask(query);
        if (hasEdge) {
            // 收缩找具体边
            // ...
            edges.push_back({i, mid});
        }
        lo = mid + 1;
    }
}
*/
