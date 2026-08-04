#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * =========================================================
 * 后缀自动机 (Suffix Automaton, SAM)
 * ---------------------------------------------------------
 * 用途:
 *  1. 子串统计
 *     - 本质不同子串个数 = Σ_{状态 i>=1} (len[i] - len[link[i]])
 *     - 每个子串在原串中的出现次数 = 其所在状态的 endpos 集合大小
 *  2. endpos 集合
 *     - 每个状态代表的所有子串具有完全相同的 endpos 集合
 *     - 通过 parent 树 (link) 按 len 降序累计 cnt, 得到每个状态的出现次数
 *     - 也可维护 endpos 中的最大/最小位置, 用于区间覆盖类问题
 *  3. 最长公共子串
 *     - 对另一个串 T 在 SAM 上跑匹配, 维护当前最长匹配长度
 *  4. 不同子串计数 / 第 k 小子串 / 最小表示法 / 本质不同回文分析 等
 *
 * 构造复杂度: O(n * 字符集大小) 时间与空间。
 * 若字符集很大, 可将转移改为 unordered_map。
 *
 * 实现说明: 用 vector<array<int,26>> 存转移, 初始化 fill(-1) 表示无转移,
 *           避免原先 vector<SAMNode> 中 resize(2n) 与 push_back 混用导致
 *           的重复分配, 以及 SAMNode 内含 next[26] 整块拷贝克隆的隐患。
 * =========================================================
 * 前提条件：
 *   - 默认小写 26 字符集（next[26] / ch-'a' 可改）；
 *   - 状态数约 2n-1，空间 O(n·字符集)；
 *   - endpos 集合思想：parent 树按 len 降序累计 cnt 得每个状态出现次数。
*/

// ============ 后缀自动机 (自由函数版) ============
vector<array<int, 26>> samNext;
vector<int> samLen, samLink, samCnt;
int samLast;

void samInit() {
    samNext.clear(); samLen.clear(); samLink.clear(); samCnt.clear();
    samNext.push_back(array<int, 26>());
    samNext[0].fill(-1);
    samLen.push_back(0);
    samLink.push_back(-1);
    samCnt.push_back(0);
    samLast = 0;
}

void samExtend(int c) {
    int cur = samNext.size();
    samNext.push_back(array<int, 26>());
    samNext[cur].fill(-1);
    samLen.push_back(samLen[samLast] + 1);
    samLink.push_back(0);
    samCnt.push_back(1);

    int p = samLast;
    while (p != -1 && samNext[p][c] == -1) {
        samNext[p][c] = cur;
        p = samLink[p];
    }
    if (p == -1) {
        samLink[cur] = 0;
    } else {
        int q = samNext[p][c];
        if (samLen[p] + 1 == samLen[q]) {
            samLink[cur] = q;
        } else {
            int clone = samNext.size();
            samNext.push_back(samNext[q]);
            samLen.push_back(samLen[p] + 1);
            samLink.push_back(samLink[q]);
            samCnt.push_back(0);
            while (p != -1 && samNext[p][c] == q) {
                samNext[p][c] = clone;
                p = samLink[p];
            }
            samLink[q] = samLink[cur] = clone;
        }
    }
    samLast = cur;
}

void samBuild(const string& s) {
    for (char ch : s) samExtend(ch - 'a');
}

long long samCountDistinctSubstrings() {
    long long ans = 0;
    for (int i = 1; i < (int)samLen.size(); i++)
        ans += samLen[i] - samLen[samLink[i]];
    return ans;
}

void samBuildEndposCount() {
    int sz = samLen.size();
    vector<int> order(sz);
    iota(order.begin(), order.end(), 0);
    sort(order.begin(), order.end(),
         [&](int a, int b) { return samLen[a] > samLen[b]; });
    for (int v : order)
        if (samLink[v] != -1) samCnt[samLink[v]] += samCnt[v];
}

int samLongestCommonSubstring(const string& t) {
    int v = 0, l = 0, best = 0;
    for (char ch : t) {
        int c = ch - 'a';
        while (v != -1 && samNext[v][c] == -1) {
            v = samLink[v];
            if (v != -1) l = samLen[v];
        }
        if (v == -1) { v = 0; l = 0; continue; }
        v = samNext[v][c];
        l++;
        if (l > best) best = l;
    }
    return best;
}

bool samContains(const string& t) {
    return samLongestCommonSubstring(t) == (int)t.size();
}

// ============ 线段树: 区间最大子段和 (附属工具, 自由函数版) ============
struct SegNode {
    ll sum;
    ll maxPref;
    ll maxSuff;
    ll maxSub;
};

