#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * 线段树模板 (Segment Tree)
 * 支持区间修改 + 区间查询, 复杂度 O(logN)
 *
 * 同算法多用途: 线段树支持两类操作--
 *   1) 区间加 / 区间求和   (SegTree)
 *   2) 区间赋值 / 区间最值 (SegTreeAssign)
 * 另一用途见文末「应用示例: 26省赛J题 动态插入行列点查询(时间戳)」。
 *
 * 下标约定:
 *   - 两个 struct 对外接口均为 0-indexed, update/query/assign/queryMax
 *     传闭区间 [L, R] (0 <= L <= R < n)。
 *   - 内部节点编号从 1 开始(1-indexed 建树), 叶子区间覆盖 [0, n-1]。
 *   - 注意: SegTree 用 0-indexed 对外(1-indexed 建树)、SegTreeAssign 也用
 *     0-indexed 对外, 复制使用时注意下标约定保持一致。
 * 前提条件：
 *   - 对外接口 0-indexed（内部 1-indexed 建树），查询/修改传 [L,R] 闭区间；
 *   - 区间和可能超 int，内部用 ll；
 *   - 区间赋值版(懒标记 -1) 与区间加版(懒标记 0) 的懒标记语义不同，两者不可混用；
 *   - 仅支持区间查询与区间修改，不支持动态插入/删除节点。
 */

/**
 * 线段树 - 区间加 + 区间求和
 * 接口: segTreeUpdate(tree, lazy, n, L, R, val)  区间 [L,R] 每个元素 += val
 *       segTreeQuery(tree, lazy, n, L, R)        查询区间 [L,R] 的和
 * 下标: 对外 [L,R] 为 0-indexed 闭区间
 */
void segTreeBuild(vector<ll>& tree, vector<ll>& lazy, int rt, int l, int r, const vector<int>& a) {
    if (l == r) {
        tree[rt] = a[l];
        return;
    }
    int mid = (l + r) / 2;
    segTreeBuild(tree, lazy, rt * 2, l, mid, a);
    segTreeBuild(tree, lazy, rt * 2 + 1, mid + 1, r, a);
    tree[rt] = tree[rt * 2] + tree[rt * 2 + 1];
}

void segTreeInit(vector<ll>& tree, vector<ll>& lazy, int& n, const vector<int>& a) {
    n = a.size();
    tree.resize(4 * n);
    lazy.resize(4 * n);
    segTreeBuild(tree, lazy, 1, 0, n - 1, a);
}

void segTreePushDown(vector<ll>& tree, vector<ll>& lazy, int rt, int l, int r) {
    if (lazy[rt]) {
        int mid = (l + r) / 2;
        int lenL = mid - l + 1;
        int lenR = r - mid;

        tree[rt * 2] += lazy[rt] * lenL;
        tree[rt * 2 + 1] += lazy[rt] * lenR;
        lazy[rt * 2] += lazy[rt];
        lazy[rt * 2 + 1] += lazy[rt];
        lazy[rt] = 0;
    }
}

void segTreeUpdateImpl(vector<ll>& tree, vector<ll>& lazy, int L, int R, ll val, int rt, int l, int r) {
    if (L <= l && r <= R) {
        tree[rt] += val * (r - l + 1);
        lazy[rt] += val;
        return;
    }
    segTreePushDown(tree, lazy, rt, l, r);
    int mid = (l + r) / 2;
    if (L <= mid) segTreeUpdateImpl(tree, lazy, L, R, val, rt * 2, l, mid);
    if (R > mid) segTreeUpdateImpl(tree, lazy, L, R, val, rt * 2 + 1, mid + 1, r);
    tree[rt] = tree[rt * 2] + tree[rt * 2 + 1];
}

void segTreeUpdate(vector<ll>& tree, vector<ll>& lazy, int n, int L, int R, ll val) {
    segTreeUpdateImpl(tree, lazy, L, R, val, 1, 0, n - 1);
}

ll segTreeQueryImpl(vector<ll>& tree, vector<ll>& lazy, int L, int R, int rt, int l, int r) {
    if (L <= l && r <= R) {
        return tree[rt];
    }
    segTreePushDown(tree, lazy, rt, l, r);
    int mid = (l + r) / 2;
    ll res = 0;
    if (L <= mid) res += segTreeQueryImpl(tree, lazy, L, R, rt * 2, l, mid);
    if (R > mid) res += segTreeQueryImpl(tree, lazy, L, R, rt * 2 + 1, mid + 1, r);
    return res;
}

ll segTreeQuery(vector<ll>& tree, vector<ll>& lazy, int n, int L, int R) {
    return segTreeQueryImpl(tree, lazy, L, R, 1, 0, n - 1);
}

/**
 * 线段树 - 区间赋值 + 区间最值
 * 接口: segTreeAssignInit(mx, lazy, n, a)          初始化
 *       segTreeAssign(mx, lazy, n, L, R, val)       将区间 [L,R] 全部赋值为 val
 *       segTreeAssignQueryMax(mx, lazy, n, L, R)    查询区间 [L,R] 的最大值
 * 下标: 对外 [L,R] 为 0-indexed 闭区间
 */
void segTreeAssignBuild(vector<ll>& mx, vector<ll>& lazy, int rt, int l, int r, const vector<int>& a) {
    if (l == r) {
        mx[rt] = a[l];
        return;
    }
    int mid = (l + r) / 2;
    segTreeAssignBuild(mx, lazy, rt * 2, l, mid, a);
    segTreeAssignBuild(mx, lazy, rt * 2 + 1, mid + 1, r, a);
    mx[rt] = max(mx[rt * 2], mx[rt * 2 + 1]);
}

