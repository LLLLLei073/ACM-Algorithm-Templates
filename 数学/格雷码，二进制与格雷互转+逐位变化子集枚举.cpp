#include <bits/stdc++.h>
using namespace std;
typedef unsigned long long ull;

/**
 * 格雷码 (Gray Code) — 相邻编码仅一个二进制位不同
 *
 * 核心性质: 任意两个相邻整数 k, k+1 的格雷码 gray(k) 与 gray(k+1) 恰好一位不同;
 *          且 n 位格雷码序列恰好覆盖全部 2^n 个取值 (一个哈密顿环)。
 *
 * 同算法多用途:
 *   1) 编码/解码: 二进制 ↔ 格雷码互转 (gray / invGray);
 *   2) 子集枚举: 按格雷码顺序枚举 2^n 个子集, 相邻子集只差一个元素,
 *      —— 用于状态压缩 DP / 扫描类题 (枚举全部掩码时减少状态差异);
 *   3) 逐位变化: 从 gray(k-1) 到 gray(k) 变化的位置 = ctz(k) (最低位1的编号),
 *      —— 用于汉诺塔、棋盘构造、硬件误码 (卡诺图) 等。
 *
 * 进阶 (注释参考): 均衡格雷码 (Balanced Gray Code) 用于"相邻两个子集权值和差距最小"
 *   的枚举 (如子集和/TSP 类优化), 需要额外维护, 此处不展开。
 * 前提条件：
 *   - 枚举用 1ULL<<n 防溢出（n≤63）；
 *   - 编码 k^(k>>1)、解码逐位累计异或；
 *   - 枚举 2^n 个编码为指数开销，n 需 ≤20 左右。
*/

// 二进制 -> 格雷码: gray(k) = k ^ (k >> 1)
inline ull toGray(ull x) { return x ^ (x >> 1); }

// 格雷码 -> 二进制 (逆变换): 逐位累计异或
inline ull fromGray(ull g) {
    ull x = 0;
    for (; g; g >>= 1) x ^= g;
    return x;
}

// 返回 n 位格雷码序列的第 k 个 (0 <= k < 2^n), 也可直接用 toGray(k)
inline ull kthGray(int n, ull k) {
    return toGray(k) & ((1ULL << n) - 1);
}

// 枚举全部 n 位格雷码: 依次调用 f(code, changedBit)
//   changedBit = 与上一个格雷码相比发生变化的那一位 (0 基), 第一个取 -1
//   由性质: 从 gray(k-1) 到 gray(k) 变化位 = __builtin_ctzll(k)
template <typename F>
void enumerateGray(int n, F f) {
    ull total = 1ULL << n;
    for (ull k = 0; k < total; k++) {
        int chg = (k == 0) ? -1 : __builtin_ctzll(k);
        f(toGray(k), chg);
    }
}

// 按格雷码顺序枚举 2^n 个子集掩码, 相邻掩码只差一个元素
// 用法: 对每个 mask 做增量式 DP 更新 (如集合划分 / 最优子集枚举)
inline vector<ull> allGrayMasks(int n) {
    vector<ull> res;
    res.reserve(1ULL << n);
    for (ull k = 0; k < (1ULL << n); k++) res.push_back(toGray(k));
    return res;
}

// ============================================================================
// 使用示例:
//   ull g  = toGray(5);      // 5 = 101 -> 111 (7)
//   ull k  = fromGray(g);    // 还原 5
//
//   // 枚举 4 位格雷码并打印变化位
//   enumerateGray(4, [](ull code, int chg) {
//       cout << bitset<4>(code) << " 变化位: " << chg << '\n';
//   });
//
//   // 用格雷码顺序枚举子集 (相邻子集仅一个元素差异)
//   int n = 3;
//   for (ull k = 0; k < (1ULL << n); k++) {
//       ull mask = toGray(k);
//       // 对 mask 做增量更新...
//   }
// ============================================================================
