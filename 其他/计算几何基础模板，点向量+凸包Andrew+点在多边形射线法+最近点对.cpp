#include <bits/stdc++.h>
using namespace std;

/**
 * 计算几何基础模板
 * 包含：点/向量表示、叉积、点积、方向判断、凸包
 * 前提条件：
 *   - double 计算注意精度，比较一律用 sgn/EPS；
 *   - 整点几何（如闵可夫斯基和）改用 ll 版（见文末示例）；
 *   - 点在多边形：先判 onSegment（在边上返回 0）；
 *   - 最近点对分治前需先按 x 排序。
*/

const double EPS = 1e-9;
const double PI = acos(-1.0);

// 符号函数
int sgn(double x) {
    if (fabs(x) < EPS) return 0;
    return x < 0 ? -1 : 1;
}

// ==============================
// 2D 点 / 向量
// ==============================
struct Point {
    double x, y;
    Point() : x(0), y(0) {}
    Point(double _x, double _y) : x(_x), y(_y) {}

    Point operator+(const Point& p) const { return Point(x + p.x, y + p.y); }
    Point operator-(const Point& p) const { return Point(x - p.x, y - p.y); }
    Point operator*(double k) const { return Point(x * k, y * k); }
    Point operator/(double k) const { return Point(x / k, y / k); }
    bool operator<(const Point& p) const {
        int c = sgn(x - p.x);
        if (c) return c < 0;
        return sgn(y - p.y) < 0;
    }
    bool operator==(const Point& p) const {
        return sgn(x - p.x) == 0 && sgn(y - p.y) == 0;
    }

    double len() const { return sqrt(x * x + y * y); }
    double len2() const { return x * x + y * y; }
    double angle() const { return atan2(y, x); }

    // 逆时针旋转弧度 rad
    Point rotate(double rad) const {
        return Point(x * cos(rad) - y * sin(rad), x * sin(rad) + y * cos(rad));
    }

    // 单位法向量 (逆时针旋转90度)
    Point normal() const { return Point(-y, x); }
};

// 点积
double dot(const Point& a, const Point& b) { return a.x * b.x + a.y * b.y; }

// 叉积 (a × b > 0 表示 b 在 a 的逆时针方向)
double cross(const Point& a, const Point& b) { return a.x * b.y - a.y * b.x; }

// ==============================
// 线段相关
// ==============================
struct Segment {
    Point a, b;
    Segment() {}
    Segment(Point _a, Point _b) : a(_a), b(_b) {}
};

// 判断点是否在线段上 (包括端点)
bool onSegment(const Point& p, const Point& a, const Point& b) {
    return sgn(cross(p - a, p - b)) == 0 &&
           sgn(dot(p - a, p - b)) <= 0;
}

// 两线段是否相交 (不包括端点接触)
bool segmentsIntersect(const Point& a1, const Point& a2,
                       const Point& b1, const Point& b2) {
    double c1 = cross(a2 - a1, b1 - a1);
    double c2 = cross(a2 - a1, b2 - a1);
    double c3 = cross(b2 - b1, a1 - b1);
    double c4 = cross(b2 - b1, a2 - b1);
    return sgn(c1) * sgn(c2) < 0 && sgn(c3) * sgn(c4) < 0;
}

// 点到线段的最短距离
double pointToSegment(const Point& p, const Point& a, const Point& b) {
    if (sgn(dot(b - a, p - a)) < 0) return (p - a).len();
    if (sgn(dot(a - b, p - b)) < 0) return (p - b).len();
    return fabs(cross(b - a, p - a)) / (b - a).len();
}

// 两直线交点 (需保证不平行)
Point lineIntersection(const Point& p1, const Point& v1,
                       const Point& p2, const Point& v2) {
    double t = cross(p2 - p1, v2) / cross(v1, v2);
    return p1 + v1 * t;
}

// ==============================
// 凸包 (Andrew算法 / 单调链)
// ==============================
vector<Point> convexHull(vector<Point> pts) {
    int n = pts.size();
    if (n <= 2) return pts;
    sort(pts.begin(), pts.end());
    vector<Point> hull(n + 1);

    // 下凸壳
    int k = 0;
    for (int i = 0; i < n; i++) {
        while (k >= 2 && sgn(cross(hull[k - 1] - hull[k - 2], pts[i] - hull[k - 2])) <= 0)
            k--;
        hull[k++] = pts[i];
    }

    // 上凸壳
    int t = k + 1;
    for (int i = n - 2; i >= 0; i--) {
        while (k >= t && sgn(cross(hull[k - 1] - hull[k - 2], pts[i] - hull[k - 2])) <= 0)
            k--;
        hull[k++] = pts[i];
    }

    hull.resize(k - 1); // 去掉重复的起点
    return hull;
}

