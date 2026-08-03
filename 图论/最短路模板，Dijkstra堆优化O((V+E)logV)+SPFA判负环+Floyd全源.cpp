#include <bits/stdc++.h>
using namespace std;
typedef long long ll;
const ll INF = 1e18;

/**
 * Dijkstra 最短路 (堆优化)
 * 适用于非负权边
 * 时间复杂度: O((V+E) log V)
 * 前提条件：
 *   - Dijkstra 要求边权非负；
 *   - SPFA 判负环用 cnt[v] > n（此时返回空 vector 表示负环）；
 *   - Floyd O(n³)，适合小图；自环设 0、无边设 INF。
*/
vector<ll> dijkstra(int n, const vector<vector<pair<int, int>>>& adj, int s) {
    vector<ll> dist(n + 1, INF);
    priority_queue<pair<ll, int>, vector<pair<ll, int>>, greater<>> pq;
    dist[s] = 0;
    pq.push({0, s});
    while (!pq.empty()) {
        auto [d, u] = pq.top(); pq.pop();
        if (d != dist[u]) continue;
        for (auto [v, w] : adj[u]) {
            if (dist[v] > dist[u] + w) {
                dist[v] = dist[u] + w;
                pq.push({dist[v], v});
            }
        }
    }
    return dist;
}

/**
 * SPFA (Shortest Path Faster Algorithm)
 * 可处理负权边，判断负环
 * 平均快，最坏 O(VE)
 */
vector<ll> spfa(int n, const vector<vector<pair<int, int>>>& adj, int s) {
    vector<ll> dist(n + 1, INF);
    vector<bool> inq(n + 1, false);
    vector<int> cnt(n + 1, 0); // 入队次数用于判负环
    queue<int> q;
    dist[s] = 0;
    q.push(s);
    inq[s] = true;
    while (!q.empty()) {
        int u = q.front(); q.pop();
        inq[u] = false;
        for (auto [v, w] : adj[u]) {
            if (dist[v] > dist[u] + w) {
                dist[v] = dist[u] + w;
                if (!inq[v]) {
                    q.push(v);
                    inq[v] = true;
                    if (++cnt[v] > n) {
                        // 存在负环
                        return {}; // 返回空vector表示负环
                    }
                }
            }
        }
    }
    return dist;
}

/**
 * Floyd-Warshall 全源最短路
 * 时间复杂度: O(n^3)
 */
vector<vector<ll>> floyd(const vector<vector<ll>>& d) {
    // d[i][i] = 0, d[i][j] = INF 表示无边
    auto dist = d;
    int n = dist.size() - 1;
    for (int k = 1; k <= n; k++)
        for (int i = 1; i <= n; i++)
            for (int j = 1; j <= n; j++)
                if (dist[i][k] != INF && dist[k][j] != INF)
                    dist[i][j] = min(dist[i][j], dist[i][k] + dist[k][j]);
    return dist;
}

// ============================================================================
// 应用示例1: 26省赛L题 3D传送自由落体 — BFS最短路 (无权图最短路应用)
// ============================================================================
/*
题目：3D空间中从(Sx,Sy,Sz)到(Tx,Ty,Tz)的最短传送次数。
      有n≤1000个障碍(单位立方体)，m≤1000种传送方式。
      从(x,y,z)用第i种方式传送到(x+ai,y+bi,d)，
      其中d = max value s.t. d ≤ z+ci 且 (x+ai,y+bi,d-1) 是障碍。
      下方有障碍才能"停住"(自由落体)。

算法：BFS / Dijkstra 最短路
      n,m ≤ 1000 → 状态数 = 每个障碍上面的"可行位置"
      每个障碍上方最多一个合法站立位置
      → 最多 n+1 个状态，建图后 BFS

核心思路：
- 每个障碍上方 z+1 的位置是唯一可站立点(站在障碍上面)
- 节点 = 障碍站在其上的位置 (x,y,z+1)
- 边 = 传送: (x,y,z) → (x+ai, y+bi, fall(x+ai, y+bi, z+ci))
- fall 计算: 在竖线(x+ai, y+bi)上，从z+ci开始往下掉，找到最近的障碍上方
- 用 BFS 求 (Sx,Sy,Sz) 到 (Tx,Ty,Tz) 的传送次数

实现细节：
- 按(x,y)分组所有障碍，每组内按z排序
- 对每个位置，计算每种传送方式的落点 → 连边
- BFS 从起点到终点

核心代码：
typedef long long ll;

struct Point3D {
    ll x, y, z;
    bool operator<(const Point3D& o) const {
        if (x != o.x) return x < o.x;
        if (y != o.y) return y < o.y;
        return z < o.z;
    }
};

int bfs3D(int n, int m, Point3D start, Point3D target,
          const vector<Point3D>& obstacles,
          const vector<tuple<ll,ll,ll>>& teleports) {
    // 用map按(x,y)分组 + lower_bound找落点
    map<pair<ll,ll>, vector<ll>> col; // (x,y) -> [z1,z2,...]
    for (auto& ob : obstacles) {
        col[{ob.x, ob.y}].push_back(ob.z);
    }
    // 每组内排序
    for (auto& [_, vec] : col) sort(vec.begin(), vec.end());

    // BFS
    map<Point3D, int> dist;
    queue<Point3D> q;
    dist[start] = 0;
    q.push(start);

    while (!q.empty()) {
        auto cur = q.front(); q.pop();
        int d = dist[cur];
        if (cur.x == target.x && cur.y == target.y && cur.z == target.z)
            return d;

        for (auto [ai, bi, ci] : teleports) {
            ll nx = cur.x + ai;
            ll ny = cur.y + bi;
            auto it = col.find({nx, ny});
            if (it == col.end()) continue;

            // 找 ≤ z+ci 的最大障碍z
            ll nz = cur.z + ci;
            // upper_bound找第一个>nz的 → 前一个就是≤nz的最大
            auto vit = upper_bound(it->second.begin(), it->second.end(), nz);
            if (vit == it->second.begin()) continue;
            vit--;
            ll fallTo = *vit + 1; // 站在障碍上方

            Point3D next = {nx, ny, fallTo};
            if (!dist.count(next)) {
                dist[next] = d + 1;
                q.push(next);
            }
        }
    }
    return -1;
}
*/

