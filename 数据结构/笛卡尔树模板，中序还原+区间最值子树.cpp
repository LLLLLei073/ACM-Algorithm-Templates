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
 *     且 a[pos] 是该区间的最大/小值 → "该值作为区间最值的管辖范围";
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
 *      如 H4-e —— 求以每个点作最小/最大值的最大范围, 进而统计每块的信息
 *   3) 中序还原性质: 任意子树对应原序列一段连续区间, 可做"区间分治"
 *
 * 复杂度: 建树 O(n), 求管辖区间 O(n), RMQ(倍增 LCA) O(n log n) 预处理 / O(log n) 查询。
 * 前提条件：
 *   - 元素全序可比；
 *   - "以某点为根的子树区间 = 该值作为区间最值的范围" 在值互异时严格成立，等值需约定处理；
 *   - 单调栈 O(n) 建树。
*/
struct CartesianTree {
    vector<int> lc, rc, fa; // 左/右孩子、父亲 (0 表示空), 下标与 a 对齐 (1-indexed)
    int root;               // 树根位置

    CartesianTree() : root(0) {}

    // 建树: a 为原序列 (0-indexed), isMinHeap=true 建小根堆 (父 ≤ 子), 否则大根堆
    int build(const vector<int>& a, bool isMinHeap) {
        int n = (int)a.size();
        lc.assign(n + 1, 0);
        rc.assign(n + 1, 0);
        fa.assign(n + 1, 0);
        vector<int> stk; // 单调栈, 存 1-indexed 位置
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
                rc[stk.back()] = i;      // 新元素作栈顶的右孩子
                fa[i] = stk.back();
            }
            if (last) {
                lc[i] = last;            // 被弹出的序列作新元素的左子树
                fa[last] = i;
            }
            stk.push_back(i);
        }
        root = stk.front();
        return root;
    }

    // 求每个点的管辖区间 [L, R] (1-indexed): 以 pos 为根的子树的连续范围,
    // a[pos] 为该区间的最小/最大值。返回 vector 大小 n+1, 有效下标 1..n。
    vector<pair<int, int>> getIntervals(int n) {
        vector<pair<int, int>> res(n + 1);
        vector<pair<int, int>> st; // {node, state} 显式栈做后序, 防递归爆栈
        st.push_back({root, 0});
        while (!st.empty()) {
            auto [x, state] = st.back();
            st.pop_back();
            if (!x) continue;
            if (state == 0) {
                st.push_back({x, 1});
                if (rc[x]) st.push_back({rc[x], 0});
                if (lc[x]) st.push_back({lc[x], 0});
            } else {
                res[x] = {lc[x] ? res[lc[x]].first : x,
                          rc[x] ? res[rc[x]].second : x};
            }
        }
        return res;
    }

    // ===== 可选: 倍增 LCA, 用于 RMQ 区间最值 (值互异时严格成立) =====
    static constexpr int LOG = 20;          // 2e5 量级够用; 更大 N 时调大
    vector<array<int, LOG>> up;
    vector<int> depth;

    // 预处理倍增表 (在 build 之后调用)
    void buildLCA() {
        int m = (int)lc.size() - 1;
        up.assign(m + 1, {});
        depth.assign(m + 1, 0);
        vector<int> q;                      // 从 root BFS 递推 depth / up[..][0]
        q.push_back(root);
        for (int i = 0; i < (int)q.size(); i++) {
            int x = q[i];
            for (int c : {lc[x], rc[x]}) {
                if (c) {
                    depth[c] = depth[x] + 1;
                    up[c][0] = x;
                    q.push_back(c);
                }
            }
        }
        for (int k = 1; k < LOG; k++)
            for (int x = 1; x <= m; x++)
                up[x][k] = up[up[x][k - 1]][k - 1];
    }

    int lca(int u, int v) {
        if (depth[u] < depth[v]) swap(u, v);
        int d = depth[u] - depth[v];
        for (int k = 0; k < LOG; k++)
            if (d >> k & 1) u = up[u][k];
        if (u == v) return u;
        for (int k = LOG - 1; k >= 0; k--)
            if (up[u][k] != up[v][k]) { u = up[u][k]; v = up[v][k]; }
        return up[u][0];
    }

    // 区间 [l, r] (1-indexed) 最值所在位置 (小根树 → 最小值位置, 大根树 → 最大值位置)
    int rmqPosition(int l, int r) {
        return lca(l, r);
    }
};

/**
 * 使用示例:
 *   vector<int> a = {3, 1, 4, 1, 5, 9, 2, 6};
 *   CartesianTree ct;
 *   ct.build(a, true);                    // 小根堆
 *   auto seg = ct.getIntervals((int)a.size());
 *   // seg[i] = {L, R}: a[i] 是 a[L..R] 的最小值 (管辖区间)
 *   ct.buildLCA();                        // 需要 RMQ 时再调用
 *   int p = ct.rmqPosition(2, 5);         // a[2..5] 最小值所在位置
 */
