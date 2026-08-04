#include <bits/stdc++.h>
using namespace std;

/**
 * 高精度运算 (大整数)
 * 使用字符串或vector<int>表示，低位在前
 * 支持：加法、减法、乘法、除法(整除高精度/低精度)
 * 前提条件：
 *   - vector<int> 低位在前，结果需 trim 去前导零；
 *   - sub 要求 a ≥ b（保证非负）；
 *   - 高精度除法为减法模拟，大数时慢；乘法 O(nm)，超大数可换 NTT；
 *   - BigInt 类支持负数/比较/取模/IO。
*/

// 去除前导零
void trim(vector<int>& a) {
    while (a.size() > 1 && a.back() == 0)
        a.pop_back();
}

// 从字符串构造
vector<int> fromString(const string& s) {
    vector<int> a;
    for (int i = s.size() - 1; i >= 0; i--)
        a.push_back(s[i] - '0');
    return a;
}

// 转回字符串
string toString(const vector<int>& a) {
    string s;
    for (int i = a.size() - 1; i >= 0; i--)
        s.push_back(a[i] + '0');
    return s;
}

// ==============================
// 高精度比较: a < b
// ==============================
bool lessThan(const vector<int>& a, const vector<int>& b) {
    if (a.size() != b.size())
        return a.size() < b.size();
    for (int i = a.size() - 1; i >= 0; i--)
        if (a[i] != b[i]) return a[i] < b[i];
    return false; // 相等
}

// ==============================
// 高精度加法: a + b
// ==============================
vector<int> add(const vector<int>& a, const vector<int>& b) {
    vector<int> res;
    int carry = 0;
    for (size_t i = 0; i < max(a.size(), b.size()) || carry; i++) {
        if (i < a.size()) carry += a[i];
        if (i < b.size()) carry += b[i];
        res.push_back(carry % 10);
        carry /= 10;
    }
    return res;
}

// ==============================
// 高精度减法: a - b (假设 a >= b)
// ==============================
vector<int> sub(const vector<int>& a, const vector<int>& b) {
    vector<int> res;
    int borrow = 0;
    for (size_t i = 0; i < a.size(); i++) {
        int t = a[i] - borrow;
        if (i < b.size()) t -= b[i];
        if (t < 0) {
            t += 10;
            borrow = 1;
        } else {
            borrow = 0;
        }
        res.push_back(t);
    }
    trim(res);
    return res;
}

// ==============================
// 高精度乘法: a * b (高精度乘高精度)
// ==============================
vector<int> mul(const vector<int>& a, const vector<int>& b) {
    vector<int> res(a.size() + b.size(), 0);
    for (size_t i = 0; i < a.size(); i++) {
        int carry = 0;
        for (size_t j = 0; j < b.size() || carry; j++) {
            long long cur = res[i + j] + a[i] * 1LL * (j < b.size() ? b[j] : 0) + carry;
            res[i + j] = cur % 10;
            carry = cur / 10;
        }
    }
    trim(res);
    return res;
}

// 高精度乘低精度: a * b
vector<int> mulInt(const vector<int>& a, int b) {
    vector<int> res;
    int carry = 0;
    for (size_t i = 0; i < a.size() || carry; i++) {
        if (i < a.size()) carry += a[i] * b;
        res.push_back(carry % 10);
        carry /= 10;
    }
    trim(res);
    return res;
}

// ==============================
// 高精度除法: a / b (高精度除低精度)
// 返回 {商, 余数}
// ==============================
pair<vector<int>, int> divInt(const vector<int>& a, int b) {
    vector<int> res(a.size());
    int r = 0;
    for (int i = a.size() - 1; i >= 0; i--) {
        r = r * 10 + a[i];
        res[i] = r / b;
        r %= b;
    }
    trim(res);
    return {res, r};
}

// 高精度除法: a / b (高精度除高精度，二分商)
// 简化版使用减法模拟
vector<int> div(const vector<int>& a, const vector<int>& b) {
    vector<int> res, cur;
    for (int i = a.size() - 1; i >= 0; i--) {
        cur.insert(cur.begin(), a[i]);
        trim(cur);
        int cnt = 0;
        while (!lessThan(cur, b)) {
            cur = sub(cur, b);
            cnt++;
        }
        res.insert(res.begin(), cnt);
    }
    trim(res);
    return res;
}

