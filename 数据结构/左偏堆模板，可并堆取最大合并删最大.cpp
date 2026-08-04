#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * 左偏堆 / 可并堆 (Leftist Heap)
 * 支持 O(log n) 合并两个堆、取堆顶、删除堆顶
 *
 * 核心思想:
 *   - 每个节点维护 dist(到最近空子树的距离 ≈ 右子树距离 + 1), 保证左偏:
 *     任意节点左子树深度不小于右子树, 因此任意路径长度 O(log n);
 *   - merge(a, b): 取堆性质更优者作根, 递归合并其右子树与另一堆;
 *     合并后若左孩子 dist < 右孩子 dist 则交换左右孩子, 维持左偏;
 *   - fa[x] 用"并查集式路径压缩"快速找到 x 所在堆的堆顶。
 *
 * 同算法多用途:
 *   1) 可并堆取最大 (大根堆, 本模板) / 取最小 (小根堆, 把比较符反向)
 *   2) 合并集合 + 取最大 + 删除最大 / 删除重复最大
 *   3) 经典应用: 树上"祖先约束贪心", 即"取最大元素 + 合并集合 + 删重复最大"
 *      型题目 (参考 N3-J: 子树信息向上合并成堆, 按约束取顶并删)
 *
 * 复杂度: 逐个插入建堆 O(n log n), 合并 O(log n), 取顶 O(1), 删顶 O(log n)。
 * 前提条件：
 *   - 默认大根堆（取最大；取最小需反转比较符）；
 *   - 每个集合需维护一个堆根，合并/弹顶 O(log n)；
 *   - fa 用于找堆顶（带路径压缩时注意合并前先清空）。
*/
struct LeftistNode {
    int val, lc, rc, dist;
};

void leftistInit(vector<LeftistNode>& t, vector<int>& fa) {
    t.clear();
    fa.clear();
    t.push_back({0, 0, 0, 0});
    fa.push_back(0);
}

int leftistNewNode(vector<LeftistNode>& t, vector<int>& fa, int val) {
    t.push_back({val, 0, 0, 0});
    fa.push_back((int)t.size() - 1);
    return (int)t.size() - 1;
}

int leftistFind(vector<int>& fa, int x) {
    return fa[x] == x ? x : fa[x] = leftistFind(fa, fa[x]);
}

int leftistMerge(vector<LeftistNode>& t, vector<int>& fa, int a, int b) {
    if (!a || !b) return a + b;
    if (t[a].val < t[b].val) swap(a, b);
    t[a].rc = leftistMerge(t, fa, t[a].rc, b);
    if (t[t[a].lc].dist < t[t[a].rc].dist) swap(t[a].lc, t[a].rc);
    t[a].dist = t[t[a].rc].dist + 1;
    fa[a] = a;
    if (t[a].lc) fa[t[a].lc] = a;
    if (t[a].rc) fa[t[a].rc] = a;
    return a;
}

int leftistUnite(vector<LeftistNode>& t, vector<int>& fa, int x, int y) {
    x = leftistFind(fa, x); y = leftistFind(fa, y);
    if (x == y) return x;
    return leftistMerge(t, fa, x, y);
}

int leftistPush(vector<LeftistNode>& t, vector<int>& fa, int& root, int val) {
    return root = leftistMerge(t, fa, root, leftistNewNode(t, fa, val));
}

int leftistTop(vector<LeftistNode>& t, vector<int>& fa, int x) {
    return t[leftistFind(fa, x)].val;
}

int leftistPop(vector<LeftistNode>& t, vector<int>& fa, int& root) {
    int old = root;
    root = leftistMerge(t, fa, t[old].lc, t[old].rc);
    fa[old] = root;
    return root;
}

/**
 * 使用示例:
 *   vector<LeftistNode> t;
 *   vector<int> fa;
 *   leftistInit(t, fa);
 *   int root = 0;
 *   for (int x : arr) leftistPush(t, fa, root, x);
 *   int mx = leftistTop(t, fa, root);
 *   leftistPop(t, fa, root);
 *   // 合并两个堆: root = leftistUnite(t, fa, rootA, rootB);
 *   // 取最小: 把 merge 中比较符改成 t[a].val > t[b].val 即为小根堆。
 */
