#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
ACM 算法模板知识库构建脚本
用法:
  python build-kb.py              # 解析+图谱, 不含嵌入
  python build-kb.py --embed      # 含嵌入 (需 Ollama 运行中, 模型 bge-m3)
  python build-kb.py --verbose    # 详细输出
"""
import json
import os
import sys
import argparse
from datetime import datetime

import parse_cpp
import parse_md
import build_graph

BASE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT_DIR = os.path.join(BASE, 'web-viewer')


def collect_templates(verbose):
    """遍历 5 个分类目录，解析全部 .cpp。"""
    templates = []
    for category in ['数据结构', '图论', '字符串', '数学', '其他']:
        dir_path = os.path.join(BASE, category)
        if not os.path.isdir(dir_path):
            continue
        for f in sorted(os.listdir(dir_path)):
            if f.endswith('.cpp'):
                t = parse_cpp.parse_cpp(os.path.join(dir_path, f), category)
                templates.append(t)
                if verbose:
                    print(f"  ✓ [{category}] {t['title']}  ({t['status']})")
    return templates


def link_problem_templates(templates, problems):
    """将 problems 的 templateIds 关联到实际模板 (通过文件名匹配)。"""
    for p in problems:
        matched = []
        for tid in p['templateIds']:
            for t in templates:
                if tid in t['fileName'] or t['fileName'].startswith(tid) or tid.replace(' ', '') in t['fileName']:
                    if t['id'] not in matched:
                        matched.append(t['id'])
                    break
        p['matchedTemplates'] = matched


def add_related(templates):
    """根据手动关系表填充每个模板的 related 字段。"""
    from config import MANUAL_RELATED
    for a, b, reason in MANUAL_RELATED:
        ta = None
        tb = None
        for t in templates:
            if a in t['fileName'] or a in t['title']:
                ta = t['id']
            if b in t['fileName'] or b in t['title']:
                tb = t['id']
        if ta and tb:
            for t in templates:
                if t['id'] == ta and tb not in t['related']:
                    t['related'].append(tb)
                if t['id'] == tb and ta not in t['related']:
                    t['related'].append(ta)


def main():
    parser = argparse.ArgumentParser(description='ACM 知识库构建')
    parser.add_argument('--embed', action='store_true', help='生成向量嵌入 (需 Ollama)')
    parser.add_argument('--verbose', action='store_true', help='详细输出')
    args = parser.parse_args()

    print("== 1/5 解析 .cpp 模板 ==")
    templates = collect_templates(args.verbose)
    print(f"    共 {len(templates)} 个模板")

    print("== 2/5 解析 .md 汇总 ==")
    problems, concepts, notes = parse_md.parse_all(BASE)
    print(f"    题目 {len(problems)}, 概念 {len(concepts)}")

    print("== 3/5 关联模板/题目/相关 ==")
    link_problem_templates(templates, problems)
    add_related(templates)

    print("== 4/5 构建知识图谱 ==")
    graph = build_graph.build(templates, concepts, problems)
    print(f"    节点 {len(graph['nodes'])}, 边 {len(graph['links'])}")

    print("== 5/5 输出 JSON ==")
    os.makedirs(OUT_DIR, exist_ok=True)

    stats = {
        'templates': len(templates),
        'categories': 5,
        'problems': len(problems),
        'concepts': len(concepts),
        'graphNodes': len(graph['nodes']),
        'graphLinks': len(graph['links']),
    }

    output = {
        'version': '1.0',
        'builtAt': datetime.now().isoformat(timespec='seconds'),
        'stats': stats,
        'categories': {
            cat: meta for cat, meta in
            __import__('config').CATEGORIES.items()
        },
        'parts': __import__('config').PARTS,
        'templates': templates,
        'concepts': concepts,
        'problems': problems,
        'graph': graph,
    }

    json_path = os.path.join(OUT_DIR, 'kb-data.json')
    js_path = os.path.join(OUT_DIR, 'kb-data.js')

    with open(json_path, 'w', encoding='utf-8') as f:
        json.dump(output, f, ensure_ascii=False, indent=1)

    # 同时生成 JS 版本 (绕过 file:// CORS)
    with open(js_path, 'w', encoding='utf-8') as f:
        f.write('window.__KB_DATA__ = ')
        json.dump(output, f, ensure_ascii=False)
        f.write(';\n')

    # 嵌入生成
    if args.embed:
        try:
            import gen_embeddings
            gen_embeddings.build(templates)
            with open(json_path, 'w', encoding='utf-8') as f:
                json.dump(output, f, ensure_ascii=False, indent=1)
            with open(js_path, 'w', encoding='utf-8') as f:
                f.write('window.__KB_DATA__ = ')
                json.dump(output, f, ensure_ascii=False)
                f.write(';\n')
            print("    ✓ 嵌入已写入")
        except Exception as e:
            print(f"    ⚠ 嵌入生成失败: {e}")
            print("      提示: 需 Ollama 运行且安装嵌入模型 (ollama pull bge-m3)")
            print("      未生成嵌入时, 前端自动使用本地字符 n-gram 语义检索。")

    size_mb = os.path.getsize(json_path) / 1024 / 1024
    print(f"\n✓ 构建完成: {json_path}  ({size_mb:.2f} MB)")
    print(f"  模板: {len(templates)}, 题目: {len(problems)}, 概念: {len(concepts)}")
    print(f"  图谱: {len(graph['nodes'])} 节点 / {len(graph['links'])} 边")


if __name__ == '__main__':
    main()