// =====================================================================
// BigInt: 带符号大整数 (纯数据结构, 运算通过自由函数实现)
//   内部仍用低位在前的 vector<int>, base 10; neg 标记符号。
//   乘法为 O(nm), 除法为减法模拟(大数较慢); 超大数可用 NTT 优化乘法。
// =====================================================================

// 纯数据结构 (无方法)
struct BigInt {
    vector<int> d;      // 低位在前, 存绝对值
    bool neg = false;   // 是否为负
};

bool bigintIsZero(const BigInt& a) { return a.d.size() == 1 && a.d[0] == 0; }

string bigintToStr(const BigInt& a) {
    string s = a.neg ? "-" : "";
    for (int i = (int)a.d.size() - 1; i >= 0; i--) s.push_back(a.d[i] + '0');
    return s;
}

// 绝对值比较: <0 a<b, 0 相等, >0 a>b
int bigintAbsCmp(const vector<int>& a, const vector<int>& b) {
    if (a.size() != b.size()) return a.size() < b.size() ? -1 : 1;
    for (int i = (int)a.size() - 1; i >= 0; i--)
        if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
    return 0;
}

bool bigintLess(const BigInt& a, const BigInt& b) {
    if (a.neg != b.neg) return a.neg;
    int c = bigintAbsCmp(a.d, b.d);
    return a.neg ? (c > 0) : (c < 0);
}
bool bigintEqual(const BigInt& a, const BigInt& b) { return a.neg == b.neg && bigintAbsCmp(a.d, b.d) == 0; }
bool bigintNotEqual(const BigInt& a, const BigInt& b) { return !bigintEqual(a, b); }
bool bigintLeq(const BigInt& a, const BigInt& b) { return bigintLess(a, b) || bigintEqual(a, b); }
bool bigintGreater(const BigInt& a, const BigInt& b) { return bigintLess(b, a); }
bool bigintGeq(const BigInt& a, const BigInt& b) { return !bigintLess(a, b); }

BigInt bigintNeg(const BigInt& a) { BigInt r = a; if (!bigintIsZero(a)) r.neg = !r.neg; return r; }

BigInt bigintFromString(const string& s) {
    BigInt a;
    int i = 0; a.neg = false;
    if (i < (int)s.size() && (s[i] == '-' || s[i] == '+')) { a.neg = (s[i] == '-'); i++; }
    for (int j = s.size() - 1; j >= i; j--)
        if (isdigit(s[j])) a.d.push_back(s[j] - '0');
    trim(a.d);
    if (bigintIsZero(a)) a.neg = false;
    return a;
}

BigInt bigintFromLL(long long x) { return bigintFromString(to_string(x)); }

BigInt bigintAdd(const BigInt& a, const BigInt& b) {
    if (a.neg == b.neg) {
        BigInt r; r.d = add(a.d, b.d); r.neg = a.neg;
        if (bigintIsZero(r)) r.neg = false; return r;
    }
    int c = bigintAbsCmp(a.d, b.d);
    if (c == 0) return bigintFromLL(0);
    BigInt r;
    if (c > 0) { r.d = sub(a.d, b.d); r.neg = a.neg; }
    else       { r.d = sub(b.d, a.d); r.neg = b.neg; }
    if (bigintIsZero(r)) r.neg = false;
    return r;
}

BigInt bigintSub(const BigInt& a, const BigInt& b) { return bigintAdd(a, bigintNeg(b)); }

BigInt bigintMul(const BigInt& a, const BigInt& b) {
    BigInt r; r.d = mul(a.d, b.d); r.neg = (a.neg != b.neg);
    if (bigintIsZero(r)) r.neg = false; return r;
}

BigInt bigintDiv(const BigInt& a, const BigInt& b) {
    BigInt r; r.d = div(a.d, b.d); r.neg = (a.neg != b.neg);
    if (bigintIsZero(r)) r.neg = false; return r;
}

// 高精度 % 高精度 (余数符号与被除数一致, 与 C++ 语义相同)
BigInt bigintMod(const BigInt& a, const BigInt& b) {
    BigInt q = bigintDiv(a, b);
    return bigintSub(a, bigintMul(q, b));
}

istream& operator>>(istream& is, BigInt& x) { string s; is >> s; x = bigintFromString(s); return is; }
ostream& operator<<(ostream& os, const BigInt& x) { return os << bigintToStr(x); }
