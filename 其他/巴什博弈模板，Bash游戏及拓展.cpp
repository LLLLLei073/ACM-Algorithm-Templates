#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * 巴什博弈 (Bash Game) 及拓展
 * ------------------------------------------------
 * 经典: n 个物品, 两人轮流取, 每次取 1..m 个, 取最后一个者胜。
 *   先手必胜 <=> n % (m+1) != 0   (败态: n 是 m+1 的倍数)
 *
 * 同算法多用途/拓展:
 *   1) 反巴什(取最后者负): 败 <=> (n-1) % (m+1) == 0, 即 n % (m+1) == 1;
 *   2) 每次取 [L, R] 个: 当 L=1 时退化为经典(败态为 (R+1) 的倍数);
 *      一般 [L,R] 或任意取数集合 -> 用 SG (见下方 BashSetGame / 博弈SG函数模板);
 *   3) 多堆巴什 / 阶梯巴什: 各堆 SG 异或合成 (见 博弈SG函数模板)。
 * 前提条件：
 *   - 经典巴什：每次取 1..m 且 m≥1，n%(m+1)≠0 先手必胜；
 *   - 反巴什（取最后者负）：n%(m+1)==1 为败态；
 *   - 任意取数集合退化为减法游戏，用 SG 判定。
*/

// 经典巴什: n 个物品每次取 1..m, 取最后一子者胜。返回先手是否必胜
bool bashWin(ll n, ll m) { return n % (m + 1) != 0; }

// 反巴什(取最后一子者负): 返回先手是否必胜
//   败 <=> n % (m+1) == 1 (目标是留给对手 1 个)
bool bashWinMisere(ll n, ll m) { return n % (m + 1) != 1; }

// 取数集合 S (任意子集, 每次可取 S 中任一不超过当前堆数的数量) 的巴什:
//   退化为减法游戏, 用 SG 判定: 必胜 <=> sg(n) != 0
//   O(n * |S|) 预处理
// 取数集合巴什博弈: 退化为减法游戏, 用 SG 判定: 必胜 <=> sg(n) != 0
//   O(n * |S|) 预处理
// 状态: S=取数集合, sg=SG值表(-1未计算)
void bashSetGameInit(vector<int>& S, vector<int>& sg, int maxN, const vector<int>& moveSet) {
    S = moveSet;
    sg.assign(maxN + 1, -1);
}
int bashSetGameCalc(const vector<int>& S, vector<int>& sg, int x) {
    if (x < 0) return 0;
    if (sg[x] != -1) return sg[x];
    set<int> st;
    for (int t : S) if (t <= x) st.insert(bashSetGameCalc(S, sg, x - t));
    int g = 0;
    while (st.count(g)) g++;
    return sg[x] = g;
}
bool bashSetGameWin(const vector<int>& S, vector<int>& sg, int x) { return bashSetGameCalc(S, sg, x) != 0; }

// ============================================================================
// 使用示例:
//   bashWin(10, 3);            // 10%4=2 !=0 -> 先手必胜
//   bashWinMisere(10, 3);      // 10%4=2 !=1 -> 先手必胜(反巴什)
//   vector<int> S, sg; bashSetGameInit(S, sg, 100, {1,3,5}); bashSetGameWin(S, sg, 10);  // 取数集合 {1,3,5} 是否必胜
// ============================================================================