// 凸包周长
double convexHullPerimeter(const vector<Point>& hull) {
    double res = 0;
    int m = hull.size();
    for (int i = 0; i < m; i++)
        res += (hull[(i + 1) % m] - hull[i]).len();
    return res;
}

// 凸包面积 (2倍面积，用叉积)
double convexHullArea2(const vector<Point>& hull) {
    double res = 0;
    int m = hull.size();
    for (int i = 0; i < m; i++)
        res += cross(hull[i], hull[(i + 1) % m]);
    return fabs(res);
}

// 多边形面积 (2倍)
double polygonArea2(const vector<Point>& p) {
    double res = 0;
    int n = p.size();
    for (int i = 0; i < n; i++)
        res += cross(p[i], p[(i + 1) % n]);
    return fabs(res);
}

// 点是否在多边形内部 (射线法)
int pointInPolygon(const Point& p, const vector<Point>& poly) {
    int n = poly.size(), wn = 0; // winding number
    for (int i = 0; i < n; i++) {
        if (onSegment(p, poly[i], poly[(i + 1) % n]))
            return 0; // 在边上
        int k = sgn(cross(poly[(i + 1) % n] - poly[i], p - poly[i]));
        int d1 = sgn(poly[i].y - p.y);
        int d2 = sgn(poly[(i + 1) % n].y - p.y);
        if (k > 0 && d1 <= 0 && d2 > 0) wn++;
        if (k < 0 && d2 <= 0 && d1 > 0) wn--;
    }
    return wn ? 1 : -1; // 1: 内部, -1: 外部
}

// ==============================
// 最近点对 (分治法) O(n log n)
// ==============================
double closestPair(vector<Point>& pts, int l, int r) {
    if (r - l <= 3) {
        double d = 1e18;
        for (int i = l; i < r; i++)
            for (int j = i + 1; j < r; j++)
                d = min(d, (pts[i] - pts[j]).len());
        return d;
    }
    int mid = (l + r) / 2;
    double midX = pts[mid].x;
    double d = min(closestPair(pts, l, mid), closestPair(pts, mid, r));

    // 合并：选中间带状区域
    vector<Point> strip;
    for (int i = l; i < r; i++)
        if (fabs(pts[i].x - midX) < d)
            strip.push_back(pts[i]);
    sort(strip.begin(), strip.end(), [](const Point& a, const Point& b) {
        return a.y < b.y;
    });
    for (int i = 0; i < (int)strip.size(); i++)
        for (int j = i + 1; j < (int)strip.size() && strip[j].y - strip[i].y < d; j++)
            d = min(d, (strip[i] - strip[j]).len());
    return d;
}

// ==============================
// 点-线位置关系 / 最近距离 / 点-圆位置关系
// ==============================

// 点 p 相对有向直线 a->b 的位置: >0 左侧(逆时针), <0 右侧(顺时针), 0 共线
int pointLinePos(const Point& p, const Point& a, const Point& b) {
    return sgn(cross(b - a, p - a));
}

// 点到直线的距离
double pointToLine(const Point& p, const Point& a, const Point& b) {
    return fabs(cross(b - a, p - a)) / (b - a).len();
}

// 点在直线上的垂足 (正投影点)
Point footPerpendicular(const Point& p, const Point& a, const Point& b) {
    Point ab = b - a;
    return a + ab * (dot(p - a, ab) / ab.len2());
}

// 两点间距离
double distPP(const Point& a, const Point& b) { return (a - b).len(); }

// 圆
struct Circle { Point c; double r; };

// 点-圆位置关系: -1 圆内, 0 圆上, 1 圆外
int pointCirclePos(const Point& p, const Circle& cir) {
    return sgn((p - cir.c).len() - cir.r);
}

// 点到圆周的最短距离 (圆外: dist-r; 圆内: r-dist; 圆上: 0)
double pointToCircle(const Point& p, const Circle& cir) {
    return fabs((p - cir.c).len() - cir.r);
}

// 直线 a->b 与圆交点数: 0 相离, 1 相切, 2 相交
int lineCircleRelation(const Point& a, const Point& b, const Circle& cir) {
    double d = pointToLine(cir.c, a, b);
    return sgn(cir.r - d) + 1; // d>r->0, d==r->1, d<r->2
}

