# -*- coding: utf-8 -*-
"""
嵌入生成 (可选)：调用 Ollama embed API 为每个模板生成向量。
需要 Ollama 运行中并安装嵌入模型:
    ollama pull bge-m3        (多语言, 推荐)
    ollama pull nomic-embed-text
用法: python gen_embeddings.py [模型名]
"""
import os
import sys
import urllib.request
import json

OLLAMA_URL = 'http://localhost:11434/api/embed'
EMBED_MODEL = sys.argv[1] if len(sys.argv) > 1 else 'bge-m3'


def _call_ollama(payload):
    req = urllib.request.Request(
        OLLAMA_URL,
        data=json.dumps(payload).encode('utf-8'),
        headers={'Content-Type': 'application/json'},
    )
    with urllib.request.urlopen(req, timeout=120) as resp:
        return json.loads(resp.read().decode('utf-8'))


def embedding_text(t):
    """为模板构建嵌入文本 (标题+描述+复杂度+标签+用途+前提)。"""
    parts = [
        t['title'],
        t['description'],
        t['complexity']['raw'] if t['complexity'] else '',
        '标签: ' + ', '.join(t['tags']),
        '用途: ' + '; '.join(t['useCases']),
    ]
    if t.get('prerequisites'):
        parts.append('前提: ' + '; '.join(t['prerequisites'][:3]))
    return '\n'.join(p for p in parts if p)


def build(templates):
    """批量生成嵌入并写回 templates。"""
    if not templates:
        return
    texts = [embedding_text(t) for t in templates]

    print(f"    生成嵌入: 模型={EMBED_MODEL}, {len(texts)} 条")

    # 分批调用 (每批 8 条)
    BATCH = 8
    all_emb = []
    for i in range(0, len(texts), BATCH):
        batch = texts[i:i + BATCH]
        resp = _call_ollama({'model': EMBED_MODEL, 'input': batch})
        embs = resp.get('embeddings', [])
        if not embs:
            raise RuntimeError(f"模型 {EMBED_MODEL} 不支持嵌入 (API 未返回向量)")
        all_emb.extend(embs)
        print(f"    ✓ 批 {i // BATCH + 1}/{(len(texts) - 1) // BATCH + 1}")

    for t, emb in zip(templates, all_emb):
        t['embedding'] = emb
    return templates


if __name__ == '__main__':
    with open(os.path.join(os.path.dirname(__file__), '..', 'web-viewer', 'kb-data.json'),
              encoding='utf-8') as f:
        data = json.load(f)
    build(data['templates'])
    out = os.path.join(os.path.dirname(__file__), '..', 'web-viewer', 'kb-data.json')
    with open(out, 'w', encoding='utf-8') as f:
        json.dump(data, f, ensure_ascii=False, indent=1)
    print(f"✓ 完成，维度: {len(data['templates'][0].get('embedding', []))}")
