#include <bits/stdc++.h>
using namespace std;

/**
 * ST 表 (Sparse Table)
 * 用于静态区间最值查询 (RMQ)
 * 预处理: O(n log n), 查询: O(1)
 * 不支持修改
 *
 * 模板化: 用 Compare 比较器统一支持 max / min——
 *   默认 less<T> 用于查询最小值;
 *   用 greater<T> 用于查询最大值, 例如:
 *     using SparseTableMax = SparseTable<int, greater<int>>;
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
struct SparseTable {
    Compare cmp; // 比较器: less -> min, greater -> max
    vector<vector<T>> st;
    vector<int> lg; // 预处理的log2

    SparseTable(const vector<T>& a) {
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
                st[i][j] = better(st[i][j - 1], st[i + (1 << (j - 1))][j - 1]);
            }
        }
    }

    // 查询区间最值: [l, r] (0-indexed 闭区间)
    T query(int l, int r) {
        int len = r - l + 1;
        int k = lg[len];
        return better(st[l][k], st[r - (1 << k) + 1][k]);
    }

    // 按比较器取"更优"值: less -> 取较小, greater -> 取较大
    T better(const T& a, const T& b) const {
        return cmp(a, b) ? a : b;
    }
};

// 使用示例
using SparseTableMax = SparseTable<int, greater<int>>; // 最大值 ST 表
