#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * ***26summer第C题 - 大鱼吃小鱼***
 * 题目：n×m网格，初始全是障碍。q次操作：
 *       类型1：在(x,y)处放入大小为v的鱼(移除障碍)，问该鱼最多能吃多少条鱼。
 *       类型2：允许增加(x,y)处鱼的大小，求为了吃到最多鱼所需的最小增加量。
 *       吃鱼规则：只能移动到相邻格子，且目标鱼大小 ≤ 自身，吃完后自身大小+1，
 *                已吃的格子变为可通行(障碍格不可通行)。
 *       坐标加密：x = x' ^ last_ans, y = y' ^ last_ans（在 main 中解密）
 *       n×m ≤ 2.5e5, q ≤ 5e5, v 单调不降
 *
 * 算法：贪心 + 优先队列（小根堆）
 *       每次从"当前可到达"的鱼中吃最小的那条（大小 ≤ 当前大小），吃后自身+1、
 *       该格可通行并扩展它的四邻。吃最小可吃的是最优的（先吃小的永远不会亏）。
 *
 * 类型2：二分最小的目标初始大小 t，使 eatCount(x,y,t) 达到"能到达的全部鱼数"。
 * 前提条件（草稿/部分实现）：
 *   - 吃鱼规则：只能移到相邻格、目标鱼 ≤ 自身、吃完自身+1、已吃格可通行、障碍不可通行；
 *   - 坐标加密：真实坐标 = 输入 ^ last_ans（需在调用处解密）；
 *   - query2 需要该格已放鱼；本实现为单次 O(面积 log 面积)，大量询问需离线并查集优化。
*/

const int dx[] = {-1, 1, 0, 0};
const int dy[] = {0, 0, -1, 1};

struct FishEatSolver {
    int n, m;
    vector<vector<ll>> fish; // 每格鱼大小, -1 = 障碍

    FishEatSolver(int _n, int _m)
        : n(_n), m(_m), fish(_n + 1, vector<ll>(_m + 1, -1)) {}

    // 从 (x,y) 出发、初始大小为 start 时最多能吃多少条（不修改 fish）
    int eatCount(int x, int y, ll start) {
        ll cur = start;
        int cnt = 0;
        priority_queue<pair<ll, pair<int, int>>,
                       vector<pair<ll, pair<int, int>>>,
                       greater<>> pq;
        vector<vector<bool>> vis(n + 1, vector<bool>(m + 1, false));
        vis[x][y] = true;
        auto push = [&](int r, int c) {
            if (r < 1 || r > n || c < 1 || c > m) return;
            if (vis[r][c] || fish[r][c] == -1) return;
            vis[r][c] = true;
            pq.push({fish[r][c], {r, c}});
        };
        for (int k = 0; k < 4; k++) push(x + dx[k], y + dy[k]);

        while (!pq.empty()) {
            auto [sz, pos] = pq.top();
            int r = pos.first, c = pos.second;
            if (sz > cur) break; // 最小都吃不了，更大的更吃不了
            pq.pop();
            cnt++; cur++;       // 吃掉, 自身+1, 该格可通行
            for (int k = 0; k < 4; k++) push(r + dx[k], c + dy[k]);
        }
        return cnt;
    }

    // 类型1：在 (x,y) 放入大小为 v 的鱼(移除障碍)，返回它能吃到的最大鱼数
    int query1(int x, int y, ll v) {
        fish[x][y] = v;
        return eatCount(x, y, v);
    }

    // 类型2：使 (x,y) 的鱼能吃到最多鱼所需的最小增量（当前大小为 fish[x][y]）
    int query2(int x, int y) {
        ll v = fish[x][y];
        int full = eatCount(x, y, 1LL << 60); // 无限大初始大小的能吃总数（=可达鱼数）
        if (eatCount(x, y, v) == full) return 0;
        ll lo = v + 1, hi = 0;
        for (int i = 1; i <= n; i++)
            for (int j = 1; j <= m; j++)
                if (fish[i][j] != -1) hi = max(hi, fish[i][j]);
        ll ans = hi;
        while (lo <= hi) {
            ll mid = (lo + hi) / 2;
            if (eatCount(x, y, mid) == full) { ans = mid; hi = mid - 1; }
            else lo = mid + 1;
        }
        return (int)(ans - v);
    }
};
