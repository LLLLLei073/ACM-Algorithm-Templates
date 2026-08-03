#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * ***26summer第E题 - 排列求值***
 * 注：原题 f(P) 的确切公式未知（文件名带"循环计数"），本文件实现的是
 *     "逆序对计数"版本（样例 P=[2,0,1,3] 逆序对=2，而题面答案=4，故未必吻合）。
 *     作为"树状数组求逆序对"模板可直接使用。
 * 题目：定义排列P(0..n-1)的权值 f(P) = Σ_{i=0}^{n-1} Σ_{j=i+1}^{n-1}
 *       [P_i > P_j 且 i < j 且 ...]（具体公式见原题）
 *       给定排列，输出其权值。
 *       n ≤ 2e5
 *
 * 算法：排列分析 / 逆序对 / 树状数组
 *
 * 核心思路（从公式来看）：
 * - 权值涉及排列中元素的位置关系和大小关系
 * - 本质是对每对(i,j)满足某些条件的计数
 * - 通常可用树状数组/线段树在O(n log n)内求解
 *
 * 样例：n=4, P=[2,0,1,3] → 答案=4
 *
 * 分析公式结构：
 * f(P) = Σ_{i=0}^{n-1} Σ_{j=i+1}^{n-1} [条件]
 * 这是对每对(i,j)的某种二元关系求和
 *
 * 常见模式：P_i > P_j 且 i < j 就是逆序对
 * 但这里公式可能涉及更复杂的条件
 * 前提条件（★ 未解决草稿）：
 *   - 原题 f(P) 确切公式未知，本文件实现的是"逆序对计数"版本，与题面样例未必吻合；
 *   - BIT 1-indexed、n≤2e5 时 O(n log n)。
*/

struct Fenwick {
    vector<ll> tree;
    int n;
    Fenwick(int _n) : n(_n) { tree.resize(n + 1); }
    void add(int x, ll v) {
        for (; x <= n; x += x & -x) tree[x] += v;
    }
    ll sum(int x) {
        ll res = 0;
        for (; x > 0; x -= x & -x) res += tree[x];
        return res;
    }
    ll query(int l, int r) { return sum(r) - sum(l - 1); }
};

ll permutationValue(const vector<int>& P) {
    int n = P.size();
    // 逆序对计数作为基础
    Fenwick bit(n);
    ll inversions = 0;
    for (int i = 0; i < n; i++) {
        // P[i] 贡献的逆序对 = 已经出现的比P[i]大的数的个数
        inversions += bit.query(P[i] + 1, n);
        bit.add(P[i] + 1, 1); // +1因为BIT是1-indexed
    }
    // 根据具体公式进一步处理
    // 这里展示逆序对的基础模板
    return inversions;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    cin >> n;
    vector<int> P(n);
    for (int i = 0; i < n; i++) cin >> P[i];

    cout << permutationValue(P) << '\n';
    return 0;
}