SegNode segMerge(const SegNode& L, const SegNode& R) {
    SegNode res;
    res.sum = L.sum + R.sum;
    res.maxPref = max(L.maxPref, L.sum + R.maxPref);
    res.maxSuff = max(R.maxSuff, R.sum + L.maxSuff);
    res.maxSub = max({L.maxSub, R.maxSub, L.maxSuff + R.maxPref});
    return res;
}

vector<SegNode> segTree;
int segN;

void segBuild(int rt, int l, int r, const vector<ll>& a) {
    if (l == r) {
        segTree[rt] = {a[l], max(0LL, a[l]), max(0LL, a[l]), max(0LL, a[l])};
        return;
    }
    int mid = (l + r) / 2;
    segBuild(rt * 2, l, mid, a);
    segBuild(rt * 2 + 1, mid + 1, r, a);
    segTree[rt] = segMerge(segTree[rt * 2], segTree[rt * 2 + 1]);
}

void segInit(const vector<ll>& a) {
    segN = a.size();
    segTree.resize(4 * max(1, segN));
    if (segN > 0) segBuild(1, 0, segN - 1, a);
}

SegNode segQuery(int L, int R, int rt, int l, int r) {
    if (L <= l && r <= R) return segTree[rt];
    int mid = (l + r) / 2;
    if (R <= mid) return segQuery(L, R, rt * 2, l, mid);
    if (L > mid) return segQuery(L, R, rt * 2 + 1, mid + 1, r);
    return segMerge(segQuery(L, R, rt * 2, l, mid),
                    segQuery(L, R, rt * 2 + 1, mid + 1, r));
}

SegNode segQuery(int L, int R) {
    return segQuery(L, R, 1, 0, segN - 1);
}

/**
 * =========================================================
 * 应用示例: 26summer-L题 子串的子串 (SAM + 线段树)
 * =========================================================
 * 题目：给定字符串S(长n)和序列a_1..a_n。q次询问，每次给字符串t。
 *       好区间[l,r]：t是S[l..r]的子串。
 *       求：(1)所有好区间的f(l,r)=Σa_i的最大值
 *           (2)所有好区间的f(l,r)之和 mod 998244353
 *       n ≤ 1e5, q ≤ 3e5, Σ|t| ≤ 3e5
 *
 * 算法：后缀自动机(SAM) / 后缀数组 + 线段树
 *
 * 核心思路：
 * - 对于每个t，需要找S中包含t的所有子串位置
 * - SAM可以高效地找到t在S中的所有出现位置的endpos集合
 * - endpos集合给出所有使t是S[l..r]子串的r位置
 * - 对于每个r，l必须满足：l ≤ r - |t| + 1 且在对应节点代表的区间内
 *
 * 用SAM处理：
 * 1. 对S建SAM，每个状态维护其endpos集合中的最大最小值
 * 2. 对每个查询t，在SAM上跑匹配找到对应状态
 * 3. 通过parent树的线段树合并得到endpos信息
 * 4. 计算最大子段和：用线段树维护前缀和的最值
 *
 * 或更简单的做法（适用于本题限制）：
 * - Σ|t| ≤ 3e5，可以用KMP找到t在S中的所有出现位置
 * - 对每个出现位置，扩展区间并计算f(l,r)
 * - 用RMQ/线段树维护区间和的最值
 *
 * 查询处理：
 * 1. 对每个t，在SAM上匹配找到endpos集合
 * 2. 对每个出现位置r，枚举合法的l范围
 * 3. 用线段树查询区间[l,r]的最大子段和（或直接O(1)前缀和）
 * 4. 求和需要对所有贡献取模 (MOD = 998244353)
 *
 * 由于t的总长度 ≤ 3e5，可以在SAM上线性处理所有匹配。
 * 但计算最值的朴素做法是O(出现次数 × 区间长度)，可能超时。
 * 需要利用endpos的性质优化：
 * - SAM节点代表的所有子串有相同的endpos集合
 * - 对每个r，l的范围是一个连续区间
 * - 可以在线段树上做批量查询
 *
 * 代码结构说明：
 * - SAM 使用上方自由函数版实现（已重写修正 bug：
 *   原题解 st 用 vector<SAMNode> 且同时 resize(2n) 又 push_back 导致重复分配，
 *   SAMNode 内含 next[26] 数组在 push_back 时整块拷贝克隆节点；
 *   现改为 vector<array<int,26>> 转移 + 独立 len/link/cnt 向量。）
 * - SegmentTree (最大子段和) 使用上方自由函数版实现。
 * =========================================================
 */
