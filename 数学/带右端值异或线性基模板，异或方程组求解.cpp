#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * 带右端值的异或线性基（增广线性基 / 异或线性方程组求解）
 *
 * 问题背景（杭电多校5 J 题 链上 Nim）：
 *   每个"局面"是一个 100 维 0/1 向量 v（各链长出现次数模 2），对应一个已知的
 *   异或值 S（局面 SG 值）。若干历史局面给出方程  v · G = S（G 为未知 SG 向量）。
 *   对每个询问向量 q，判断由这些方程能否唯一确定 q·G；能则输出该值，否则 -1。
 *
 * 做法：把每个基向量连同其"右端值贡献"一起维护（增广线性基）。
 *   - insert(v, s)：插入方程 v·G = s。若 v 可被已有基消成 0，则检查 s 是否一致；
 *   - query(v)：(是否唯一确定, 值)。把 v 沿基消元；若 v 能被完全消成 0，则累积的
 *     右端值即唯一解；否则 v 不在基的张成空间中，无法确定。
 *
 * 前提条件：
 *   - 向量维度 MAXBITS（本模板 bitset，改 105 即可覆盖 ≤100 维）；
 *   - 右端值、消元均为异或（模 2）；不一致（无解）时 insert 返回 false。
 * 复杂度：插入/询问 O(MAXBITS · 向量长度 / 64)。
 */

const int MAXBITS = 105;

bitset<MAXBITS> augBasisP[MAXBITS];
unsigned long long augBasisTag[MAXBITS];
bool augBasisHas[MAXBITS];

void augBasisInit() {
    memset(augBasisHas, 0, sizeof augBasisHas);
    memset(augBasisTag, 0, sizeof augBasisTag);
}

int augBasisHighbit(const bitset<MAXBITS>& v) {
    for (int i = MAXBITS - 1; i >= 0; i--)
        if (v.test(i)) return i;
    return -1;
}

bool augBasisInsert(bitset<MAXBITS> v, unsigned long long s) {
    for (int bit = MAXBITS - 1; bit >= 0; bit--) {
        if (!v.test(bit)) continue;
        if (!augBasisHas[bit]) { augBasisP[bit] = v; augBasisTag[bit] = s; augBasisHas[bit] = true; return true; }
        v ^= augBasisP[bit];
        s ^= augBasisTag[bit];
    }
    return s == 0;
}

pair<bool, unsigned long long> augBasisQuery(bitset<MAXBITS> v) {
    unsigned long long s = 0;
    for (int bit = MAXBITS - 1; bit >= 0; bit--) {
        if (!v.test(bit)) continue;
        if (!augBasisHas[bit]) return {false, 0};
        v ^= augBasisP[bit];
        s ^= augBasisTag[bit];
    }
    return {true, s};
}