// 两圆位置关系: 0 内含, 1 内切, 2 相交, 3 外切, 4 相离
int circleCircleRelation(const Circle& a, const Circle& b) {
    double d = (a.c - b.c).len();
    if (sgn(d - a.r - b.r) > 0) return 4;        // 相离
    if (sgn(d - a.r - b.r) == 0) return 3;       // 外切
    if (sgn(d - fabs(a.r - b.r)) > 0) return 2;  // 相交
    if (sgn(d - fabs(a.r - b.r)) == 0) return 1; // 内切
    return 0;                                     // 内含
}

// =====================================================================
// 应用示例: 26summer-K题 几何教科书(闵可夫斯基和面积, 整数凸包)
// 题目: 给定两个简单多边形 P 和 Q(逆时针顶点), 求 P+Q (闵可夫斯基和)
//       的面积。n,m ≤ 30, 坐标整数范围 [-100,100], T ≤ 10。
// 注明: 下面凸包/面积函数是上方计算几何模板的整数(ll)版本,
//       故放入独立命名空间 minkowski_example 以避免与 double 版重名。
// 算法: 闵可夫斯基和 = {p+q | p∈P, q∈Q}; n,m 很小, 暴力枚举所有
//       p_i+q_j 求凸包(Andrew) 再用叉积求 2 倍面积。
// =====================================================================
namespace minkowski_example {

typedef long long ll;

struct Point {
    ll x, y;
    Point(ll _x = 0, ll _y = 0) : x(_x), y(_y) {}
    Point operator+(const Point& o) const { return {x + o.x, y + o.y}; }
    Point operator-(const Point& o) const { return {x - o.x, y - o.y}; }
    bool operator<(const Point& o) const {
        return x != o.x ? x < o.x : y < o.y;
    }
};

ll cross(const Point& a, const Point& b) {
    return a.x * b.y - a.y * b.x;
}

ll cross(const Point& o, const Point& a, const Point& b) {
    return cross(a - o, b - o);
}

// 凸包 (Andrew / Monotone Chain) —— 整数(ll)版
vector<Point> convexHull(vector<Point> pts) {
    int n = pts.size();
    if (n <= 2) return pts;
    sort(pts.begin(), pts.end());
    vector<Point> hull(2 * n);
    int k = 0;
    // 下凸包
    for (int i = 0; i < n; i++) {
        while (k >= 2 && cross(hull[k - 2], hull[k - 1], pts[i]) <= 0) k--;
        hull[k++] = pts[i];
    }
    // 上凸包
    int t = k + 1;
    for (int i = n - 2; i >= 0; i--) {
        while (k >= t && cross(hull[k - 2], hull[k - 1], pts[i]) <= 0) k--;
        hull[k++] = pts[i];
    }
    hull.resize(k - 1);
    return hull;
}

// 多边形面积 (2 倍, 叉积) —— 整数(ll)版
ll polygonArea2(const vector<Point>& poly) {
    ll area = 0;
    int n = poly.size();
    for (int i = 0; i < n; i++) {
        int j = (i + 1) % n;
        area += cross(poly[i], poly[j]);
    }
    return abs(area);
}

// 闵可夫斯基和面积: 枚举所有 p_i+q_j 求凸包再求面积
double minkowskiSumArea(const vector<Point>& P, const vector<Point>& Q) {
    vector<Point> sum_pts;
    for (auto& p : P)
        for (auto& q : Q)
            sum_pts.push_back(p + q);
    auto hull = convexHull(sum_pts);
    ll area2 = polygonArea2(hull);
    return area2 / 2.0;
}

// 优化方法(凸多边形): 边向量按极角排序合并构造 P+Q 的边界
vector<Point> minkowskiSumConvex(const vector<Point>& P, const vector<Point>& Q) {
    int p0 = 0, q0 = 0;
    for (int i = 1; i < (int)P.size(); i++)
        if (P[i].y < P[p0].y || (P[i].y == P[p0].y && P[i].x < P[p0].x))
            p0 = i;
    for (int i = 1; i < (int)Q.size(); i++)
        if (Q[i].y < Q[q0].y || (Q[i].y == Q[q0].y && Q[i].x < Q[q0].x))
            q0 = i;

    int n = P.size(), m = Q.size();
    vector<Point> result;
    result.push_back(P[p0] + Q[q0]);

    int i = p0, j = q0;
    for (int step = 0; step < n + m - 1; step++) {
        Point v1 = P[(i + 1) % n] - P[i];
        Point v2 = Q[(j + 1) % m] - Q[j];
        if (cross(v1, v2) >= 0) i = (i + 1) % n;
        else j = (j + 1) % m;
        result.push_back(P[i] + Q[j]);
    }
    return result;
}

} // namespace minkowski_example
