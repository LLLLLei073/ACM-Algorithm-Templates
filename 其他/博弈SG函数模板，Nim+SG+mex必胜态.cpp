#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * 博弈 SG 函数模板（Nim + SG + mex 必胜态判定）
 * ------------------------------------------------
 * 要点:
 *   Nim 游戏: 各堆石子异或和 != 0 则先手必胜。
 *   SG 函数:  sg[x] = mex{ sg[y] | x 一步可转移到 y }, 终局 sg[终态] = 0。
 *   多个独立子游戏并行: 总 SG = 各子游戏 SG 的异或, != 0 即先手必胜。
 * 复杂度: O(状态数 * 转移数)（每个状态做一次 mex）。
 * 用途（同算法多用途）:
 *   1) 取石子类（减法游戏）、图上博弈、DAG 上轮流移动棋子;
 *   2) SG 值本身可作计数/判定条件（H2-减数游戏2 一类题目, 常把"异或是否为 0"
 *      当作计数条件来数必胜走法/方案数, 而不只是判胜负）;
 *   3) DAG 倒推: 若状态数很多且是 DAG, 按拓扑序从终态倒推 sg, 避免递归爆栈。
 * 前提条件：
 *   - 状态有限，且转移构成 DAG（含环时需特殊处理，否则 SG 递归可能不终止）；
 *   - sg[x]=mex{后继 sg}，终态 sg=0；
 *   - 多独立子游戏整体 sg = 各子游戏 sg 异或，异或非零先手必胜；
 *   - Nim 异或非零必胜；反 Nim / 阶梯 Nim / Moore Nim_k 各有特殊条件（见函数注释）。
*/

// =====================================================================
// 减法游戏（取石子）: 每次可从一堆中取 moves 集合中任意一个数量, 取空者负。
//   sg(x) = mex{ sg(x - m) | m ∈ moves, m <= x },  sg(0) = 0
// =====================================================================
class SubtractionGame {
public:
    int maxState;
    vector<int> moves;                 // 可减的集合, 如 {1,2,3} 或 {1,3,5,7}
    vector<int> memo;                  // -1 表示未计算
    explicit SubtractionGame(int maxState_, const vector<int>& moves_)
        : maxState(maxState_), moves(moves_), memo(maxState_ + 1, -1) {}

    int sg(int x) {
        if (x == 0) return memo[0] = 0;
        if (memo[x] != -1) return memo[x];
        vector<int> seen;
        for (int m : moves)
            if (m <= x)
                seen.push_back(sg(x - m));
        sort(seen.begin(), seen.end());
        int g = 0;
        // mex: 最小的未出现过的非负整数
        for (int v : seen) {
            if (v == g) g++;
            else if (v > g) break;
        }
        return memo[x] = g;
    }
};

// 简单全局写法（每局开始前把 memo 重新初始化为 -1）:
//   vector<int> memo(MAXN, -1);
//   int sg(int x) {
//       if (memo[x] != -1) return memo[x];
//       set<int> st;
//       for (int m : moves) if (m <= x) st.insert(sg(x - m));
//       int g = 0;
//       while (st.count(g)) g++;
//       return memo[x] = g;
//   }

// 通用 mex: 输入可达状态的 SG 值集合, 返回最小未出现值
int mex(const vector<int>& reachable) {
    vector<int> a = reachable;
    sort(a.begin(), a.end());
    int g = 0;
    for (int v : a) {
        if (v == g) g++;
        else if (v > g) break;
    }
    return g;
}

// =====================================================================
// Nim 游戏: 多堆石子, 每步任选一堆取任意正整数个, 取最后一子者胜。
// 先手必胜 <=> 各堆石子数异或和 != 0
// =====================================================================
bool nimWin(const vector<int>& piles) {
    int x = 0;
    for (int p : piles) x ^= p;
    return x != 0;
}

// 多个独立子游戏（每个子游戏已有其 SG 值）: 总游戏先手必胜 <=> 异或和 != 0
bool multiGameWin(const vector<int>& sgs) {
    int x = 0;
    for (int g : sgs) x ^= g;
    return x != 0;
}

// =====================================================================
// Nim 变形
// =====================================================================

// 反 Nim (取最后一子者负):
//   若所有堆 <=1: 先手必胜 <=> 异或和 == 0 (即 size=1 的堆数为偶);
//   否则        : 先手必胜 <=> 异或和 != 0 (与正常 Nim 相同)
bool nimMisereWin(const vector<int>& piles) {
    int xr = 0; bool allLE1 = true;
    for (int p : piles) { xr ^= p; if (p > 1) allLE1 = false; }
    return allLE1 ? (xr == 0) : (xr != 0);
}

// 阶梯 Nim (Stair Nim): 第 i 级上的物品只能移到 i-1 级, 第 0 级为地面(移出消失)。
//   等价于只在"奇数级"上做正常 Nim (偶数级的移动可被对手对称抵消)。
//   piles[i] = 第 i 级物品数, 级号从 1 开始 (piles[0] 不用); 返回先手是否必胜
bool stairNimWin(const vector<int>& piles) {
    int xr = 0;
    for (int i = 1; i < (int)piles.size(); i += 2) xr ^= piles[i];
    return xr != 0;
}

// Moore's Nim_k (每步最多从 k 堆中取, 每堆取任意正整数个):
//   先手必败 <=> 每个二进制位上, 各堆该位的 1 的总数都是 (k+1) 的倍数
//   (即把各堆数按二进制逐位求和, 全部位和对 (k+1) 取模均为 0 则败)
bool mooreNimWin(const vector<int>& piles, int k) {
    int m = k + 1;
    int cnt[32] = {0};
    for (int p : piles)
        for (int b = 0; b < 31; b++)
            if ((p >> b) & 1) cnt[b]++;
    for (int b = 0; b < 31; b++)
        if (cnt[b] % m != 0) return true; // 存在非零位 -> 必胜
    return false;                          // 全零 -> 必败
}

// =====================================================================
// 应用注释:
//   - DAG 博弈: 状态构成 DAG 时, 按拓扑序倒推 sg（后序 DFS 亦可）, 避免深递归;
//   - H2-减数游戏2: 这类题不仅问胜负, 还可能问"必胜方案数 / 步数 / 第几个可达态",
//     此时把"异或不为 0"当作计数条件来枚举与筛选必胜走法;
//   - 多个子游戏并行（多堆取石子、多枚棋子独立移动）直接异或各子游戏的 sg。
// =====================================================================
