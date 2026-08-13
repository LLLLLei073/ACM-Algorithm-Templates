#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/* ============================================================================
 * 线段树模板 (Segment Tree) —— 区间加/求和 与 区间赋值/最值
 * ============================================================================
 *
 * 【模板里两个结构是干什么的】
 *   - SegTree       : 区间"加"某个数 + 区间"求和"。   (区间加, 区间求和)
 *   - SegTreeAssign : 区间"赋"某个值 + 区间"求最大值"。 (区间赋值, 区间最值)
 *     两者互不通用，按题目选其一即可。
 *
 * 【数组规模】对长度为 n 的原数组，需要 4n 大小的两个数组：
 *   - tree / mx : 存线段树各节点的"聚合值"（和 或 最大值），大小 4*n
 *   - lazy      : 懒标记，大小 4*n
 *   这两个数组在 main 里声明：vector<ll> tree(4*n), lazy(4*n);
 *
 * 【下标约定】务必区分两组区间：
 *   - 对外接口 (调用方关心的)：区间 [L, R]，0-indexed 闭区间，即原数组下标
 *       L=0, R=n-1 表示整个数组；0 <= L <= R < n。
 *   - 内部递归 (函数内部)   ：节点 rt 覆盖的区间 [l, r]，0-indexed 闭区间。
 *       rt=1 是根，覆盖整个数组 [0, n-1]；子节点为 2*rt, 2*rt+1。
 *
 * 【懒标记 lazy[rt] 的含义】
 *   - SegTree       ：lazy[rt] = 尚未下传给子节点的"加法偏移"。
 *       lazy[rt]=0 表示该节点没有待下传的加法。
 *   - SegTreeAssign ：lazy[rt] = 尚未下传的"赋值"，用 -1 表示"没有待下传的赋值"。
 *       （因为可能赋的值就是 -1，所以用 -1 做标记有风险；若需赋 -1 请改用一个
 *        单独的 bool 数组标记。）
 *
 * 【前提条件】
 *   - 对外传 [L,R] 必须是 0-indexed 闭区间；
 *   - 区间和可能超过 int，内部全部用 long long；
 *   - 区间赋值版与区间加版的懒标记语义不同，不可混用；
 *   - 只支持区间修改/查询，不支持动态插入删除节点。
 * ============================================================================*/


/* ============================================================================
 * 第一部分：区间加 + 区间求和  (SegTree)
 * ============================================================================
 *
 * 使用方式（main 中）：
 *   int n;  cin >> n;
 *   vector<int> a(n);              // 原数组，下标 0..n-1
 *   for (int i=0;i<n;i++) cin >> a[i];
 *   vector<ll> tree(4*n), lazy(4*n);   // 开 4n 大小
 *   segTreeInit(tree, lazy, n, a);     // 建树
 *   segTreeUpdate(tree, lazy, n, L, R, val);   // a[L..R] 每个元素 += val
 *   ll ans = segTreeQuery(tree, lazy, n, L, R); // 返回 a[L..R] 的和
 * ============================================================================*/

/**
 * 递归建树：把原数组 a 填入线段树。
 * 参数:
 *   tree  : 线段树节点数组(存区间和), 大小 4*n
 *   lazy  : 懒标记数组, 大小 4*n
 *   rt    : 当前节点编号(内部), 根=1, 子节点=2*rt, 2*rt+1
 *   l, r  : 当前节点 rt 覆盖的区间 [l,r], 0-indexed 闭区间
 *   a     : 原数组
 */
void segTreeBuild(vector<ll>& tree, vector<ll>& lazy, int rt, int l, int r, const vector<int>& a) {
    if (l == r) {                 // 叶子节点: 只覆盖一个位置 l
        tree[rt] = a[l];          // 叶子存原数组该位置的值
        return;
    }
    int mid = (l + r) / 2;        // 把区间分成 [l,mid] 和 [mid+1,r]
    segTreeBuild(tree, lazy, rt * 2, l, mid, a);          // 建左子树
    segTreeBuild(tree, lazy, rt * 2 + 1, mid + 1, r, a);  // 建右子树
    tree[rt] = tree[rt * 2] + tree[rt * 2 + 1];           // 父 = 左右之和
}

/**
 * 初始化入口: 分配数组大小并建树。
 * 参数:
 *   tree : 线段树节点数组(引用, 会 resize 为 4n)
 *   lazy : 懒标记数组(引用, 会 resize 为 4n)
 *   n    : (引用, 会被设为 a.size())
 *   a    : 原数组
 */
void segTreeInit(vector<ll>& tree, vector<ll>& lazy, int& n, const vector<int>& a) {
    n = a.size();
    tree.resize(4 * n);
    lazy.resize(4 * n, 0);        // 初始无懒标记
    segTreeBuild(tree, lazy, 1, 0, n - 1, a);
}

/**
 * 下传懒标记: 把节点 rt 上累积的加法偏移传给两个孩子。
 * 参数:
 *   tree      : 节点数组(存区间和)
 *   lazy      : 懒标记数组
 *   rt        : 当前节点编号
 *   l, r      : 当前节点覆盖区间 [l,r]
 *   作用: 若 lazy[rt] != 0, 把该偏移分给左右孩子
 */
