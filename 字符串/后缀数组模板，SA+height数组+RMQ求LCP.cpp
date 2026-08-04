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

int saN;
string saStr;
vector<int> saSA, saRk, saH;
vector<int> saLg;
vector<vector<int>> saSt;

vector<int> saBuildSA(const string& str) {
    string t = str + "$";
    int nn = (int)t.size();
    vector<int> p(nn), c(nn), cnt(max(256, nn), 0);
    for (int i = 0; i < nn; i++) cnt[(unsigned char)t[i]]++;
    for (int i = 1; i < 256; i++) cnt[i] += cnt[i - 1];
    for (int i = 0; i < nn; i++) p[--cnt[(unsigned char)t[i]]] = i;
    c[p[0]] = 0;
    int cls = 1;
    for (int i = 1; i < nn; i++) {
        if (t[p[i]] != t[p[i - 1]]) cls++;
        c[p[i]] = cls - 1;
    }
    vector<int> pn(nn), cn(nn);
    for (int k = 1; k < nn; k <<= 1) {
        for (int i = 0; i < nn; i++) {
            pn[i] = p[i] - k;
            if (pn[i] < 0) pn[i] += nn;
        }
        fill(cnt.begin(), cnt.begin() + cls, 0);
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
    return vector<int>(p.begin() + 1, p.end());
}

void saBuildRMQ() {
    saLg.assign(saN + 1, 0);
    for (int i = 2; i <= saN; i++) saLg[i] = saLg[i / 2] + 1;
    int K = saLg[saN] + 1;
    saSt.assign(saN, vector<int>(K));
    for (int i = 0; i < saN; i++) saSt[i][0] = saH[i];
    for (int j = 1; j < K; j++)
        for (int i = 0; i + (1 << j) - 1 < saN; i++)
            saSt[i][j] = min(saSt[i][j - 1], saSt[i + (1 << (j - 1))][j - 1]);
}

int saRmq(int l, int r) {
    int k = saLg[r - l + 1];
    return min(saSt[l][k], saSt[r - (1 << k) + 1][k]);
}

void saBuild(const string& str) {
    saStr = str;
    saN = (int)saStr.size();
    if (saN == 0) return;
    saSA = saBuildSA(saStr);
    saRk.assign(saN, 0);
    for (int i = 0; i < saN; i++) saRk[saSA[i]] = i;
    saH.assign(saN, 0);
    int k = 0;
    for (int i = 0; i < saN; i++) {
        if (saRk[i] == 0) { k = 0; continue; }
        int j = saSA[saRk[i] - 1];
        while (i + k < saN && j + k < saN && saStr[i + k] == saStr[j + k]) k++;
        saH[saRk[i]] = k;
        if (k) k--;
    }
    saBuildRMQ();
}

int saLcp(int i, int j) {
    if (i == j) return saN - i;
    int a = saRk[i], b = saRk[j];
    if (a > b) swap(a, b);
    return saRmq(a + 1, b);
}

long long saCountDistinct() {
    long long total = 1LL * saN * (saN + 1) / 2;
    for (int i = 0; i < saN; i++) total -= saH[i];
    return total;
}

string saKthSubstring(long long k) {
    long long seen = 0;
    for (int i = 0; i < saN; i++) {
        long long cur = (long long)(saN - saSA[i]) - saH[i];
        if (k <= seen + cur) {
            long long len = saH[i] + (k - seen);
            return saStr.substr(saSA[i], len);
        }
        seen += cur;
    }
    return "";
}

/**
 * 用法示例:
 *   saBuild("banana");
 *   int x = saLcp(1, 3);              // "anana" 与 "ana" 的 LCP = 3
 *   ll  c = saCountDistinct();        // 本质不同子串数
 *   string kth = saKthSubstring(7);   // 字典序第 7 小子串
 */
