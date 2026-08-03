#include <bits/stdc++.h>
using namespace std;

/**
 * ***26summer第G题 - 精度误差？！***
 * ★ 未解决：目前仅实现 n=1..3 特例（2点/三角形/正四面体）；n≥4 的一般构造（≤2n+2 点、每点恰好 n 个单位距离邻居）未完成。
 * 题目：构造三维空间中不超过2n+2个点，使每个点恰好有n个距离为1的邻居。
 *       n ≤ 100，T ≤ 100。容许误差ε=0.01。
 *
 * 算法：构造几何体 / 图嵌入
 *
 * 核心思路：
 * - n=1: 两个点距离为1，每点有1个邻居
 * - n=2: 等边三角形（边长1），每点有2个邻居
 * - n=3: 正四面体（边长1），每点有3个邻居
 * - n=4: 正八面体？n=5: 正二十面体（题图所示）
 * - 规律：利用正多面体或高维正则图形的三维投影
 *
 * 构造方法：
 * - 对于一般的n，可以采用"两两距离为1的团"的叠加
 * - 或者利用正则单纯形：在d维空间中可以嵌入d+1个点
 * - 三维空间中，最大完全图只有4个点（正四面体）
 * - 因此对于n>3，需要更复杂的构造
 *
 * 一种通用构造：用正n+1边形的3D嵌入或分层构造
 * - 将点放在两个平行的圆上
 * - 或利用正则图形的笛卡尔积
 */

struct Point3D {
    double x, y, z;
};

// 生成n+1个两两距离为1的点（正则单纯形，只能做到4个在3D中）
vector<Point3D> regularSimplex(int n) {
    vector<Point3D> pts;
    // n=1: 两个点
    if (n == 1) {
        pts.push_back({0, 0, 0});
        pts.push_back({1, 0, 0});
        return pts; // 2 points, each has 1 neighbor
    }
    // n=2: 等边三角形
    if (n == 2) {
        pts.push_back({0, 0, 0});
        pts.push_back({1, 0, 0});
        pts.push_back({0.5, sqrt(3.0) / 2, 0});
        return pts; // 3 points, each has 2 neighbors
    }
    // n=3: 正四面体
    if (n == 3) {
        pts.push_back({0.5, 0, -0.353553391});
        pts.push_back({-0.5, 0, -0.353553391});
        pts.push_back({0, 0.5, 0.353553391});
        pts.push_back({0, -0.5, 0.353553391});
        return pts; // 4 points, each has 3 neighbors
    }
    return pts; // n>3 needs more complex construction
}

/**
 * 对于n≥4的通用构造策略：
 * - 可以考虑使用正多面体或它们的组合
 * - 另一个思路：用完全二分图K_{n,n}的3D嵌入
 * - 或利用距离正则图的概念
 *
 * 观察题目给的样例：
 * - n=5用了12个点（正二十面体）
 * - 这提示我们可以用对称多面体来实现任意n
 * - 实际上2n+2的上界暗示了某种线性构造
 */
