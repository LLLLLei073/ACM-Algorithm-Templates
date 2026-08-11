#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * 带符号带权并查集 — 求解"和约束"方程组 x_i + x_j = 2c（在线一致性判定）
 *
 * 问题背景（杭电多校7 K 题 今晚吃电脑配件）：
 *   n 个实数变量 x_1..x_n（可为负），逐个给出测量 x_i + x_j = 2c，
 *   判断该测量与之前被保留的测量是否可同时成立（存在一组实数解）；
 *   成立则保留（加入约束），否则丢弃。
 *
 * 与"差约束"带权并查集（x_i - x_j = d，见 数据结构/并查集模板 WeightedDSU）不同，
 * 这里是"和约束"，合并时带符号系数 s ∈ {+1,-1}：
 *   维护 val[x] = s[x] * val[根] + off[x]。
 *
 * 精度处理：因所有约束 RHS 恒为偶数(2c)、系数 ±1，各根的值恒为整数或半整数，
 *   故存 t = 2·val（恒整数，ll 足够），比较全部用整数精确判断。
 *
 * 前提条件：
 *   - 变量编号 1..n；约束 x_i + x_j = 2c（RHS 为偶数）；
 *   - 实数解允许为负；每个连通分量的根值可能被约束固定，需记录。
 * 复杂度：均摊 O(n·α(n))。
 */

struct SignedWeightedDSU {
    int n;
    vector<int> fa, sgn;      // sgn[x] ∈ {+1,-1}：val[x] = sgn[x]*val[fa[x]] + off[x]
    vector<ll> off;
    vector<char> has;         // 根的值是否已被固定（仅对根有效）
    vector<ll> tv;            // 固定的 t = 2*val[根]

    SignedWeightedDSU(int _n) : n(_n), fa(_n + 1), sgn(_n + 1, 1), off(_n + 1, 0),
        has(_n + 1, 0), tv(_n + 1, 0) {
        iota(fa.begin(), fa.end(), 0);
    }

    // 返回 (根, s, b)：val[x] = s * val[根] + b；路径压缩
    tuple<int, int, ll> find(int x) {
        if (fa[x] == x) return {x, 1, 0};
        auto [r, s, b] = find(fa[x]);
        int ns = sgn[x] * s;
        ll nb = sgn[x] * b + off[x];
        fa[x] = r; sgn[x] = ns; off[x] = nb;
        return {r, ns, nb};
    }

    // 加入约束 val[a] + val[b] = 2c。可同时成立则合并并返回 true；否则返回 false 且不改结构。
    bool add(ll a, ll b, ll c) {
        auto [ra, sa, ba] = find(a);
        auto [rb, sb, bb] = find(b);
        // val[a] = sa*val[ra]+ba, val[b] = sb*val[rb]+bb; 约束 sa*val[ra]+ba+sb*val[rb]+bb = 2c

        if (ra == rb) {
            if (sa + sb == 0) return (ba + bb == 2 * c); // 与根值无关
            ll t = (2 * c - ba - bb) * ((sa + sb) > 0 ? 1 : -1); // t=2*val[ra]，±(2c-ba-bb)
            if (!has[ra]) { has[ra] = 1; tv[ra] = t; return true; }
            return tv[ra] == t;
        }

        // 合并：把 rb 挂到 ra。由 sb*val[rb]+bb = 2c - sa*val[ra] - ba 得
        //   val[rb] = (-sa*sb)*val[ra] + (2c-ba-bb)*sb
        int nsgn = -sa * sb;
        ll noff = (2 * c - ba - bb) * sb;          // 注意这是 val 层面的偏移
        // t 层面：tval[rb] = nsgn*tval[ra] + 2*noff
        ll twoNoff = 2 * noff;

        bool ok = true;
        if (has[ra] && has[rb]) {
            ok = (nsgn * tv[ra] + twoNoff == tv[rb]);
            if (!ok) return false;
        } else if (has[rb]) {
            // val[ra] = (val[rb] - noff)/nsgn  =>  tv[ra] = nsgn*(tv[rb] - twoNoff)
            has[ra] = 1;
            tv[ra] = nsgn * (tv[rb] - twoNoff);
        } // has[ra] 且 !has[rb]：rb 的值由关系隐含，无需存储
        // has[ra] 与 has[rb] 均为假：根 ra 保持自由

        fa[rb] = ra; sgn[rb] = nsgn; off[rb] = noff;
        has[rb] = 0; tv[rb] = 0; // rb 不再是根，其固定值已并入关系
        return true;
    }
};