void segTreePushDown(vector<ll>& tree, vector<ll>& lazy, int rt, int l, int r) {
    if (lazy[rt]) {                       // 有未下传的加法
        int mid = (l + r) / 2;
        int lenL = mid - l + 1;           // 左孩子区间长度
        int lenR = r - mid;               // 右孩子区间长度
        tree[rt * 2] += lazy[rt] * lenL;  // 左孩子和 += 偏移 × 左区间长度
        tree[rt * 2 + 1] += lazy[rt] * lenR;
        lazy[rt * 2] += lazy[rt];         // 左孩子懒标记累积
        lazy[rt * 2 + 1] += lazy[rt];
        lazy[rt] = 0;                     // 清空当前标记
    }
}

/**
 * 区间加的内部递归: 把区间 [L,R] 内每个元素 += val。
 * 参数:
 *   tree, lazy : 见上
 *   L, R       : 待加区间 (对外, 0-indexed 闭区间, 不变)
 *   val        : 每个元素加多少
 *   rt         : 当前节点编号
 *   l, r       : 当前节点覆盖区间 [l,r] (内部)
 */
void segTreeUpdateImpl(vector<ll>& tree, vector<ll>& lazy, int L, int R, ll val, int rt, int l, int r) {
    if (L <= l && r <= R) {               // 当前区间完全落在 [L,R] 内
        tree[rt] += val * (r - l + 1);    // 整段都加: 区间和 += val × 区间长度
        lazy[rt] += val;                  // 打懒标记, 子节点暂不更新
        return;
    }
    segTreePushDown(tree, lazy, rt, l, r);   // 否则先下传, 保证孩子值正确
    int mid = (l + r) / 2;
    if (L <= mid) segTreeUpdateImpl(tree, lazy, L, R, val, rt * 2, l, mid);        // 与左孩子有交集
    if (R > mid)  segTreeUpdateImpl(tree, lazy, L, R, val, rt * 2 + 1, mid + 1, r); // 与右孩子有交集
    tree[rt] = tree[rt * 2] + tree[rt * 2 + 1];   // 重新汇总
}

/**
 * 区间加对外接口: 把原数组区间 [L,R] 每个元素 += val。
 * 参数:
 *   tree, lazy : 节点数组与懒标记数组
 *   n          : 原数组长度
 *   L, R       : 待加区间 (0-indexed 闭区间, 0 <= L <= R < n)
 *   val        : 每个元素加多少
 */
void segTreeUpdate(vector<ll>& tree, vector<ll>& lazy, int n, int L, int R, ll val) {
    segTreeUpdateImpl(tree, lazy, L, R, val, 1, 0, n - 1);
}

/**
 * 区间求和内部递归: 返回区间 [L,R] 的和。
 * 参数同 segTreeUpdateImpl, 无 val。
 */
ll segTreeQueryImpl(vector<ll>& tree, vector<ll>& lazy, int L, int R, int rt, int l, int r) {
    if (L <= l && r <= R) {               // 当前区间完全在查询区间内
        return tree[rt];                  // 直接返回该节点存的区间和
    }
    segTreePushDown(tree, lazy, rt, l, r);
    int mid = (l + r) / 2;
    ll res = 0;
    if (L <= mid) res += segTreeQueryImpl(tree, lazy, L, R, rt * 2, l, mid);
    if (R > mid)  res += segTreeQueryImpl(tree, lazy, L, R, rt * 2 + 1, mid + 1, r);
    return res;
}

/**
 * 区间求和对外接口: 返回原数组区间 [L,R] 的和。
 * 参数:
 *   tree, lazy : 节点数组与懒标记数组
 *   n          : 原数组长度
 *   L, R       : 查询区间 (0-indexed 闭区间)
 */
ll segTreeQuery(vector<ll>& tree, vector<ll>& lazy, int n, int L, int R) {
    return segTreeQueryImpl(tree, lazy, L, R, 1, 0, n - 1);
}


/* ============================================================================
 * 第二部分：区间赋值 + 区间最大值  (SegTreeAssign)
 * ============================================================================
 *
 * 使用方式（main 中）：
 *   int n;  cin >> n;
 *   vector<int> a(n);
 *   for (int i=0;i<n;i++) cin >> a[i];
 *   vector<ll> mx(4*n), lazy(4*n);
 *   segTreeAssignInit(mx, lazy, n, a);          // 建树
 *   segTreeAssign(mx, lazy, n, L, R, val);      // 把 a[L..R] 全部赋值为 val
 *   ll ans = segTreeAssignQueryMax(mx, lazy, n, L, R);  // 返回 a[L..R] 的最大值
 * ============================================================================*/

/**
 * 递归建树: 填最大值。
 * 参数:
 *   mx   : 节点数组(存区间最大值)
 *   lazy : 懒标记数组(存待下传的赋值, -1 表示无)
 *   rt   : 当前节点编号
 *   l, r : 当前节点覆盖区间
 *   a    : 原数组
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

/**
 * 初始化入口。
 * 参数:
 *   mx   : 节点数组(引用, resize 4n)
 *   lazy : 懒标记数组(引用, resize 4n 并初始为 -1)
 *   n    : (引用, 设为 a.size())
 *   a    : 原数组
 */
