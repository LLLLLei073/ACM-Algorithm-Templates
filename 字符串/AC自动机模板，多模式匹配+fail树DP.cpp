#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * =========================================================
 * AC 自动机 (Aho-Corasick) -- 多模式串匹配 + fail 树 DP
 * ---------------------------------------------------------
 * 用途:
 *  1. 多模式匹配: 给定文本 s 和 m 个模式串, 一次扫描统计每个
 *     模式串在 s 中出现的次数 (O(|s|), 比逐个 KMP 快得多)。
 *  2. 返回文本中被匹配到了哪些模式串 (matchedPatterns)。
 *  3. fail 指针构成 fail 树: 每个结点唯一指向 fail[·] (最长真后缀),
 *     树上"路径"与"匹配"一一对应--
 *     · 匹配时经过的结点计数, 沿 fail 树自底向上 (拓扑序/BFS逆序)
 *       上传, 即可得到每个结点(模式串)在文本中的总出现次数。
 *     这是 fail 树 DP 的核心思想: 树上路径统计 = 匹配过程 (H1-E)。
 *
 * 复杂度:
 *  建 Trie   O(Σ|p_i|)
 *  建 fail   O(结点数 × 26)   (补全转移表, 匹配时跳转 O(1))
 *  匹配      O(|s|)
 *
 * 实现说明:
 *  · 用 vector<array<int,26>> 动态分配结点, 根为 0。
 *  · build() 会"补全"缺失转移: nxt[u][c] 为空时指向 nxt[fail[u]][c],
 *    使匹配无需 while 跳 fail, 直接 u = nxt[u][c]。
 *  · 默认字符集为小写字母; 其余字符集把 26 / ch-'a' 相应替换即可。
 * =========================================================
 * 前提条件：
 *   - 输入为"模式串集合 + 文本串"；
 *   - 默认小写 26 字符集（改 AC_ALPHA 与 ch-'a' 适配其他）；
 *   - fail 树统计：BFS 逆序自底向上累加即得各模式串出现次数。
*/

const int AC_ALPHA = 26;

vector<array<int, AC_ALPHA>> acNxt;
vector<int> acFail, acEndNode, acVis, acBfsOrder;
int acM;

int acNewNode() {
    acNxt.push_back({});
    acNxt.back().fill(0);
    acFail.push_back(0);
    acVis.push_back(0);
    return (int)acNxt.size() - 1;
}

void acInit() {
    acM = 0;
    acNxt.clear(); acFail.clear(); acVis.clear(); acBfsOrder.clear(); acEndNode.clear();
    acNewNode();
}

void acInsert(const string& p, int id) {
    if (id >= (int)acEndNode.size()) acEndNode.resize(id + 1, 0);
    acM = max(acM, id + 1);
    int u = 0;
    for (char ch : p) {
        int c = ch - 'a';
        if (!acNxt[u][c]) acNxt[u][c] = acNewNode();
        u = acNxt[u][c];
    }
    acEndNode[id] = u;
}

void acBuild() {
    queue<int> q;
    for (int c = 0; c < AC_ALPHA; c++)
        if (acNxt[0][c]) q.push(acNxt[0][c]);
    while (!q.empty()) {
        int u = q.front(); q.pop();
        acBfsOrder.push_back(u);
        for (int c = 0; c < AC_ALPHA; c++) {
            int v = acNxt[u][c];
            if (!v)
                acNxt[u][c] = acNxt[acFail[u]][c];
            else {
                acFail[v] = acNxt[acFail[u]][c];
                q.push(v);
            }
        }
    }
}

vector<int> acQuery(const string& s) {
    for (int u : acBfsOrder) acVis[u] = 0;
    int u = 0;
    for (char ch : s) {
        u = acNxt[u][ch - 'a'];
        acVis[u]++;
    }
    for (int i = (int)acBfsOrder.size() - 1; i >= 0; i--) {
        int v = acBfsOrder[i];
        acVis[acFail[v]] += acVis[v];
    }
    vector<int> ans(acM, 0);
    for (int i = 0; i < acM; i++) ans[i] = acVis[acEndNode[i]];
    return ans;
}

vector<int> acMatchedPatterns(const string& s) {
    vector<int> cnt = acQuery(s);
    vector<int> res;
    for (int i = 0; i < acM; i++)
        if (cnt[i] > 0) res.push_back(i);
    return res;
}

/**
 * 用法示例:
 *   acInit();
 *   acInsert("he", 0); acInsert("she", 1); acInsert("his", 2);
 *   acBuild();
 *   vector<int> ans = acQuery("ushers");  // ans = {1,1,0}
 */
