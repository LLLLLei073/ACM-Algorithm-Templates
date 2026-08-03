#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * =========================================================
 * AC 自动机 (Aho-Corasick) —— 多模式串匹配 + fail 树 DP
 * ---------------------------------------------------------
 * 用途:
 *  1. 多模式匹配: 给定文本 s 和 m 个模式串, 一次扫描统计每个
 *     模式串在 s 中出现的次数 (O(|s|), 比逐个 KMP 快得多)。
 *  2. 返回文本中被匹配到了哪些模式串 (matchedPatterns)。
 *  3. fail 指针构成 fail 树: 每个结点唯一指向 fail[·] (最长真后缀),
 *     树上"路径"与"匹配"一一对应——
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
 *   - 默认小写 26 字符集（改 ALPHA 与 ch-'a' 适配其他）；
 *   - fail 树统计：BFS 逆序自底向上累加即得各模式串出现次数。
*/

struct AhoCorasick {
    static const int ALPHA = 26;

    vector<array<int, ALPHA>> nxt; // 补全后的转移表 (根为 0)
    vector<int> fail;              // fail 指针
    vector<int> endNode;           // endNode[id] = 模式串 id 的终止结点
    vector<int> vis;               // 单次 query 中经过该结点的次数
    vector<int> bfsOrder;          // 建 fail 的 BFS 序 (父先于子, 便于上传)
    int m;                         // 模式串个数

    AhoCorasick() : m(0) { newNode(); }

    int newNode() {
        nxt.push_back({});
        nxt.back().fill(0);        // 0 表示"尚无此转移" (根也是 0)
        fail.push_back(0);
        vis.push_back(0);
        return (int)nxt.size() - 1;
    }

    // 插入模式串 p, id 为模式串编号 (0-indexed)
    void insert(const string& p, int id) {
        if (id >= (int)endNode.size()) endNode.resize(id + 1, 0);
        m = max(m, id + 1);
        int u = 0;
        for (char ch : p) {
            int c = ch - 'a';
            if (!nxt[u][c]) nxt[u][c] = newNode();
            u = nxt[u][c];
        }
        endNode[id] = u;
    }

    // BFS 求 fail 指针, 并补全转移表
    void build() {
        queue<int> q;
        for (int c = 0; c < ALPHA; c++)
            if (nxt[0][c]) q.push(nxt[0][c]); // 根的直接子结点 fail = 根
        while (!q.empty()) {
            int u = q.front(); q.pop();
            bfsOrder.push_back(u);
            for (int c = 0; c < ALPHA; c++) {
                int v = nxt[u][c];
                if (!v)
                    nxt[u][c] = nxt[fail[u]][c]; // 补全缺失转移
                else {
                    fail[v] = nxt[fail[u]][c];   // fail[v] 沿父链最长的真后缀
                    q.push(v);
                }
            }
        }
    }

    /**
     * 统计每个模式串在文本 s 中的出现次数 (fail 树 DP)
     * 返回 ans, ans[i] = 模式串 i 出现次数
     */
    vector<int> query(const string& s) {
        for (int u : bfsOrder) vis[u] = 0; // 重置
        int u = 0;
        for (char ch : s) {                // 匹配过程 O(|s|)
            u = nxt[u][ch - 'a'];
            vis[u]++;                      // 路径经过计数
        }
        // 沿 fail 树自底向上上传: 每个结点的计数加到其 fail 父结点
        for (int i = (int)bfsOrder.size() - 1; i >= 0; i--) {
            int v = bfsOrder[i];
            vis[fail[v]] += vis[v];
        }
        vector<int> ans(m, 0);
        for (int i = 0; i < m; i++) ans[i] = vis[endNode[i]];
        return ans;
    }

    /**
     * 返回文本 s 匹配到的模式串编号 (升序), 即 query 中次数 > 0 的
     */
    vector<int> matchedPatterns(const string& s) {
        vector<int> cnt = query(s);
        vector<int> res;
        for (int i = 0; i < m; i++)
            if (cnt[i] > 0) res.push_back(i);
        return res;
    }
};

/**
 * 用法示例:
 *   AhoCorasick ac;
 *   ac.insert("he", 0); ac.insert("she", 1); ac.insert("his", 2);
 *   ac.build();
 *   vector<int> ans = ac.query("ushers");  // ans = {1,1,0}
 */
