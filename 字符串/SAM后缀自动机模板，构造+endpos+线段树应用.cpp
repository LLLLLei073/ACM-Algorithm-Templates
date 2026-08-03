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

// ============ 后缀自动机 ============
struct SuffixAutomaton {
    vector<array<int, 26>> next; // 转移边, -1 表示不存在
    vector<int> len, link;       // len[i]: 状态 i 代表的最长子串长度
                                 // link[i]: parent 树 (后缀链接)
    vector<int> cnt;             // endpos 集合大小, extend 结束后可还原
    int last;                    // 最近插入的完整状态

    SuffixAutomaton() {
        // 初始状态 0 (空串)
        next.push_back(array<int, 26>());
        next[0].fill(-1);
        len.push_back(0);
        link.push_back(-1);
        cnt.push_back(0);
        last = 0;
    }

    // 插入一个字符, c 为字符偏移 (如 'a' -> 0)
    void extend(int c) {
        int cur = next.size();
        next.push_back(array<int, 26>());
        next[cur].fill(-1);
        len.push_back(len[last] + 1);
        link.push_back(0);
        cnt.push_back(1); // 完整状态初始贡献 1 个出现位置

        int p = last;
        while (p != -1 && next[p][c] == -1) {
            next[p][c] = cur;
            p = link[p];
        }
        if (p == -1) {
            link[cur] = 0;
        } else {
            int q = next[p][c];
            if (len[p] + 1 == len[q]) {
                link[cur] = q;
            } else {
                int clone = next.size();
                next.push_back(next[q]);
                len.push_back(len[p] + 1);
                link.push_back(link[q]);
                cnt.push_back(0); // 克隆状态不贡献新位置
                while (p != -1 && next[p][c] == q) {
                    next[p][c] = clone;
                    p = link[p];
                }
                link[q] = link[cur] = clone;
            }
        }
        last = cur;
    }

    // 按原串顺序插入完整字符串
    void build(const string& s) {
        for (char ch : s) extend(ch - 'a');
    }

    // 本质不同子串个数
    long long countDistinctSubstrings() {
        long long ans = 0;
        for (int i = 1; i < (int)len.size(); i++)
            ans += len[i] - len[link[i]];
        return ans;
    }

    // 还原 endpos 集合大小:
    // 结束后 cnt[i] = 状态 i 代表的子串在原串中的出现次数
    void buildEndposCount() {
        int sz = len.size();
        vector<int> order(sz);
        iota(order.begin(), order.end(), 0);
        // 按 len 降序排列, 等价于 parent 树自底向上
        sort(order.begin(), order.end(),
             [&](int a, int b) { return len[a] > len[b]; });
        for (int v : order)
            if (link[v] != -1) cnt[link[v]] += cnt[v];
    }

    // 模式串 T 与原串 S 的最长公共子串长度
    int longestCommonSubstring(const string& t) {
        int v = 0, l = 0, best = 0;
        for (char ch : t) {
            int c = ch - 'a';
            while (v != -1 && next[v][c] == -1) {
                v = link[v];
                if (v != -1) l = len[v];
            }
            if (v == -1) { v = 0; l = 0; continue; }
            v = next[v][c];
            l++;
            if (l > best) best = l;
        }
        return best;
    }

    // 判断 T 是否是 S 的子串
    bool contains(const string& t) {
        return longestCommonSubstring(t) == (int)t.size();
    }
};

// ============ 线段树: 区间最大子段和 (附属工具) ============
struct SegNode {
    ll sum;     // 区间和
    ll maxPref; // 最大前缀和 (可为空)
    ll maxSuff; // 最大后缀和 (可为空)
    ll maxSub;  // 最大子段和 (可为空)
};

struct SegmentTree {
    vector<SegNode> tree;
    int n;

    SegmentTree() {}
    SegmentTree(const vector<ll>& a) {
        n = a.size();
        tree.resize(4 * max(1, n));
        if (n > 0) build(1, 0, n - 1, a);
    }

    SegNode merge(const SegNode& L, const SegNode& R) {
        SegNode res;
        res.sum = L.sum + R.sum;
        res.maxPref = max(L.maxPref, L.sum + R.maxPref);
        res.maxSuff = max(R.maxSuff, R.sum + L.maxSuff);
        res.maxSub = max({L.maxSub, R.maxSub, L.maxSuff + R.maxPref});
        return res;
    }

    void build(int rt, int l, int r, const vector<ll>& a) {
        if (l == r) {
            tree[rt] = {a[l], max(0LL, a[l]), max(0LL, a[l]), max(0LL, a[l])};
            return;
        }
        int mid = (l + r) / 2;
        build(rt * 2, l, mid, a);
        build(rt * 2 + 1, mid + 1, r, a);
        tree[rt] = merge(tree[rt * 2], tree[rt * 2 + 1]);
    }

    SegNode query(int L, int R, int rt, int l, int r) {
        if (L <= l && r <= R) return tree[rt];
        int mid = (l + r) / 2;
        if (R <= mid) return query(L, R, rt * 2, l, mid);
        if (L > mid) return query(L, R, rt * 2 + 1, mid + 1, r);
        return merge(query(L, R, rt * 2, l, mid),
                     query(L, R, rt * 2 + 1, mid + 1, r));
    }

    SegNode query(int L, int R) {
        return query(L, R, 1, 0, n - 1);
    }
};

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
 * - SuffixAutomaton 使用上方模板中的实现（已重写修正 bug：
 *   原题解 st 用 vector<SAMNode> 且同时 resize(2n) 又 push_back 导致重复分配，
 *   SAMNode 内含 next[26] 数组在 push_back 时整块拷贝克隆节点；
 *   现改为 vector<array<int,26>> 转移 + 独立 len/link/cnt 向量。）
 * - SegmentTree (最大子段和) 使用上方模板中的实现。
 * =========================================================
 */
