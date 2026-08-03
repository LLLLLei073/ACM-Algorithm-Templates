#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * =========================================================
 * 后缀数组 (Suffix Array): SA + rank + height + RMQ 求 LCP
 * ---------------------------------------------------------
 * 用途:
 *  1. 任意两个后缀 (位置 i, j) 的 LCP:
 *     按 rk 定位后 = height 区间最小值, 用 ST 表 O(1) 查询。
 *  2. 最长重复子串 = height 的最大值。
 *  3. 本质不同子串个数 = n(n+1)/2 - Σ height  (countDistinct)。
 *  4. 字典序第 k 小子串: 按 SA 顺序, 每个后缀贡献 n-sa[i]-h[i]
 *     个新子串, 累加定位 (kthSubstring)。
 *  5. 配合二分 / 并查集解决"可重叠/不可重叠最长重复子串"等经典题。
 *
 * 复杂度:
 *  构建     O(n log n)  (倍增 + 基数排序)
 *  height  O(n)         (Kasai 算法)
 *  ST 表   O(n log n) 预处理, LCP 查询 O(1)
 *
 * 实现说明:
 *  · 末尾补一个小于所有字符的哨兵 '$', 对循环移位排序 (cp-algorithms
 *    标准做法), 得到 SA 后去掉哨兵对应项。
 *  · h[i] = LCP(sa[i], sa[i-1]), h[0] = 0; 任意两后缀的 LCP
 *    即为 h 数组区间最小值 (ST 表 / RMQ)。
 * =========================================================
 * 前提条件：
 *   - 字符串非空（空串需特判）；
 *   - 倍增法 O(n log n) 建 SA；
 *   - h[i] = lcp(sa[i], sa[i-1])（h[0]=0）；
 *   - 任意两后缀 LCP = 区间 RMQ 最小值（O(1) 查询）。
*/

struct SuffixArray {
    int n;
    string s;
    vector<int> sa, rk, h; // sa: 后缀排序; rk[i] = i 在 sa 中的排名
                           // h[i] = LCP(sa[i], sa[i-1]), h[0]=0
    vector<int> lg;
    vector<vector<int>> st; // ST 表维护 h 区间最小值

    // 倍增 + 基数排序构建 SA (内部给 s 末尾加哨兵 '$', 需小于所有字符)
    static vector<int> buildSA(const string& str) {
        string t = str + "$";
        int nn = (int)t.size();
        vector<int> p(nn), c(nn), cnt(max(256, nn), 0);
        // 第一轮: 按单个字符排序
        for (int i = 0; i < nn; i++) cnt[(unsigned char)t[i]]++;
        for (int i = 1; i < 256; i++) cnt[i] += cnt[i - 1];
        for (int i = 0; i < nn; i++) p[--cnt[(unsigned char)t[i]]] = i;
        c[p[0]] = 0;
        int cls = 1;
        for (int i = 1; i < nn; i++) {
            if (t[p[i]] != t[p[i - 1]]) cls++;
            c[p[i]] = cls - 1;
        }
        // 倍增: 已按前 k 个字符排序, 扩展到 2k 个
        vector<int> pn(nn), cn(nn);
        for (int k = 1; k < nn; k <<= 1) {
            for (int i = 0; i < nn; i++) { // 第二关键字 = 前 k 个字符的偏移
                pn[i] = p[i] - k;
                if (pn[i] < 0) pn[i] += nn;
            }
            fill(cnt.begin(), cnt.begin() + cls, 0); // 基数排序
            for (int i = 0; i < nn; i++) cnt[c[pn[i]]]++;
            for (int i = 1; i < cls; i++) cnt[i] += cnt[i - 1];
            for (int i = nn - 1; i >= 0; i--) p[--cnt[c[pn[i]]]] = pn[i];
            cn[p[0]] = 0;
            cls = 1;
            for (int i = 1; i < nn; i++) {
                pair<int, int> cur = {c[p[i]], c[(p[i] + k) % nn]};
                pair<int, int> prv = {c[p[i - 1]], c[(p[i - 1] + k) % nn]};
                if (cur != prv) cls++;
                cn[p[i]] = cls - 1;
            }
            c.swap(cn);
        }
        // p[0] 是哨兵 '$' 所在位置, 其余项即后缀排序
        return vector<int>(p.begin() + 1, p.end());
    }

    // 构建 sa / rk / h, 并预处理 ST 表
    void build(const string& str) {
        s = str;
        n = (int)s.size();
        if (n == 0) return;
        sa = buildSA(s);
        rk.assign(n, 0);
        for (int i = 0; i < n; i++) rk[sa[i]] = i;
        // Kasai 算法求 height (O(n)): h[i] = LCP(sa[i], sa[i-1])
        h.assign(n, 0);
        int k = 0;
        for (int i = 0; i < n; i++) {
            if (rk[i] == 0) { k = 0; continue; }
            int j = sa[rk[i] - 1];
            while (i + k < n && j + k < n && s[i + k] == s[j + k]) k++;
            h[rk[i]] = k;
            if (k) k--;
        }
        buildRMQ();
    }

    void buildRMQ() {
        lg.assign(n + 1, 0);
        for (int i = 2; i <= n; i++) lg[i] = lg[i / 2] + 1;
        int K = lg[n] + 1;
        st.assign(n, vector<int>(K));
        for (int i = 0; i < n; i++) st[i][0] = h[i];
        for (int j = 1; j < K; j++)
            for (int i = 0; i + (1 << j) - 1 < n; i++)
                st[i][j] = min(st[i][j - 1], st[i + (1 << (j - 1))][j - 1]);
    }

    // h[l..r] 区间最小值 (l, r 均为 0-indexed)
    int rmq(int l, int r) {
        int k = lg[r - l + 1];
        return min(st[l][k], st[r - (1 << k) + 1][k]);
    }

    // 位置 i, j 两个后缀的 LCP (ST 表 RMQ, O(1))
    int lcp(int i, int j) {
        if (i == j) return n - i;
        int a = rk[i], b = rk[j];
        if (a > b) swap(a, b);
        // LCP(sa[a], sa[b]) = min(h[a+1 .. b])
        return rmq(a + 1, b);
    }

    // 本质不同子串个数 = n(n+1)/2 - Σ height
    long long countDistinct() {
        long long total = 1LL * n * (n + 1) / 2;
        for (int i = 0; i < n; i++) total -= h[i];
        return total;
    }

    // 字典序第 k 小子串 (1-indexed); 不存在返回空串
    string kthSubstring(long long k) {
        long long seen = 0;
        for (int i = 0; i < n; i++) {
            long long cur = (long long)(n - sa[i]) - h[i]; // 该后缀新增子串数
            if (k <= seen + cur) {
                long long len = h[i] + (k - seen);
                return s.substr(sa[i], len);
            }
            seen += cur;
        }
        return "";
    }
};

/**
 * 用法示例:
 *   SuffixArray sa;
 *   sa.build("banana");
 *   int x = sa.lcp(1, 3);              // "anana" 与 "ana" 的 LCP = 3
 *   ll  c = sa.countDistinct();        // 本质不同子串数
 *   string kth = sa.kthSubstring(7);   // 字典序第 7 小子串
 */