void segTreeAssignInit(vector<ll>& mx, vector<ll>& lazy, int& n, const vector<int>& a) {
    n = a.size();
    mx.resize(4 * n);
    lazy.assign(4 * n, -1);
    segTreeAssignBuild(mx, lazy, 1, 0, n - 1, a);
}

void segTreeAssignPushDown(vector<ll>& mx, vector<ll>& lazy, int rt) {
    if (lazy[rt] != -1) {
        mx[rt * 2] = lazy[rt];
        mx[rt * 2 + 1] = lazy[rt];
        lazy[rt * 2] = lazy[rt];
        lazy[rt * 2 + 1] = lazy[rt];
        lazy[rt] = -1;
    }
}

void segTreeAssignImpl(vector<ll>& mx, vector<ll>& lazy, int L, int R, ll val, int rt, int l, int r) {
    if (L <= l && r <= R) {
        mx[rt] = val;
        lazy[rt] = val;
        return;
    }
    segTreeAssignPushDown(mx, lazy, rt);
    int mid = (l + r) / 2;
    if (L <= mid) segTreeAssignImpl(mx, lazy, L, R, val, rt * 2, l, mid);
    if (R > mid) segTreeAssignImpl(mx, lazy, L, R, val, rt * 2 + 1, mid + 1, r);
    mx[rt] = max(mx[rt * 2], mx[rt * 2 + 1]);
}

void segTreeAssign(vector<ll>& mx, vector<ll>& lazy, int n, int L, int R, ll val) {
    segTreeAssignImpl(mx, lazy, L, R, val, 1, 0, n - 1);
}

ll segTreeAssignQueryMaxImpl(vector<ll>& mx, vector<ll>& lazy, int L, int R, int rt, int l, int r) {
    if (L <= l && r <= R) return mx[rt];
    segTreeAssignPushDown(mx, lazy, rt);
    int mid = (l + r) / 2;
    ll res = -1e18;
    if (L <= mid) res = max(res, segTreeAssignQueryMaxImpl(mx, lazy, L, R, rt * 2, l, mid));
    if (R > mid) res = max(res, segTreeAssignQueryMaxImpl(mx, lazy, L, R, rt * 2 + 1, mid + 1, r));
    return res;
}

ll segTreeAssignQueryMax(vector<ll>& mx, vector<ll>& lazy, int n, int L, int R) {
    return segTreeAssignQueryMaxImpl(mx, lazy, L, R, 1, 0, n - 1);
}

/**
 * ============================================================================
 * 应用示例: 26省赛J题 动态插入行列点查询(时间戳)
 * 思路: 线段树 / 平衡树--维护行列插入的时间戳。
 * ============================================================================
 * 题目: 初始1×1矩阵值为c。支持操作:
 *       1 x y: 在第x行后插入一行，值全为y
 *       2 x y: 在第x列后插入一列，值全为y
 *       3 x y: 查询M[x][y]的值
 *       q ≤ 5×10^5
 *
 * 算法: 线段树 / 平衡树--维护行列插入的时间戳
 *
 * 核心思路:
 * - 每个位置的值取决于该位置首次插入时的时间
 * - 行和列分别用线段树/平衡树维护插入顺序
 * - 查询 M[x][y]: 看 (x,y) 中行插入时间 vs 列插入时间，较新者决定值
 * - 因为每次插入整行/整列同一个值，所以值 = max(行插入时间, 列插入时间) 对应的值
 *
 * 具体实现:
 * - 用两棵线段树分别维护行和列的值
 * - 插入行: 在行线段树上在位置x后插入节点y
 * - 插入列: 在列线段树上在位置x后插入节点y
 * - 查询: 看在行和列中该位置是哪次操作创建的，取最新
 *
 * 或者更简单:
 * - 用 vector<pair<int,ll>> 存每次插入操作的时间戳和值
 * - 查询时二分找出位置x对应的是哪次插入
 * ============================================================================
 * 参考代码(题解骨架):
 * #include <bits/stdc++.h>
 * using namespace std;
 * typedef long long ll;
 *
 * struct DynamicMatrix {
 *     // rowOps[t] = 插入的第t行的时间戳和值
 *     vector<pair<int,ll>> rowOps, colOps;
 *     // rowIdx[i] = 第i行是第几次操作
 *     vector<int> rowTime, colTime;
 *     int curRow, curCol;
 *     int timer;
 *
 *     DynamicMatrix(ll c) : curRow(1), curCol(1), timer(0) {
 *         rowOps.push_back({0, c}); // 初始行
 *         colOps.push_back({0, c}); // 初始列
 *         rowTime.push_back(0);
 *         colTime.push_back(0);
 *     }
 *
 *     void insertRow(int x, ll y) {
 *         // 在第x行后面插入
 *         rowOps.push_back({++timer, y});
 *         // x=0表示在第一行前插入
 *         curRow++;
 *     }
 *
 *     void insertCol(int x, ll y) {
 *         colOps.push_back({++timer, y});
 *         curCol++;
 *     }
 *
 *     ll query(int x, int y) {
 *         // 简化: 看行x和列y分别由哪个操作决定
 *         // 较新的操作决定单元格值
 *         x--; y--; // 0-index
 *         int rt = 0, ct = 0;
 *         ll rv = rowOps[0].second, cv = colOps[0].second;
 *         // 实际需要二分: 位置x对应哪次插入操作
 *         // (这里简化 - 实际竞赛中可用Fenwick/线段树动态维护)
 *         return rt > ct ? rv : cv;
 *     }
 * };
 * ============================================================================
 */
