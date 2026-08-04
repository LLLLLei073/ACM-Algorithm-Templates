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

struct AugLinearBasis {
    bitset<MAXBITS> p[MAXBITS]; // p[i]: 最高位为 i 的基向量
    unsigned long long tag[MAXBITS]; // 该基向量组合对应的右端值
    bool has[MAXBITS];

    AugLinearBasis() { memset(has, 0, sizeof has); memset(tag, 0, sizeof tag); }

    // 返回最高位（从高到低扫描 bitset）
    static int highbit(const bitset<MAXBITS>& v) {
        for (int i = MAXBITS - 1; i >= 0; i--)
            if (v.test(i)) return i;
        return -1;
    }

    // 插入方程 v·G = s；若与已有方程矛盾返回 false（无解）
    bool insert(bitset<MAXBITS> v, unsigned long long s) {
        for (int bit = MAXBITS - 1; bit >= 0; bit--) {
            if (!v.test(bit)) continue;
            if (!has[bit]) { p[bit] = v; tag[bit] = s; has[bit] = true; return true; }
            v ^= p[bit];
            s ^= tag[bit];
        }
        return s == 0; // v 消成 0 但右端非 0 -> 矛盾
    }

    // 询问向量 v：返回 (是否唯一确定, 确定值)；否则 value 无意义
    pair<bool, unsigned long long> query(bitset<MAXBITS> v) {
        unsigned long long s = 0;
        for (int bit = MAXBITS - 1; bit >= 0; bit--) {
            if (!v.test(bit)) continue;
            if (!has[bit]) return {false, 0}; // 不在张成空间 -> 无法确定
            v ^= p[bit];
            s ^= tag[bit];
        }
        return {true, s}; // v 被完全消成 0，s 即唯一确定值
    }
};
