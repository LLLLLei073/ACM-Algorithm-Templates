#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * FHQ Treap（无旋 Treap / 平衡树）
 *
 * 用途（杭电多校6 K 题推箱子 等）：需要按 key 维护有序序列、支持插入/删除/
 * 区间操作（懒标记）的场合。split/merge 范式，期望深度 O(log n)。
 *
 * 前提条件：
 *   - 优先级用随机数（mt19937），避免退化；
 *   - 支持可重 key（相同 key 按插入顺序）；
 *   - 懒标记需根据具体问题自定义（本模板给出区间赋值等差数列标记的框架）。
 * 复杂度：插入/删除/split/merge 期望 O(log n)。
 */

mt19937 rng(chrono::steady_clock::now().time_since_epoch().count());

struct FHQNode {
    ll key, val;
    int pri, sz;
    int lc, rc;
    // 懒标记（按需自定义）
    bool hasTag = false;
    ll tagBase = 0, tagStep = 0; // 区间赋值为 base, base+step, base+2*step, ...

    FHQNode(ll k = 0, ll v = 0) : key(k), val(v), pri(rng()), sz(1), lc(0), rc(0) {}
};

struct FHQTreap {
    vector<FHQNode> t; // 1-indexed, 0 = null
    int root = 0;

    FHQTreap() { t.push_back(FHQNode()); t[0].sz = 0; } // dummy node 0, sz=0

    int newNode(ll key, ll val) {
        t.push_back(FHQNode(key, val));
        return (int)t.size() - 1;
    }
    void pushUp(int x) {
        if (x) t[x].sz = 1 + t[t[x].lc].sz + t[t[x].rc].sz;
    }
    void applyTag(int x, ll base, ll step) {
        if (!x) return;
        t[x].hasTag = true;
        t[x].tagBase = base;
        t[x].tagStep = step;
        t[x].val = base; // 节点自身的值更新（简化版，实际按需求调整）
    }
    void pushDown(int x) {
        if (!x || !t[x].hasTag) return;
        int lc = t[x].lc, rc = t[x].rc;
        int lsz = t[lc].sz;
        if (lc) applyTag(lc, t[x].tagBase, t[x].tagStep);
        if (rc) applyTag(rc, t[x].tagBase + (ll)(lsz + 1) * t[x].tagStep, t[x].tagStep);
        t[x].hasTag = false;
    }

    // 按 key 分裂：<= key 的去左树，> key 的去右树
    void splitByKey(int x, ll key, int& l, int& r) {
        if (!x) { l = r = 0; return; }
        pushDown(x);
        if (t[x].key <= key) {
            splitByKey(t[x].rc, key, t[x].rc, r);
            l = x;
        } else {
            splitByKey(t[x].lc, key, l, t[x].lc);
            r = x;
        }
        pushUp(x);
    }

    // 按大小分裂：前 k 个去左树
    void splitBySize(int x, int k, int& l, int& r) {
        if (!x) { l = r = 0; return; }
        pushDown(x);
        int lsz = t[t[x].lc].sz;
        if (lsz < k) {
            splitBySize(t[x].rc, k - lsz - 1, t[x].rc, r);
            l = x;
        } else {
            splitBySize(t[x].lc, k, l, t[x].lc);
            r = x;
        }
        pushUp(x);
    }

    int merge(int a, int b) {
        if (!a || !b) return a | b;
        pushDown(a); pushDown(b);
        if (t[a].pri > t[b].pri) {
            t[a].rc = merge(t[a].rc, b);
            pushUp(a);
            return a;
        } else {
            t[b].lc = merge(a, t[b].lc);
            pushUp(b);
            return b;
        }
    }

    void insert(ll key, ll val) {
        int l, r;
        splitByKey(root, key - 1, l, r);
        int node = newNode(key, val);
        root = merge(merge(l, node), r);
    }

    void erase(ll key) {
        int l, mid, r;
        splitByKey(root, key - 1, l, r);
        splitByKey(r, key, mid, r);
        if (mid) mid = merge(t[mid].lc, t[mid].rc); // 删除根，合并子树
        root = merge(merge(l, mid), r);
    }

    int size() { return t[root].sz; }

    // 查询第 k 小（1-indexed）
    ll kth(int k) {
        int l, mid, r;
        splitBySize(root, k - 1, l, r);
        splitBySize(r, 1, mid, r);
        ll res = t[mid].val;
        root = merge(merge(l, mid), r);
        return res;
    }
};
