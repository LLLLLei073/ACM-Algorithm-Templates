#include <bits/stdc++.h>
using namespace std;

/**
 * ⚠ 应用: 简单字符模式匹配，不依赖字符串算法模板
 *
 * ***26summer第A题 - 梗病毒检测***
 * 题目：判断长度为8的字符串是否满足：
 *       第1、3、5、7个字符是辅音字母（非a,e,i,o,u）
 *       第2、4、6、8个字符是元音字母（a,e,i,o,u）
 *       n ≤ 1e5，所有字符串总长度 ≤ 1e6
 *
 * 算法：简单字符串模拟/模式匹配
 *       时间复杂度: O(总长度)
 *
 * 关键观察：
 * - 长度不为8直接排除
 * - 只需要检查奇数位(0-indexed: 0,2,4,6)不是元音
 * - 偶数位(0-indexed: 1,3,5,7)是元音
 * 前提条件（完整题解）：
 *   - 输入：n 行，每行一个长度 8 的小写字符串；
 *   - 约束 n≤1e5、总长度≤1e6；
 *   - 输出 Suspected Virus / Well-Being。
*/

bool isVowel(char c) {
    return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u';
}

bool isMemeLanguage(const string& s) {
    if (s.size() != 8) return false;
    // 第1,3,5,7个字符 (0-indexed: 0,2,4,6) 是辅音
    for (int i = 0; i < 8; i += 2) {
        if (isVowel(s[i])) return false;
    }
    // 第2,4,6,8个字符 (0-indexed: 1,3,5,7) 是元音
    for (int i = 1; i < 8; i += 2) {
        if (!isVowel(s[i])) return false;
    }
    return true;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    cin >> n;
    while (n--) {
        string s;
        cin >> s;
        if (isMemeLanguage(s))
            cout << "Suspected Virus\n";
        else
            cout << "Well-Being\n";
    }
    return 0;
}
