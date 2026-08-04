#include <bits/stdc++.h>
using namespace std;

/**
 * Trie 字典树
 * 支持插入字符串、查询字符串/前缀
 * son[节点编号][字符] = 子节点编号，根节点为0
 * 前提条件：
 *   - 默认小写 26 字符集（可改 ALPHABET 适配其他字符集）；
 *   - 01-Trie 处理数值范围由 MAXBIT 决定（本模板 30 位约覆盖 1e9，更大需加大 MAXBIT）；
 *   - 插入/查询复杂度 O(|S|)。
 */
const int TRIE_ALPHABET = 26;

void trieInit(vector<array<int, TRIE_ALPHABET>>& son, vector<int>& cnt, vector<int>& pass) {
    son.push_back({});
    cnt.push_back(0);
    pass.push_back(0);
}

void trieInsert(vector<array<int, TRIE_ALPHABET>>& son, vector<int>& cnt, vector<int>& pass, const string& s) {
    int u = 0;
    for (char ch : s) {
        int c = ch - 'a';
        if (!son[u][c]) {
            son[u][c] = son.size();
            son.push_back({});
            cnt.push_back(0);
            pass.push_back(0);
        }
        u = son[u][c];
        pass[u]++;
    }
    cnt[u]++;
}

int trieFind(vector<array<int, TRIE_ALPHABET>>& son, vector<int>& cnt, const string& s) {
    int u = 0;
    for (char ch : s) {
        int c = ch - 'a';
        if (!son[u][c]) return 0;
        u = son[u][c];
    }
    return cnt[u];
}

int triePrefix(vector<array<int, TRIE_ALPHABET>>& son, vector<int>& pass, const string& s) {
    int u = 0;
    for (char ch : s) {
        int c = ch - 'a';
        if (!son[u][c]) return 0;
        u = son[u][c];
    }
    return pass[u];
}

/**
 * 01-Trie (二进制Trie)
 * 用于处理异或有关问题，如最大异或对
 * 最好统一位数为 MAXBIT（如 30 处理 10^9 以内的数）
 */
const int TRIE01_MAXBIT = 30;

void trie01Init(vector<array<int, 2>>& son, vector<int>& cnt) {
    son.push_back({0, 0});
    cnt.push_back(0);
}

void trie01Insert(vector<array<int, 2>>& son, vector<int>& cnt, int x) {
    int u = 0;
    for (int i = TRIE01_MAXBIT; i >= 0; i--) {
        int bit = (x >> i) & 1;
        if (!son[u][bit]) {
            son[u][bit] = son.size();
            son.push_back({0, 0});
            cnt.push_back(0);
        }
        u = son[u][bit];
        cnt[u]++;
    }
}

int trie01MaxXor(vector<array<int, 2>>& son, int x) {
    int u = 0, res = 0;
    for (int i = TRIE01_MAXBIT; i >= 0; i--) {
        int bit = (x >> i) & 1;
        if (son[u][bit ^ 1]) {
            res |= (1 << i);
            u = son[u][bit ^ 1];
        } else {
            u = son[u][bit];
        }
    }
    return res;
}

int trie01MinXor(vector<array<int, 2>>& son, int x) {
    int u = 0, res = 0;
    for (int i = TRIE01_MAXBIT; i >= 0; i--) {
        int bit = (x >> i) & 1;
        if (son[u][bit]) {
            u = son[u][bit];
        } else {
            res |= (1 << i);
            u = son[u][bit ^ 1];
        }
    }
    return res;
}