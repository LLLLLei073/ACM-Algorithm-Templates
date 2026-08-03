#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * 数位 DP — 记忆化搜索 (limit / lead 状态)
 *
 * 框架: dfs(pos, st, tight, lead)
 *   pos   : 从高位开始的第几位 (0-based, 或从低位);
 *   st    : 与数字相关的条件状态 (某数字次数 / 和 / 是否含模式等);
 *   tight : 前面是否贴着上界 (影响当前位可填范围 0..up);
 *   lead  : 前面是否全是前导零 (影响"0 是否计入/是否有前导限制")。
 *
 * 记忆化要点: 仅当 !tight && !lead 时才存取 memo, 否则直接递归。
 * 复杂度: O(位数 × 状态数 × 10)。
 *
 * 同算法多用途:
 *   1) 统计 [0..n] 中满足某数字性质的数量 (数位和/次数/连续段);
 *   2) 数位 DP 转移拍平成向量后用矩阵快速幂 / 线段树支持大范围与带修 (H3-1008);
 *   3) 处理"不含某串""整除某数"等约束。
 * 前提条件：
 *   - 数字先 to_string 从高位处理；
 *   - memo 只在 !tight && !lead 时存取（否则结果受边界影响不能复用）；
 *   - 状态维度（位数×状态数）需可控。
*/

// 示例: 统计 [0..n] 中数字 d 出现的次数 (0 ≤ d ≤ 9)
ll countDigit(ll n, int d) {
    string s = to_string(n);
    int len = (int)s.size();
    ll memo[20][20][2][2];
    memset(memo, -1, sizeof memo);

    function<ll(int, int, bool, bool)> dfs =
        [&](int pos, int cnt, bool tight, bool lead) -> ll {
        if (pos == len) return cnt;
        ll& m = memo[pos][cnt][tight][lead];
        if (m != -1 && !tight && !lead) return m;

        int up = tight ? s[pos] - '0' : 9;
        ll res = 0;
        for (int dig = 0; dig <= up; dig++) {
            int add = (dig == d && (!lead || d != 0)) ? 1 : 0; // 前导零不统计 '0'
            res += dfs(pos + 1, cnt + add, tight && dig == up, lead && dig == 0);
        }
        if (!tight && !lead) m = res;
        return res;
    };
    return dfs(0, 0, true, true) + (d == 0 ? 1 : 0);
    // 注: 数 "0" 本身由一串前导零构成, 其中含一个数字 0, 需单独补 1。
}

// ============================================================================
// 通用模板骨架 (按需改状态):
//   // st 可为整数状态; lim/lead 用 bool 数组或按需记忆化
//   ll dfs(int pos, int st, bool lim, bool lead) {
//       if (pos == len) return st 满足 ? 1 : 0;
//       if (!lim && !lead && memo[pos][st] != -1) return memo[pos][st];
//       int up = lim ? s[pos]-'0' : 9;
//       ll res = 0;
//       for (int dig = 0; dig <= up; dig++)
//           res += dfs(pos+1, 新状态(st,dig), lim && dig==up, lead && dig==0);
//       if (!lim && !lead) memo[pos][st] = res;
//       return res;
//   }
// ============================================================================
