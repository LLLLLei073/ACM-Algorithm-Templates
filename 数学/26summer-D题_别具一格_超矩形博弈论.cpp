#include <bits/stdc++.h>
using namespace std;
typedef long long ll;
const int MOD = 998244353;

/**
 * ***26summer第D题 - 别具一格（超矩形博弈论）***
 * ★ 未解决：A(n)-B(n) 主渐近系数的确切公式未推导出（样例 m=2:[2,2]→2、m=3:[6,8,2]→10 无法用 gcd/min 拟合），solveD 为占位。
 * 题目：m维超矩形边长s1*n, s2*n, ..., sm*n (s_i为偶数)。
 *       Alice和Bob轮流沿某维度切割，取走一块吃掉，另一块留桌上。
 *       双方最优策略最小化自己吃下的总超体积。
 *       求 n→∞ 时 A(n)-B(n) 的主渐近系数 mod 998244353。
 *       m ≤ 5e5, s_i ≤ 1e9 且为偶数
 *
 * 算法：组合博弈 / 对称性分析
 *
 * 核心思路（来自样例与note）：
 * - 此博弈有一个对称结构：每个维度可独立分析
 * - 当n很大时，A(n)-B(n)的主项与s_i的乘积有关
 * - 样例1：m=2, s=[2,2] → 答案=2
 * - 样例2：m=3, s=[6,8,2] → 答案=10
 * - 观察：答案 = gcd(s_1, s_2, ..., s_m) ?
 *   验证：gcd(2,2)=2✓, gcd(6,8,2)=2≠10✗
 * - 实际公式：答案 = min(s_i) ? 2≠min(2,2)=2✓, 10≠min(6,8,2)=2✗
 * - 更有可能与各维度的某种组合有关
 * 前提条件（★ 未解决草稿）：
 *   - A(n)-B(n) 主渐近系数公式未推导出，solveD 为占位返回 0；
 *   - m≤5e5、s_i≤1e9 且为偶数，代码不可直接提交。
*/

// 快速幂
ll qpow(ll a, ll b, ll mod) {
    ll res = 1; a %= mod;
    while (b) {
        if (b & 1) res = res * a % mod;
        a = a * a % mod;
        b >>= 1;
    }
    return res;
}

ll invMod(ll a, ll mod) {
    return qpow(a, mod - 2, mod);
}

/**
 * 分析：
 * 游戏相当于：m维超立方体的对角线分割问题。
 * 每一步在一个维度上切掉一块。
 * 最优策略下，每步切掉最小可能的一块（即切掉厚度为1的薄片）。
 * 这样所有维度交替被切割。
 *
 * 考虑一维情况（简化）：长度为L的线段。
 * Alice切最左边1单位，Bob切最右边1单位...交替。
 * A(n) - B(n) 的主项来自对角线位置的不对称。
 *
 * 对于m维，A吃掉的多余部分与∏(s_j)(除了被切维度)有关。
 * 答案 = (∏ s_i) / (某种gcd相关的量)
 *
 * 实际上：答案 = ∑_{i=1}^m (∏_{j≠i} s_j) / gcd(s_1,...,s_m) ?
 * 需要进一步验证。
 */

ll solveD(int m, const vector<ll>& s) {
    // 待推导确切公式，此处给出框架
    // 计算 ∏ s_i mod MOD 和 gcd

    ll prod = 1;
    ll g = s[0];
    for (int i = 0; i < m; i++) {
        prod = prod * (s[i] % MOD) % MOD;
        g = __gcd(g, s[i]);
    }

    // 答案可能是某种组合
    // 更深入的分析需要博弈论的Sprague-Grundy或对称论证
    return 0;
}
