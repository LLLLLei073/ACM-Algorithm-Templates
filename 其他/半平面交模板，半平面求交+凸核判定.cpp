#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * 半平面交模板（Half-Plane Intersection, 凸核判定）
 * ------------------------------------------------
 * 要点:
 *   半平面: 满足 ax + by + c >= 0 的区域。本文用"有向线 p -> p+v 的左侧"表示:
 *   点 p 在有向线左侧  <=>  cross(v, p - p0) >= 0。
 *   步骤: 按极角排序 -> 去重平行（保留最左）-> deque 维护凸包 ->
 *         双端弹线保证新交点落在新半平面内 -> 首尾交验证 -> 输出凸多边形顶点。
 *   凸核为空返回空 vector。
 * 复杂度: O(n log n), n 为半平面个数。
 * 用途（同算法多用途）:
 *   1) 多边形内核（凸核）的判定与求交;
 *   2) 二维线性不等式组的可行域求解;
 *   3) 直线可见性、凸覆盖、半平面裁剪等。
 * 注意: 本文件自包含（不复用其它几何文件, 内含全部所需结构）; 若所求区域无界,
 *   可先加入一个足够大的边界矩形（四条大矩形半平面）使其有界。
 * 前提条件：
 *   - 半平面定义为"有向边左侧"（逆时针方向，ax+by+c≥0）；
 *   - 需处理平行去重与退化（求交分母为 0 时）；
 *   - 凸核可能为空（交集为空），需判空；
 *   - 用 double + EPS。
*/

const double EPS = 1e-9;

struct Pt {
    double x, y;
    Pt operator+(const Pt& o) const { return {x + o.x, y + o.y}; }
    Pt operator-(const Pt& o) const { return {x - o.x, y - o.y}; }
    Pt operator*(double k) const { return {x * k, y * k}; }
};

double cross(const Pt& a, const Pt& b) { return a.x * b.y - a.y * b.x; }
double dot(const Pt& a, const Pt& b)   { return a.x * b.x + a.y * b.y; }

struct Line {
    Pt p, v;        // 半平面 = 有向线 p -> p+v 的左侧区域
    double ang;     // 极角, 在 halfPlaneIntersection 内填充
};

// 点 p 是否在有向线 l 的左侧（含在线上）
bool onLeft(const Line& l, const Pt& p) {
    return cross(l.v, p - l.p) > -EPS;
}

// 两直线交点 (解 a.p + t*a.v = b.p + s*b.v 中的 t)
Pt inter(const Line& a, const Line& b) {
    double t = cross(b.p - a.p, b.v) / cross(a.v, b.v);
    return a.p + a.v * t;
}

// =====================================================================
// 半平面交主函数: 返回交出的凸多边形顶点（逆时针顺序）; 空集返回空 vector。
// 约定: 所有 Line 的左侧为可行半平面。
// =====================================================================
vector<Pt> halfPlaneIntersection(vector<Line> L) {
    for (auto& l : L) l.ang = atan2(l.v.y, l.v.x);
    // 按极角排序; 极角相同时, 更靠左（更严格）的排前面
    sort(L.begin(), L.end(), [](const Line& a, const Line& b) {
        if (fabs(a.ang - b.ang) > EPS) return a.ang < b.ang;
        return cross(a.v, b.p - a.p) < 0;
    });

    deque<Line> q;
    for (const Line& l : L) {
        if (!q.empty() && fabs(q.back().ang - l.ang) <= EPS)
            continue;                       // 平行同向: 已保留最左（最严格）的, 跳过
        while (q.size() >= 2) {
            Pt p = inter(q[q.size() - 2], q.back());
            if (onLeft(l, p)) break;        // 新线使队尾交点合法, 停止弹出
            q.pop_back();                   // 否则队尾半平面无效, 弹出
        }
        q.push_back(l);
    }
    // 首尾衔接: 队尾线约束可能使队首交点失效
    while (q.size() >= 2) {
        Pt p = inter(q[q.size() - 2], q.back());
        if (onLeft(q.front(), p)) break;
        q.pop_back();
    }
    if (q.size() < 3) return {};            // 有效线不足 3 条 -> 凸核为空/退化
    // 兜底: 首尾两条线的交点若不在队首左侧, 也视为空
    Pt last = inter(q.back(), q.front());
    if (!onLeft(q.front(), last)) return {};
    // 相邻线两两求交, 得到凸多边形顶点
    vector<Pt> res;
    for (size_t i = 0; i < q.size(); i++)
        res.push_back(inter(q[i], q[(i + 1) % q.size()]));
    return res;
}

// 是否有公共区域（凸核非空）
bool hasCommonRegion(vector<Line> L) {
    return !halfPlaneIntersection(std::move(L)).empty();
}

// 多边形面积（鞋带公式）, 用于验证
double polygonArea(const vector<Pt>& poly) {
    double s = 0;
    for (size_t i = 0; i < poly.size(); i++) {
        const Pt& a = poly[i];
        const Pt& b = poly[(i + 1) % poly.size()];
        s += cross(a, b);
    }
    return fabs(s) / 2.0;
}

// =====================================================================
// 构造半平面 ax + by + c >= 0 对应的有向线（左侧 = ax+by+c>0）:
//   取直线上一点 p, 方向向量取 v = (b, -a), 因 cross((b,-a),(a,b)) = a^2+b^2 > 0,
//   故其左侧恰为 ax + by + c >= 0 的区域。
// =====================================================================
Line makeLine(double a, double b, double c) {
    Pt p;
    if (fabs(a) > fabs(b)) p = {-c / a, 0.0};
    else                   p = {0.0, -c / b};
    Pt v = {b, -a};
    return {p, v, 0.0};
}
