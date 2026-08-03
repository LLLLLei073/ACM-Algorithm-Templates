#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * 主席树 / 可持久化线段树 (Persistent Segment Tree / Chairman Tree)
 * 静态区间第 K 小 (值域线段树 + 前缀版本)
 *
 * 核心思想:
 *   - 把数组每个前缀 [1..i] 建一棵权值线段树, 根记 root[i];
 *   - 相邻版本只在插入路径上新增 O(log n) 个节点, 其余节点与新版本共享,
 *     因此空间 O(n log n) 而非 O(n^2);
 *   - 查询区间 [l, r] 第 k 小: 用 root[r] 与 root[l-1] 两棵树同步下降,
 *     两树同下标节点 sum 之差 = 该值域中落在区间内的元素个数, 据此二分值域。
 *
 * 同算法多用途:
 *   1) 静态区间第 K 小 / 第 K 大 (本模板; 第 K 大 = 求第 (len-k+1) 小)
 *   2) 区间内值域元素计数 / 出现次数查询
 *   3) 树上路径第 K 小 (root[v] 由 root[父亲] 版本扩展, 再套树上差分)
 *   4) 区间内小于某值 x 的元素个数 (query 值域前缀 [1, rank(x)])
 *
 * 复杂度: 建树 O(n log n), 单次插入(版本) O(log n), 单次查询 O(log n),
 *         空间 O(n log n)。
 * 前提条件：
 *   - 需先对值域离散化，build/update 在值域 [1, n] 上；
 *   - 数组静态只读；
 *   - 空间 O(n log n)，注意内存上限；
 *   - 用于"区间第 k 小/第 k 大、区间内最小若干元素"类问题。
*/
struct ChairmanTree {
    int n;                   // 值域大小 [1..n] (离散化后)
    vector<int> lc, rc, sum; // 左孩子 / 右孩子 / 子树元素个数
    vector<int> root;        // root[i] = 前 i 个元素版本的根 (root[0] = 空树)

    // n: 离散化后值域大小; 节点数由 vector 自动增长
    ChairmanTree(int n_ = 0) : n(n_) {
        if (n) root.push_back(build(1, n));
    }

    int newNode() {
        lc.push_back(0); rc.push_back(0); sum.push_back(0);
        return (int)lc.size() - 1;
    }

    // 建空树 (值域 [l, r]), 返回根
    int build(int l, int r) {
        int id = newNode();
        if (l == r) return id;
        int mid = (l + r) >> 1;
        lc[id] = build(l, mid);
        rc[id] = build(mid + 1, r);
        return id;
    }

    // 在版本 pre 的基础上于 pos 处 +1, 返回新版本根 (只新增一条链 O(log n))
    int update(int pre, int l, int r, int pos) {
        int id = newNode();
        lc[id] = lc[pre]; rc[id] = rc[pre]; sum[id] = sum[pre] + 1;
        if (l == r) return id;
        int mid = (l + r) >> 1;
        if (pos <= mid) lc[id] = update(lc[pre], l, mid, pos);
        else            rc[id] = update(rc[pre], mid + 1, r, pos);
        return id;
    }

    // 两棵版本树 u、v 同步下降, 求"差值树"中第 k 小 (返回离散化下标)
    int query(int u, int v, int l, int r, int k) {
        if (l == r) return l;
        int mid = (l + r) >> 1;
        int cntL = sum[lc[u]] - sum[lc[v]]; // 左值域在区间内的元素个数
        if (k <= cntL) return query(lc[u], lc[v], l, mid, k);
        return query(rc[u], rc[v], mid + 1, r, k - cntL);
    }

    // 便捷函数: 区间第 k 小 (离散化下标)。
    //   u = 右端点版本计数, v = 左端点版本计数 (v 可为 0 表示空前缀)。
    //   例: 求 0-indexed 数组 a[l..r] 的第 k 小 → kth(r + 1, l, 1, n, k)。
    int kth(int u, int v, int l, int r, int k) {
        return query(root[u], root[v], l, r, k);
    }
};

/**
 * 使用示例 (静态区间第 K 小):
 *   int n, q; cin >> n >> q;
 *   vector<int> a(n);
 *   for (auto& x : a) cin >> x;
 *   vector<int> b = a;
 *   sort(b.begin(), b.end());
 *   b.erase(unique(b.begin(), b.end()), b.end());
 *   ChairmanTree ct((int)b.size());
 *   for (int x : a) {
 *       int pos = lower_bound(b.begin(), b.end(), x) - b.begin() + 1; // 1-indexed
 *       ct.root.push_back(ct.update(ct.root.back(), 1, (int)b.size(), pos));
 *   }
 *   while (q--) {
 *       int l, r, k; cin >> l >> r >> k;   // 0-indexed 闭区间
 *       int idx = ct.kth(r + 1, l, 1, (int)b.size(), k);
 *       cout << b[idx - 1] << '\n';        // 真实值
 *   }
 */
