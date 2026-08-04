#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * 笛卡尔树 (Cartesian Tree)
 * 中序遍历还原原序列 + 大/小根堆性质 + 区间最值
 *
 * 核心思想 (对序列 a[1..n] 建树):
 *   - 中序遍历该树 = 原序列的下标 1..n (位置即中序, 可完全还原);
 *   - 堆性质: 小根堆时父点值 ≤ 子点值 (大根堆则相反);
 *   - 以位置 pos 为根的子树恰好覆盖一个连续区间 [L, R],
 *     且 a[pos] 是该区间的最大/小值 -> "该值作为区间最值的管辖范围";
 *   - 更妙: 区间最值 RMQ(l, r) 所在位置 = LCA(位置 l, 位置 r)
 *     (值互异时严格成立; 有相等值需处理并列)。
 *
 * 建树: 单调栈 O(n)。
 *   小根堆: 保持栈内值递增, 新元素更小则一直弹栈, 被弹者作新元素左子树;
 *   大根堆: 比较符反向。
 *
 * 同算法多用途:
 *   1) 区间最值 RMQ: RMQ(l, r) 的位置 = LCA(l, r) (配合倍增 O(log n))
 *   2) "高度 / 直方图 / 水位 / 柱状图"类问题: 每个点作为最值的管辖区间,
 *      如 H4-e -- 求以每个点作最小/最大值的最大范围, 进而统计每块的信息
 *   3) 中序还原性质: 任意子树对应原序列一段连续区间, 可做"区间分治"
 *
 * 复杂度: 建树 O(n), 求管辖区间 O(n), RMQ(倍增 LCA) O(n log n) 预处理 / O(log n) 查询。
 * 前提条件：
 *   - 元素全序可比；
 *   - "以某点为根的子树区间 = 该值作为区间最值的范围" 在值互异时严格成立，等值需约定处理；
 *   - 单调栈 O(n) 建树。
*/
struct CartesianTreeData {
    static constexpr int LOG = 20;
    vector<int> lc, rc, fa;
    int root = 0;
    vector<array<int, LOG>> up;
    vector<int> depth;
};

void cartesianInit(CartesianTreeData& ct) {
    ct.root = 0;
}

int cartesianBuild(CartesianTreeData& ct, const vector<int>& a, bool isMinHeap) {
    int n = (int)a.size();
    ct.lc.assign(n + 1, 0);
    ct.rc.assign(n + 1, 0);
    ct.fa.assign(n + 1, 0);
    vector<int> stk;
    for (int i = 1; i <= n; i++) {
        int last = 0;
        while (!stk.empty()) {
            int top = stk.back();
            bool needPop = isMinHeap ? a[top - 1] > a[i - 1]
                                     : a[top - 1] < a[i - 1];
            if (needPop) { last = top; stk.pop_back(); }
            else break;
        }
        if (!stk.empty()) {
            ct.rc[stk.back()] = i;
            ct.fa[i] = stk.back();
        }
        if (last) {
            ct.lc[i] = last;
            ct.fa[last] = i;
        }
        stk.push_back(i);
    }
    ct.root = stk.front();
    return ct.root;
}

vector<pair<int, int>> cartesianGetIntervals(CartesianTreeData& ct, int n) {
    vector<pair<int, int>> res(n + 1);
    vector<pair<int, int>> st;
    st.push_back({ct.root, 0});
    while (!st.empty()) {
        auto [x, state] = st.back();
        st.pop_back();
        if (!x) continue;
        if (state == 0) {
            st.push_back({x, 1});
            if (ct.rc[x]) st.push_back({ct.rc[x], 0});
            if (ct.lc[x]) st.push_back({ct.lc[x], 0});
        } else {
            res[x] = {ct.lc[x] ? res[ct.lc[x]].first : x,
                      ct.rc[x] ? res[ct.rc[x]].second : x};
        }
    }
    return res;
}

void cartesianBuildLCA(CartesianTreeData& ct) {
    int m = (int)ct.lc.size() - 1;
    ct.up.assign(m + 1, {});
    ct.depth.assign(m + 1, 0);
    vector<int> q;
    q.push_back(ct.root);
    for (int i = 0; i < (int)q.size(); i++) {
        int x = q[i];
        for (int c : {ct.lc[x], ct.rc[x]}) {
            if (c) {
                ct.depth[c] = ct.depth[x] + 1;
                ct.up[c][0] = x;
                q.push_back(c);
            }
        }
    }
    for (int k = 1; k < CartesianTreeData::LOG; k++)
        for (int x = 1; x <= m; x++)
            ct.up[x][k] = ct.up[ct.up[x][k - 1]][k - 1];
}

int cartesianLca(CartesianTreeData& ct, int u, int v) {
    if (ct.depth[u] < ct.depth[v]) swap(u, v);
    int d = ct.depth[u] - ct.depth[v];
    for (int k = 0; k < CartesianTreeData::LOG; k++)
        if (d >> k & 1) u = ct.up[u][k];
    if (u == v) return u;
    for (int k = CartesianTreeData::LOG - 1; k >= 0; k--)
        if (ct.up[u][k] != ct.up[v][k]) { u = ct.up[u][k]; v = ct.up[v][k]; }
    return ct.up[u][0];
}

int cartesianRmqPosition(CartesianTreeData& ct, int l, int r) {
    return cartesianLca(ct, l, r);
}

/**
 * 使用示例:
 *   vector<int> a = {3, 1, 4, 1, 5, 9, 2, 6};
 *   CartesianTreeData ct;
 *   cartesianInit(ct);
 *   cartesianBuild(ct, a, true);
 *   auto seg = cartesianGetIntervals(ct, (int)a.size());
 *   // seg[i] = {L, R}: a[i] 是 a[L..R] 的最小值 (管辖区间)
 *   cartesianBuildLCA(ct);
 *   int p = cartesianRmqPosition(ct, 2, 5);
 */
