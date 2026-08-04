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
struct ChairmanTreeData {
    int n = 0;
    vector<int> lc, rc, sum;
    vector<int> root;
};

int chairmanNewNode(ChairmanTreeData& cd) {
    cd.lc.push_back(0); cd.rc.push_back(0); cd.sum.push_back(0);
    return (int)cd.lc.size() - 1;
}

int chairmanBuild(ChairmanTreeData& cd, int l, int r) {
    int id = chairmanNewNode(cd);
    if (l == r) return id;
    int mid = (l + r) >> 1;
    cd.lc[id] = chairmanBuild(cd, l, mid);
    cd.rc[id] = chairmanBuild(cd, mid + 1, r);
    return id;
}

void chairmanInit(ChairmanTreeData& cd, int n_ = 0) {
    cd.n = n_;
    if (cd.n) cd.root.push_back(chairmanBuild(cd, 1, cd.n));
}

int chairmanUpdate(ChairmanTreeData& cd, int pre, int l, int r, int pos) {
    int id = chairmanNewNode(cd);
    cd.lc[id] = cd.lc[pre]; cd.rc[id] = cd.rc[pre]; cd.sum[id] = cd.sum[pre] + 1;
    if (l == r) return id;
    int mid = (l + r) >> 1;
    if (pos <= mid) cd.lc[id] = chairmanUpdate(cd, cd.lc[pre], l, mid, pos);
    else            cd.rc[id] = chairmanUpdate(cd, cd.rc[pre], mid + 1, r, pos);
    return id;
}

int chairmanQuery(ChairmanTreeData& cd, int u, int v, int l, int r, int k) {
    if (l == r) return l;
    int mid = (l + r) >> 1;
    int cntL = cd.sum[cd.lc[u]] - cd.sum[cd.lc[v]];
    if (k <= cntL) return chairmanQuery(cd, cd.lc[u], cd.lc[v], l, mid, k);
    return chairmanQuery(cd, cd.rc[u], cd.rc[v], mid + 1, r, k - cntL);
}

int chairmanKth(ChairmanTreeData& cd, int u, int v, int l, int r, int k) {
    return chairmanQuery(cd, cd.root[u], cd.root[v], l, r, k);
}

/**
 * 使用示例 (静态区间第 K 小):
 *   int n, q; cin >> n >> q;
 *   vector<int> a(n);
 *   for (auto& x : a) cin >> x;
 *   vector<int> b = a;
 *   sort(b.begin(), b.end());
 *   b.erase(unique(b.begin(), b.end()), b.end());
 *   ChairmanTreeData cd;
 *   chairmanInit(cd, (int)b.size());
 *   for (int x : a) {
 *       int pos = lower_bound(b.begin(), b.end(), x) - b.begin() + 1;
 *       cd.root.push_back(chairmanUpdate(cd, cd.root.back(), 1, (int)b.size(), pos));
 *   }
 *   while (q--) {
 *       int l, r, k; cin >> l >> r >> k;
 *       int idx = chairmanKth(cd, r + 1, l, 1, (int)b.size(), k);
 *       cout << b[idx - 1] << '\n';
 *   }
 */
