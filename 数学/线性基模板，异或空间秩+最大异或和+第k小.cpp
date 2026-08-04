#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

/**
 * 线性基 (Linear Basis) - 异或空间的秩与张成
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

const int LB_LOG = 62;
array<ll, LB_LOG> basisP;

void basisInit() { basisP.fill(0); }

bool basisInsert(ll x) {
    for (int i = LB_LOG - 1; i >= 0; i--) {
        if (!(x >> i & 1)) continue;
        if (!basisP[i]) { basisP[i] = x; return true; }
        x ^= basisP[i];
    }
    return false;
}

ll basisMaxXor() {
    ll res = 0;
    for (int i = LB_LOG - 1; i >= 0; i--)
        if ((res ^ basisP[i]) > res) res ^= basisP[i];
    return res;
}

bool basisRepresentable(ll x) {
    return !basisInsert(x);
}

void basisRebuild() {
    for (int i = LB_LOG - 1; i >= 0; i--)
        for (int j = i - 1; j >= 0; j--)
            if (basisP[i] >> j & 1) basisP[i] ^= basisP[j];
}

ll basisKth(ll k) {
    vector<ll> base;
    for (int i = 0; i < LB_LOG; i++)
        if (basisP[i]) base.push_back(basisP[i]);
    ll res = 0;
    for (int i = 0; i < (int)base.size(); i++)
        if (k >> i & 1) res ^= base[i];
    return res;
}

int basisRank() {
    int c = 0;
    for (ll x : basisP) if (x) c++;
    return c;
}

// ============================================================================
// 使用示例:
//   basisInit();
//   basisInsert(7); basisInsert(1); basisInsert(5);
//   ll mx = basisMaxXor();           // 最大异或和
//   basisRebuild();
//   ll k0 = basisKth(0);             // 最小异或值 (通常是 0 或最小基)
// ============================================================================
