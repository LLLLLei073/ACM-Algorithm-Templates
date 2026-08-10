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
import time
import argparse
from datetime import datetime

import parse_cpp
import parse_md
import build_graph
import compile_check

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
    """将 problems 的 templateIds 关联到实际模板 (通过文件名匹配 + 算法关键词模糊匹配)。"""
    for p in problems:
        matched = []
        # 1) 文件名/标题精确匹配
        for tid in p['templateIds']:
            for t in templates:
                if tid in t['fileName'] or t['fileName'].startswith(tid) or tid.replace(' ', '') in t['fileName']:
                    if t['id'] not in matched:
                        matched.append(t['id'])
                    break
        # 2) 算法关键词模糊匹配模板标题
        algs = p.get('algorithms', [])
        for alg in algs:
            alg_low = alg.lower()
            for t in templates:
                title_low = t['title'].lower()
                if alg_low and len(alg_low) >= 3 and (
                    alg_low in title_low or title_low in alg_low
                    or any(alg_low in (x or '').lower() for x in t['tags'])
                ):
                    if t['id'] not in matched:
                        matched.append(t['id'])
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


def add_usage_stats(templates, problems):
    """从 应用示例 + 题目映射 统计每个模板的使用场次。"""
    # 题目 → 模板 映射 (problems 已有 matchedTemplates)
    prob_refs = {}   # template_id -> [(contest, prob_id)]
    for p in problems:
        contest = p.get('contest', '')
        for tid in p.get('matchedTemplates', []):
            prob_refs.setdefault(tid, []).append((contest, p['id']))

    for t in templates:
        contests = set()
        count = 0
        # 1) 注释里的应用示例
        for app in t['applications']:
            c = app.get('contest', '')
            if c:
                contests.add(c)
            else:
                prob = app.get('problem', '')
                if 'summer' in prob.lower():
                    contests.add('26summer')
                elif '省赛' in prob:
                    contests.add('26省赛')
            count += 1
        # 2) 题目映射引用
        for c, pid in prob_refs.get(t['id'], []):
            contests.add(c)
            count += 1
        t['usageCount'] = count
        t['usageContests'] = sorted(contests)


def file_snapshot(base_dir):
    """收集所有源文件的 mtime, 用于增量检测。"""
    snap = {}
    for category in ['数据结构', '图论', '字符串', '数学', '其他']:
        d = os.path.join(base_dir, category)
        if os.path.isdir(d):
            for f in os.listdir(d):
                if f.endswith('.cpp'):
                    p = os.path.join(d, f)
                    snap[os.path.relpath(p, base_dir)] = os.path.getmtime(p)
    for f in ['知识点速查.md', '集训知识点总汇.md', '2026省赛算法汇总.md', '杭电多校5知识点汇总.md']:
        p = os.path.join(base_dir, f)
        if os.path.exists(p):
            snap[f] = os.path.getmtime(p)
    return snap


def changed_files(old, new):
    return [k for k in new if old.get(k) != new.get(k)]


def run_build(verbose=False, check=False, embed=False):
    """执行一次完整构建 (封装, 供 watch 复用)。"""
    parser_proxy = argparse.Namespace(verbose=verbose, check=check, embed=embed)
    return _build(parser_proxy)


def main():
    parser = argparse.ArgumentParser(description='ACM 知识库构建')
    parser.add_argument('--embed', action='store_true', help='生成向量嵌入 (需 Ollama)')
    parser.add_argument('--verbose', action='store_true', help='详细输出')
    parser.add_argument('--check', action='store_true', help='编译校验模板 (g++ -fsyntax-only)')
    parser.add_argument('--watch', action='store_true', help='监听源文件变更, 自动重建')
    args = parser.parse_args()

    if args.watch:
        watch_mode(args)
    else:
        _build(args)


def watch_mode(args):
    print("进入监听模式 (Ctrl+C 退出). 检测到 .cpp/.md 变更自动重建...")
    prev = None
    try:
        while True:
            snap = file_snapshot(BASE)
            if prev is not None:
                changed = changed_files(prev, snap)
                if changed:
                    print(f"\n>>> 检测到变更: {', '.join(changed[:5])}{'...' if len(changed) > 5 else ''}")
                    _build(args)
            else:
                print("首次构建...")
                _build(args)
            prev = snap
            time.sleep(2)
    except KeyboardInterrupt:
        print("\n已退出监听模式")


def _build(args):
    """主构建逻辑 (从 main 提取)。"""
    print("== 1/6 解析 .cpp 模板 ==")
    templates = collect_templates(args.verbose)
    print(f"    共 {len(templates)} 个模板")

    print("== 2/6 解析 .md 汇总 ==")
    problems, concepts, notes = parse_md.parse_all(BASE)
    print(f"    题目 {len(problems)}, 概念 {len(concepts)}")

    print("== 3/6 关联模板/题目/相关/统计 ==")
    link_problem_templates(templates, problems)
    add_related(templates)
    add_usage_stats(templates, problems)

    print("== 4/6 构建知识图谱 ==")
    graph = build_graph.build(templates, concepts, problems)
    print(f"    节点 {len(graph['nodes'])}, 边 {len(graph['links'])}")

    print("== 5/6 编译校验 ==")
    if args.check:
        compile_check.check_all(templates, BASE, args.verbose)
    else:
        for t in templates:
            t['compileOk'] = None

    print("== 6/6 输出 JSON ==")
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
    if args.check:
        ok = sum(1 for t in templates if t.get('compileOk') is True)
        fail = sum(1 for t in templates if t.get('compileOk') is False)
        print(f"  编译校验: ✓ {ok} / ✗ {fail}")


if __name__ == '__main__':
    main()
