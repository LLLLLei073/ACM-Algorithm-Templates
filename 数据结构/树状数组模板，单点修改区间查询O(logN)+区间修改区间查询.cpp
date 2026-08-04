#include <bits/stdc++.h>
using namespace std;

/**
 * 树状数组 (Fenwick Tree / Binary Indexed Tree)
 * 同算法多用途: 单点改+区间查; 区间改+区间查(双BIT差分); 也常用于逆序对、二维数点(如 26B 题桥贡献)
 * 支持单点更新、区间查询
 * 支持单点更新、区间查询
 * 时间复杂度: O(log n)
 * 前提条件：
 *   - 下标 1-indexed 且 x ∈ [1, n]（0 号位不用）；
 *   - 单点修改+区间查询用 Fenwick；区间修改+区间查询用双差分 BIT FenwickRange；
 *   - 和可能超 int，用 long long。
*/
void fenwickInit(vector<long long>& tree, int& n, int _n) {
    n = _n;
    tree.resize(n + 1);
}

void fenwickAdd(vector<long long>& tree, int n, int x, long long v) {
    for (; x <= n; x += x & -x)
        tree[x] += v;
}

long long fenwickSum(vector<long long>& tree, int x) {
    long long res = 0;
    for (; x > 0; x -= x & -x)
        res += tree[x];
    return res;
}

long long fenwickQuery(vector<long long>& tree, int l, int r) {
    return fenwickSum(tree, r) - fenwickSum(tree, l - 1);
}

/**
 * 树状数组 - 区间修改 + 区间查询
 * 使用两个树状数组维护差分
 */
void fenwickRangeInit(vector<long long>& t1, vector<long long>& t2, int& n, int _n) {
    n = _n;
    t1.resize(n + 2);
    t2.resize(n + 2);
}

void fenwickRangeAddHelper(vector<long long>& t, int n, int x, long long v) {
    for (; x <= n; x += x & -x) t[x] += v;
}

long long fenwickRangeSumHelper(vector<long long>& t, int x) {
    long long res = 0;
    for (; x > 0; x -= x & -x) res += t[x];
    return res;
}

void fenwickRangeAdd(vector<long long>& t1, vector<long long>& t2, int n, int l, int r, long long v) {
    fenwickRangeAddHelper(t1, n, l, v);
    fenwickRangeAddHelper(t1, n, r + 1, -v);
    fenwickRangeAddHelper(t2, n, l, v * (l - 1));
    fenwickRangeAddHelper(t2, n, r + 1, -v * r);
}

long long fenwickRangePrefix(vector<long long>& t1, vector<long long>& t2, int x) {
    return fenwickRangeSumHelper(t1, x) * x - fenwickRangeSumHelper(t2, x);
}

long long fenwickRangeQuery(vector<long long>& t1, vector<long long>& t2, int l, int r) {
    return fenwickRangePrefix(t1, t2, r) - fenwickRangePrefix(t1, t2, l - 1);
}
