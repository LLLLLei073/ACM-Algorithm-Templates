#include <bits/stdc++.h>
using namespace std;

/**
 * 并查集 (Disjoint Set Union / Union-Find)
 * 支持路径压缩和按秩合并
 * 前提条件：
 *   - 节点编号 1..n（数组开 n+1）；
 *   - 带权并查集要求权值满足可合并/可传递关系（value[a]-value[b]=w）；
 *   - 路径压缩后 find 均摊 O(α(n))。
*/
void dsuInit(vector<int>& parent, vector<int>& sz, int n) {
    parent.resize(n + 1);
    sz.resize(n + 1, 1);
    iota(parent.begin(), parent.end(), 0);
}

int dsuFind(vector<int>& parent, int x) {
    return parent[x] == x ? x : parent[x] = dsuFind(parent, parent[x]);
}

bool dsuUnite(vector<int>& parent, vector<int>& sz, int a, int b) {
    a = dsuFind(parent, a), b = dsuFind(parent, b);
    if (a == b) return false;
    if (sz[a] < sz[b]) swap(a, b);
    parent[b] = a;
    sz[a] += sz[b];
    return true;
}

bool dsuSame(vector<int>& parent, int a, int b) {
    return dsuFind(parent, a) == dsuFind(parent, b);
}

/**
 * 带权并查集 (维护到根节点的距离)
 * 常用场景：模拟链式关系、模运算
 */
void wdsuInit(vector<int>& parent, vector<int>& sz, vector<long long>& weight, int n) {
    parent.resize(n + 1);
    sz.resize(n + 1, 1);
    weight.resize(n + 1, 0);
    iota(parent.begin(), parent.end(), 0);
}

pair<int, long long> wdsuFind(vector<int>& parent, vector<long long>& weight, int x) {
    if (parent[x] == x) return {x, 0};
    auto [root, w] = wdsuFind(parent, weight, parent[x]);
    parent[x] = root;
    weight[x] += w;
    return {root, weight[x]};
}

bool wdsuUnite(vector<int>& parent, vector<int>& sz, vector<long long>& weight, int a, int b, long long w) {
    auto [ra, wa] = wdsuFind(parent, weight, a);
    auto [rb, wb] = wdsuFind(parent, weight, b);
    if (ra == rb) return false;
    if (sz[ra] < sz[rb]) {
        swap(ra, rb);
        swap(wa, wb);
        w = -w;
    }
    parent[rb] = ra;
    weight[rb] = wa - wb - w;
    sz[ra] += sz[rb];
    return true;
}
