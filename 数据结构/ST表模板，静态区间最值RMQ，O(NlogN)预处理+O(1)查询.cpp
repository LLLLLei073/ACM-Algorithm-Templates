#include <bits/stdc++.h>
using namespace std;

/**
 * ST 表 (Sparse Table)
 * 用于静态区间最值查询 (RMQ)
 * 预处理: O(n log n), 查询: O(1)
 * 不支持修改
 *
 * 模板化: 用 Compare 比较器统一支持 max / min--
 *   默认 less<T> 用于查询最小值;
 *   用 greater<T> 用于查询最大值, 例如:
 *     sparseTableInit<int, greater<int>>(stMax, lgMax, a);
 *
 * 可扩展: 只要二元运算满足幂等性 (x op x == x) 即可套用 ST 表,
 *   如 gcd / lcm / 按位与 / 按位或 等。查询公式:
 *   op(st[l][k], st[r-(1<<k)+1][k])。
 * 前提条件：
 *   - 数组只读（建表后不支持修改）；
 *   - 合并运算须满足幂等性（x op x == x）：max/min/gcd/按位与或；
 *   - 0-indexed，查询 [l,r] 闭区间。
*/
template <typename T, typename Compare = less<T>>
void sparseTableInit(vector<vector<T>>& st, vector<int>& lg, const vector<T>& a) {
    Compare cmp;
    int n = a.size();
    lg.resize(n + 1);
    lg[1] = 0;
    for (int i = 2; i <= n; i++)
        lg[i] = lg[i / 2] + 1;

    int K = lg[n] + 1;
    st.assign(n, vector<T>(K));
    for (int i = 0; i < n; i++)
        st[i][0] = a[i];
    for (int j = 1; j < K; j++) {
        for (int i = 0; i + (1 << j) - 1 < n; i++) {
            T x = st[i][j - 1], y = st[i + (1 << (j - 1))][j - 1];
            st[i][j] = cmp(x, y) ? x : y;
        }
    }
}

template <typename T, typename Compare = less<T>>
T sparseTableQuery(vector<vector<T>>& st, vector<int>& lg, int l, int r) {
    Compare cmp;
    int len = r - l + 1;
    int k = lg[len];
    T x = st[l][k], y = st[r - (1 << k) + 1][k];
    return cmp(x, y) ? x : y;
}

// 使用示例:
// vector<vector<int>> stMax;
// vector<int> lgMax;
// sparseTableInit<int, greater<int>>(stMax, lgMax, a);  // 最大值 ST 表
// int mx = sparseTableQuery<int, greater<int>>(stMax, lgMax, l, r);
