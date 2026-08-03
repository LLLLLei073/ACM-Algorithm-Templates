#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * 二分查找模板合集
 * 包含：整数二分、实数二分、三分查找
 * 前提条件：
 *   - 核心前提是**单调性**（数组有序 / 答案可行性与答案单调）；
 *   - 整数二分注意区间开闭与 mid 取整：口诀"l=mid 则 mid 上取整(+1)，r=mid 则 mid 下取整"防死循环；
 *   - 实数二分固定迭代 80 次保证精度；
 *   - 三分要求函数单峰（整数三分注意结尾暴力扫剩余 2-3 个点）；
 *   - firstTrue/lastTrue 要求谓词单调。
*/

// ==============================
// 1. 整数二分
// ==============================

// 寻找左边界 (第一个 >= target 的位置)
int lowerBound(const vector<int>& a, int target) {
    int l = 0, r = a.size(); // r 是开区间
    while (l < r) {
        int mid = l + (r - l) / 2;
        if (a[mid] >= target)
            r = mid;
        else
            l = mid + 1;
    }
    return l; // 返回 a.size() 表示未找到
}

// 寻找右边界 (第一个 > target 的位置)
int upperBound(const vector<int>& a, int target) {
    int l = 0, r = a.size();
    while (l < r) {
        int mid = l + (r - l) / 2;
        if (a[mid] > target)
            r = mid;
        else
            l = mid + 1;
    }
    return l;
}

// 二分答案模板 — "最大的可行解"
int maxFeasible(ll low, ll high, function<bool(ll)> check) {
    while (low < high) {
        ll mid = low + (high - low + 1) / 2;
        if (check(mid))
            low = mid;
        else
            high = mid - 1;
    }
    return low;
}

// 二分答案模板 — "最小的可行解"
int minFeasible(ll low, ll high, function<bool(ll)> check) {
    while (low < high) {
        ll mid = low + (high - low) / 2;
        if (check(mid))
            high = mid;
        else
            low = mid + 1;
    }
    return low;
}

// ==============================
// 2. 实数二分
// ==============================
double realBinarySearch(double low, double high, function<bool(double)> check) {
    for (int iter = 0; iter < 80; iter++) { // 80次迭代保证高精度
        double mid = (low + high) / 2;
        if (check(mid))
            high = mid; // 或 low = mid 取决于具体问题
        else
            low = mid;
    }
    return low;
}

// ==============================
// 3. 三分查找 (单峰函数的最值)
// ==============================

// 整数三分 — 求最大值
ll ternarySearchMax(int l, int r, function<ll(int)> f) {
    while (r - l > 2) {
        int m1 = l + (r - l) / 3;
        int m2 = r - (r - l) / 3;
        if (f(m1) < f(m2))
            l = m1;
        else
            r = m2;
    }
    ll ans = f(l);
    for (int i = l + 1; i <= r; i++)
        ans = max(ans, f(i));
    return ans;
}

// 实数三分 — 求最小值
double ternarySearchMin(double l, double r, function<double(double)> f) {
    for (int iter = 0; iter < 80; iter++) {
        double m1 = l + (r - l) / 3;
        double m2 = r - (r - l) / 3;
        if (f(m1) < f(m2))
            r = m2;
        else
            l = m1;
    }
    return f((l + r) / 2);
}

// ==============================
// 4. 整数域上的单调谓词二分 (最通用形式)
//    pred(x) 单调: 一旦为 true 之后恒 true (求第一个 true),
//    或一旦 false 之后恒 false (求最后一个 true)。
// ==============================

// 第一个使 pred 为 true 的位置 (闭区间 [lo, hi]); 若均 false 返回 hi+1
ll firstTrue(ll lo, ll hi, function<bool(ll)> pred) {
    while (lo < hi) {
        ll mid = lo + (hi - lo) / 2;
        if (pred(mid)) hi = mid;
        else lo = mid + 1;
    }
    return lo;
}

// 最后一个使 pred 为 true 的位置 (闭区间 [lo, hi]); 若均 false 返回 lo-1
ll lastTrue(ll lo, ll hi, function<bool(ll)> pred) {
    while (lo < hi) {
        ll mid = lo + (hi - lo + 1) / 2;
        if (pred(mid)) lo = mid;
        else hi = mid - 1;
    }
    return lo;
}
// 口诀: "l=mid 则 mid 上取整 (+1), r=mid 则 mid 下取整", 避免区间只差 1 时死循环。
// lowerBound/upperBound 即 firstTrue/lastTrue 在数组上的特例。
