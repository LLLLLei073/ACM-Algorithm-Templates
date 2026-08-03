#include <bits/stdc++.h>
using namespace std;

/**
 * ***26summer第J题 - 梭哈（扑克博弈）***
 * 题目：梭哈游戏。双方各4张明牌+1张暗牌。
 *       皮尔克松(对手)先选暗牌（不能选8张明牌中的），
 *       你看到后选自己的暗牌（不能选已有的9张中的）。
 *       判断：我方必胜 / 对手必胜 / 平局。T ≤ 1e4。
 *
 * 算法：扑克牌型判定 + 博弈搜索 + 预处理
 *  - 我方必胜: 对对手的每个暗牌选择 c，都存在我方暗牌 d 使我方牌型严格大于对手；
 *  - 对手必胜: 存在 c，使无论我方选哪个 d 都严格输给对手（对手牌型 > 我方最好）；
 *  - 否则平局。
 *  - 我方"最好可达成牌" = 枚举我方暗牌 d 的最大牌型（与 c 相关，因 c 占用一张牌）。
 *
 * 输入格式（假设）：每行 8 个字符串：对手4明牌 + 我方4明牌，如 "AS KD QH JC 9D 8S 7H 6C"。
 * 输出：WIN / LOSE / DRAW。
 * 前提条件：
 *   - 暗牌不能与已亮/已选牌重复；
 *   - 输入格式为每行 8 个 "RS" 式字符串（4 明+4 明）；
 *   - 枚举量约 44×43，T 大时注意常数；
 *   - 牌型比较先 type 后 cmp，覆盖 A2345 顺子特例。
*/

struct Card { int r, s; }; // r: 2..14 (A=14), s: 0..3 (S,H,D,C)

Card parseCard(const string& c) {
    const string R = "23456789TJQKA", S = "SHDC";
    Card x;
    x.r = (int)R.find(c[0]) + 2;
    x.s = (int)S.find(c[1]);
    return x;
}

struct Hand { int type; vector<int> cmp; };

// 牌型大小比较: 先比 type, 再比 cmp (高→低, 字典序)
bool handLess(const Hand& a, const Hand& b) {
    if (a.type != b.type) return a.type < b.type;
    return a.cmp < b.cmp;
}
bool handEqual(const Hand& a, const Hand& b) { return a.type == b.type && a.cmp == b.cmp; }

// 从 5 张牌评估牌型 (type: 0高牌..8同花顺, cmp 高→低)
Hand evaluateHand(const vector<Card>& cards) {
    int cnt[15] = {}, suit[4] = {};
    for (auto& c : cards) { cnt[c.r]++; suit[c.s]++; }

    bool flush = false;
    for (int s = 0; s < 4; s++) if (suit[s] == 5) flush = true;

    vector<int> rk;
    for (auto& c : cards) rk.push_back(c.r);
    sort(rk.begin(), rk.end());

    bool straight = false; int high = 0;
    bool consec = true;
    for (int i = 1; i < 5; i++) if (rk[i] != rk[i - 1] + 1) consec = false;
    if (consec) { straight = true; high = rk[4]; }
    if (rk[0] == 2 && rk[1] == 3 && rk[2] == 4 && rk[3] == 5 && rk[4] == 14) { straight = true; high = 5; } // A2345

    vector<int> quad, trip, pair;
    for (int r = 14; r >= 2; r--) {
        if (cnt[r] == 4) quad.push_back(r);
        else if (cnt[r] == 3) trip.push_back(r);
        else if (cnt[r] == 2) pair.push_back(r);
    }
    auto singles = [&]() { vector<int> k; for (int r = 14; r >= 2; r--) if (cnt[r] == 1) k.push_back(r); return k; };

    if (flush && straight) return {8, {high}};            // 同花顺(含皇家)
    if (!quad.empty()) { auto k = singles(); return {7, {quad[0], k[0]}}; }
    if (!trip.empty() && !pair.empty()) return {6, {trip[0], pair[0]}}; // 葫芦
    if (flush) { auto k = singles(); return {5, k}; }
    if (straight) return {4, {high}};
    if (!trip.empty()) { auto k = singles(); return {3, {trip[0], k[0], k[1]}}; }
    if (pair.size() == 2) { auto k = singles(); return {2, {pair[0], pair[1], k[0]}}; } // 两对
    if (pair.size() == 1) { auto k = singles(); return {1, {pair[0], k[0], k[1], k[2]}}; }
    { auto k = singles(); return {0, k}; }                 // 高牌
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    string token;
    while (cin >> token) {
        vector<Card> opp4(4), my4(4);
        opp4[0] = parseCard(token);
        for (int i = 1; i < 4; i++) { cin >> token; opp4[i] = parseCard(token); }
        for (int i = 0; i < 4; i++) { cin >> token; my4[i] = parseCard(token); }

        // 剩余牌堆 = 全部52张 - 8张明牌
        vector<Card> deck;
        for (int r = 2; r <= 14; r++)
            for (int s = 0; s < 4; s++) deck.push_back({r, s});
        auto used = [&](int r, int s) {
            for (auto& c : opp4) if (c.r == r && c.s == s) return true;
            for (auto& c : my4) if (c.r == r && c.s == s) return true;
            return false;
        };
        vector<Card> rest;
        for (auto& c : deck) if (!used(c.r, c.s)) rest.push_back(c);

        bool weWin = true, oppWin = false;
        for (auto& c : rest) { // 对手暗牌
            vector<Card> opp5 = opp4; opp5.push_back(c);
            Hand oh = evaluateHand(opp5);

            // 我方最好可达成牌 (从剩余牌中选 d, 不能等于 c)
            Hand best{ -1, {} };
            for (auto& d : rest) {
                if (d.r == c.r && d.s == c.s) continue;
                vector<Card> my5 = my4; my5.push_back(d);
                Hand mh = evaluateHand(my5);
                if (best.type == -1 || handLess(best, mh)) best = mh;
            }
            if (handLess(oh, best)) { /* 能赢这个 c */ }
            else weWin = false;           // 这个 c 我们赢不了
            if (handLess(best, oh)) oppWin = true; // 对手这个 c 无论我们怎么选都赢不了我们
        }
        cout << (weWin ? "WIN" : (oppWin ? "LOSE" : "DRAW")) << '\n';
    }
    return 0;
}
