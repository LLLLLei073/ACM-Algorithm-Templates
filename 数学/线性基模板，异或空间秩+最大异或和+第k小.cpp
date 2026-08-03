#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * 线性基 (Linear Basis) — 异或空间的秩与张成
 * 维护一组线性无关的向量 (按最高位), 支持:
 *   insert(x): 尝试把 x 插入基, 成功返回 true (x 与已有基线性无关);
 *   maxXor():  集合中任意子集异或的最大值;
 *   kth():     所有可表示值中第 k 小 (k 从 0 开始), 需先 rebuild;
 *   rank():    基的大小 = 异或空间维度;  可表示值的个数 = 2^rank。
 *
 * 同算法多用途:
 *   1) 判断某值能否被集合异或表示 (N2-B 线性基);
 *   2) 最大/第 k 小异或和;
 *   3) 可扩展到任意模 2 向量空间 (多维向量线性基)。
 * 前提条件：
 *   - 值域在 2^62 内（LOG=62，更大需加大并改 ll 为 i128 或分块）；
 *   - 调用 kth 前必须先 rebuild()；
 *   - 可表示值的个数 = 2^rank，k ∈ [0, 2^rank)。
*/

struct LinearBasis {
    static const int LOG = 62; // 处理 2^62 以内, 需要更大可改 63
    array<ll, LOG> p;          // p[i] 的最高位是 i

    LinearBasis() { p.fill(0); }

    // 插入 x, 线性无关返回 true
    bool insert(ll x) {
        for (int i = LOG - 1; i >= 0; i--) {
            if (!(x >> i & 1)) continue;
            if (!p[i]) { p[i] = x; return true; }
            x ^= p[i];
        }
        return false; // x 可由基线性表示
    }

    // 最大异或和 (贪心, 从高到低)
    ll maxXor() const {
        ll res = 0;
        for (int i = LOG - 1; i >= 0; i--)
            if ((res ^ p[i]) > res) res ^= p[i];
        return res;
    }

    // 是否可由集合异或表示
    bool representable(ll x) const {
        LinearBasis t = *this;
        return !t.insert(x); // insert 失败 ⟺ 线性相关 ⟺ 可表示
    }

    // 高斯消元成"阶梯形": 使每个 p[i] 只含其最高位为最低的独立向量,
    // 便于求第 k 小。注意 rebuild 后 p 表示空间不变。
    void rebuild() {
        for (int i = LOG - 1; i >= 0; i--)
            for (int j = i - 1; j >= 0; j--)
                if (p[i] >> j & 1) p[i] ^= p[j];
    }

    // 第 k 小异或和 (k 从 0 开始, 0 ≤ k < 2^rank)。使用前先 rebuild()。
    ll kth(ll k) const {
        vector<ll> base;
        for (int i = 0; i < LOG; i++)
            if (p[i]) base.push_back(p[i]); // 已按最高位升序
        ll res = 0;
        for (int i = 0; i < (int)base.size(); i++)
            if (k >> i & 1) res ^= base[i];
        return res;
    }

    // 异或空间维数
    int rank() const {
        int c = 0;
        for (ll x : p) if (x) c++;
        return c;
    }
};

// ============================================================================
// 使用示例:
//   LinearBasis b;
//   b.insert(7); b.insert(1); b.insert(5);
//   ll mx = b.maxXor();           // 最大异或和
//   b.rebuild();
//   ll k0 = b.kth(0);             // 最小异或值 (通常是 0 或最小基)
// ============================================================================