void segTreeAssignInit(vector<ll>& mx, vector<ll>& lazy, int& n, const vector<int>& a) {
    n = a.size();
    mx.resize(4 * n);
    lazy.assign(4 * n, -1);       // -1 表示"没有待下传的赋值"
    segTreeAssignBuild(mx, lazy, 1, 0, n - 1, a);
}

/**
 * 下传赋值标记: 把节点 rt 的待下传赋值传给两个孩子。
 * 参数:
 *   mx   : 节点数组
 *   lazy : 懒标记数组
 *   rt   : 当前节点编号
 */
void segTreeAssignPushDown(vector<ll>& mx, vector<ll>& lazy, int rt) {
    if (lazy[rt] != -1) {                 // 有待下传的赋值
        mx[rt * 2] = lazy[rt];            // 左孩子最大值 = 赋值
        mx[rt * 2 + 1] = lazy[rt];        // 右孩子最大值 = 赋值
        lazy[rt * 2] = lazy[rt];
        lazy[rt * 2 + 1] = lazy[rt];
        lazy[rt] = -1;                    // 清空当前标记
    }
}

/**
 * 区间赋值的内部递归: 把区间 [L,R] 内每个元素设为 val。
 * 参数:
 *   mx, lazy : 见上
 *   L, R     : 待赋区间 (对外, 0-indexed 闭区间, 不变)
 *   val      : 赋成什么值
 *   rt       : 当前节点编号
 *   l, r     : 当前节点覆盖区间
 */
void segTreeAssignImpl(vector<ll>& mx, vector<ll>& lazy, int L, int R, ll val, int rt, int l, int r) {
    if (L <= l && r <= R) {               // 完全覆盖
        mx[rt] = val;                     // 整个区间最大值变为 val
        lazy[rt] = val;                   // 打赋值懒标记
        return;
    }
    segTreeAssignPushDown(mx, lazy, rt);
    int mid = (l + r) / 2;
    if (L <= mid) segTreeAssignImpl(mx, lazy, L, R, val, rt * 2, l, mid);
    if (R > mid)  segTreeAssignImpl(mx, lazy, L, R, val, rt * 2 + 1, mid + 1, r);
    mx[rt] = max(mx[rt * 2], mx[rt * 2 + 1]);
}

/**
 * 区间赋值对外接口: 把原数组区间 [L,R] 每个元素设为 val。
 * 参数:
 *   mx, lazy : 节点数组与懒标记数组
 *   n        : 原数组长度
 *   L, R     : 待赋区间 (0-indexed 闭区间)
 *   val      : 赋成什么值
 */
void segTreeAssign(vector<ll>& mx, vector<ll>& lazy, int n, int L, int R, ll val) {
    segTreeAssignImpl(mx, lazy, L, R, val, 1, 0, n - 1);
}

/**
 * 区间最大值查询内部递归。
 */
ll segTreeAssignQueryMaxImpl(vector<ll>& mx, vector<ll>& lazy, int L, int R, int rt, int l, int r) {
    if (L <= l && r <= R) return mx[rt];  // 完全覆盖, 直接返回最大值
    segTreeAssignPushDown(mx, lazy, rt);
    int mid = (l + r) / 2;
    ll res = -1e18;                       // 负无穷作初始值
    if (L <= mid) res = max(res, segTreeAssignQueryMaxImpl(mx, lazy, L, R, rt * 2, l, mid));
    if (R > mid)  res = max(res, segTreeAssignQueryMaxImpl(mx, lazy, L, R, rt * 2 + 1, mid + 1, r));
    return res;
}

/**
 * 区间最大值对外接口: 返回原数组区间 [L,R] 的最大值。
 * 参数:
 *   mx, lazy : 节点数组与懒标记数组
 *   n        : 原数组长度
 *   L, R     : 查询区间 (0-indexed 闭区间)
 */
ll segTreeAssignQueryMax(vector<ll>& mx, vector<ll>& lazy, int n, int L, int R) {
    return segTreeAssignQueryMaxImpl(mx, lazy, L, R, 1, 0, n - 1);
}


/* ============================================================================
 * 应用示例: 26省赛J题 动态插入行列点查询(时间戳)
 * 思路: 线段树 / 平衡树--维护行列插入的时间戳。
 * ============================================================================
 * 题目: 初始1×1矩阵值为c。支持操作:
 *       1 x y: 在第x行后插入一行，值全为y
 *       2 x y: 在第x列后插入一列，值全为y
 *       3 x y: 查询M[x][y]的值
 *       q ≤ 5×10^5
 * 核心思路:
 * - 每个位置的值取决于该位置首次插入时的时间
 * - 行和列分别用线段树/平衡树维护插入顺序
 * - 查询 M[x][y]: 看 (x,y) 中行插入时间 vs 列插入时间，较新者决定值
 * 或者更简单: 用 vector<pair<int,ll>> 存每次插入的时间戳和值, 查询时二分。
 * ============================================================================*/
