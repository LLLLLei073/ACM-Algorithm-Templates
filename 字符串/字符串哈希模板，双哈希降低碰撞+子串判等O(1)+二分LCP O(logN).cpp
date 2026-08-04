#include <bits/stdc++.h>
using namespace std;
typedef unsigned long long ull;

/**
 * 字符串哈希 (String Hashing)
 * 使用双哈希降低冲突概率
 * 支持：子串哈希、判断子串相等
 * 前提条件：
 *   - 单哈希存在碰撞风险，双哈希碰撞概率≈1/(MOD1·MOD2)；
 *   - BASE 取大于字符集的数（131/13331），MOD 取大质数（1e9+7/1e9+9/2^61-1）；
 *   - 预处理 O(n) 后，子串判等 O(1)、二分 LCP O(log n)；
 *   - 注意 1-indexed 下标约定。
*/

// 双哈希模数
const ull HASH_MOD1 = 1000000007;
const ull HASH_MOD2 = 1000000009;
const ull HASH_BASE = 131;

vector<ull> hashH1, hashH2, hashP1, hashP2;

void hashInit(const string& s) {
    int n = s.size();
    hashH1.resize(n + 1, 0); hashH2.resize(n + 1, 0);
    hashP1.resize(n + 1, 1); hashP2.resize(n + 1, 1);
    for (int i = 1; i <= n; i++) {
        hashH1[i] = (hashH1[i - 1] * HASH_BASE + s[i - 1]) % HASH_MOD1;
        hashH2[i] = (hashH2[i - 1] * HASH_BASE + s[i - 1]) % HASH_MOD2;
        hashP1[i] = hashP1[i - 1] * HASH_BASE % HASH_MOD1;
        hashP2[i] = hashP2[i - 1] * HASH_BASE % HASH_MOD2;
    }
}

pair<ull, ull> hashGet(int l, int r) {
    ull v1 = (hashH1[r] + HASH_MOD1 - hashH1[l - 1] * hashP1[r - l + 1] % HASH_MOD1) % HASH_MOD1;
    ull v2 = (hashH2[r] + HASH_MOD2 - hashH2[l - 1] * hashP2[r - l + 1] % HASH_MOD2) % HASH_MOD2;
    return {v1, v2};
}

bool hashEqual(int l1, int r1, int l2, int r2) {
    return hashGet(l1, r1) == hashGet(l2, r2);
}

int hashLcp(int l1, int r1, int l2, int r2) {
    int lo = 0, hi = min(r1 - l1 + 1, r2 - l2 + 1);
    while (lo < hi) {
        int mid = (lo + hi + 1) / 2;
        if (hashEqual(l1, l1 + mid - 1, l2, l2 + mid - 1))
            lo = mid;
        else
            hi = mid - 1;
    }
    return lo;
}

/**
 * 轻量级单哈希版本 (更快，但有碰撞风险)
 */
const ull SINGLE_HASH_MOD = (1ULL << 61) - 1;
const ull SINGLE_HASH_BASE = 131;

vector<ull> singleHashH, singleHashP;

void singleHashInit(const string& s) {
    int n = s.size();
    singleHashH.resize(n + 1, 0);
    singleHashP.resize(n + 1, 1);
    for (int i = 1; i <= n; i++) {
        singleHashH[i] = (singleHashH[i - 1] * SINGLE_HASH_BASE + s[i - 1]) % SINGLE_HASH_MOD;
        singleHashP[i] = singleHashP[i - 1] * SINGLE_HASH_BASE % SINGLE_HASH_MOD;
    }
}

ull singleHashGet(int l, int r) {
    return (singleHashH[r] + SINGLE_HASH_MOD - singleHashH[l - 1] * singleHashP[r - l + 1] % SINGLE_HASH_MOD) % SINGLE_HASH_MOD;
}
