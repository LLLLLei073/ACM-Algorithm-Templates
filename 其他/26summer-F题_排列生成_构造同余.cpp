#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * ***26summer第F题 - 排列生成***
 * ★ 未解决：computeF 未实现（依赖 26summer-E 的 f(P) 定义，而该定义未知），构造逻辑无法运行。
 * 题目：给定排列P(0..n-1)及k,x，构造排列P'满足：
 *       1. P'_k = x (第k个元素为x)
 *       2. f(P') ≡ f(P) (mod n)，其中f是排列的权值函数
 *       n ≤ 2e5，若无解输出-1
 *
 * 算法：构造 / 置换 / 同余分析
 *
 * 核心思路：
 * - 先理解f(P)的定义（与E题相同）
 * - 需要构造一个满足位置约束且权值模n不变的排列
 * - 通过交换/调整元素来同时满足两个条件
 *
 * 样例：n=4, k=1, x=3, P=[2,0,1,3] → P'=[0,3,1,2]
 *
 * 构造策略：
 * - 先构造任意满足P'_k=x的排列
 * - 再通过交换调整使f(P') mod n = f(P) mod n
 * - 如果初始f值已经满足条件则直接输出
 * - 否则找一个交换对使权值变化量为目标差值
 * 前提条件（★ 未解决草稿）：
 *   - computeF 依赖 26summer-E 的 f(P) 定义（未知），构造无法运行；
 *   - O(n²) 枚举在 n≤2e5 下超时。
*/

ll computeF(const vector<int>& P) {
    int n = P.size();
    // 与E题相同的权值计算
    ll val = 0;
    // ...具体公式实现
    return val;
}

vector<int> constructP(const vector<int>& P, int n, int k, int x) {
    ll target = computeF(P) % n;

    // 初始构造：将P的副本修改为P'[k]=x
    vector<int> P_prime = P;
    // 找到x在P中的位置
    int pos_x = find(P.begin(), P.end(), x) - P.begin();

    if (pos_x != k) {
        swap(P_prime[k], P_prime[pos_x]);
    }

    // 检查权值是否满足
    if (computeF(P_prime) % n == target) {
        return P_prime;
    }

    // 尝试调整：交换两个相邻元素通常改变权值
    // 需要枚举所有可能的调整直到满足条件
    for (int i = 0; i < n; i++) {
        if (i == k) continue;
        for (int j = i + 1; j < n; j++) {
            if (j == k) continue;
            swap(P_prime[i], P_prime[j]);
            if (computeF(P_prime) % n == target) {
                return P_prime;
            }
            swap(P_prime[i], P_prime[j]); // 恢复
        }
    }

    return {}; // 无解
}