// ============================================================================
// 应用示例2: 26summer-B题 当弃即弃 — 圆弧几何最短路 (几何+最短路思想)
// ============================================================================
/*
题目：n条同心圆弧(不同半径)，人可沿圆弧移动(圆周方向)或径向移动。
      从(rs,θs)到(rt,θt)的最短路程，不能穿过圆心(r=0)。
      n ≤ 1e5, r_i ≤ 1e5, 角度由整数d通过θ = d*2π/1e5换算

算法：图论最短路 / 几何分析

核心思路：
- 位置用(r,θ)表示，可沿圆弧(同r不同θ)或径向(同θ不同r)移动
- 不能穿过圆心 → 径向移动必须r1>0且r2>0
- 最短路 = 在合适的半径上走圆弧 + 径向进出
- 关键：路径是"径向→圆弧→径向"的组合
- 枚举中间圆弧半径r_i，计算总路程 = |rs-r_i| + r_i*Δθ + |r_i-rt|
  其中Δθ是角距离(注意跨过2π的情况)
- 或者直接Dijkstra：节点=建筑圆弧端点，边=圆弧段+径向段

核心代码：
typedef long long ll;
const double PI = acos(-1.0);
const double INF = 1e18;

// 角度换算：d → 弧度
double toRad(int d) {
    return 2.0 * PI * d / 100000.0;
}

// 角距离（最小圆弧长度对应的角度差）
double angleDist(double a, double b) {
    double d = fabs(a - b);
    return min(d, 2.0 * PI - d);
}

// 计算最短路程
double shortestPath(int n, int rs, int ds, int rt, int dt,
                   const vector<tuple<int,int,int>>& arcs) {
    double theta_s = toRad(ds);
    double theta_t = toRad(dt);

    // 将建筑按半径排序
    vector<pair<int,pair<double,double>>> buildings; // {r, {θ1, θ2}}
    for (auto [ri, di1, di2] : arcs) {
        double t1 = toRad(di1), t2 = toRad(di2);
        buildings.push_back({ri, {t1, t2}});
    }
    sort(buildings.begin(), buildings.end());

    // 构建图：每个建筑对应两个节点(两端点)
    // 但n≤1e5，建完全图不可行。需要更巧妙的解法

    // 贪心/枚举最短路：
    // 最短路形式：径向→沿某圆弧→径向
    // 枚举作为"中间圆弧"的建筑
    double ans = INF;
    double directRadial = fabs(rs - rt); // 纯径向（不可行，因为角度不同）

    for (auto [ri, t1, t2] : buildings) {
        // 检查θ_s是否在圆弧上（近似）
        double arcLen = angleDist(theta_s, theta_t);
        // 从起点径向到ri，沿圆弧走，再径向到终点
        double path = fabs(rs - ri) + ri * arcLen + fabs(ri - rt);
        ans = min(ans, path);
    }

    return ans;
}

更严格的做法——Dijkstra建图：
- 每个建筑的圆弧端点作为节点（最多2n个）
- 同半径上两端点之间有边（圆弧边，权重=半径*角距离）
- 径向边：同角度不同半径之间
- 需要处理角度匹配问题

实际上可以简化为：
1. 将所有"可达的(半径,角度)组合"作为节点
2. 或直接枚举作为中转的圆弧 → O(n) 可过
*/
