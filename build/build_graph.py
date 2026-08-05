# -*- coding: utf-8 -*-
"""构建知识图谱 (节点+边)。"""
from config import CATEGORIES, MANUAL_RELATED, MANUAL_DERIVES

NODE_TEMPLATE = 'template'
NODE_CATEGORY = 'category'
NODE_CONCEPT = 'concept'
NODE_PROBLEM = 'problem'

EDGE_BELONGS = 'belongs_to'
EDGE_CONCEPT = 'has_concept'
EDGE_APPLIED = 'applied_in'
EDGE_RELATED = 'related'
EDGE_DERIVES = 'derives'


def _find_template(templates, keyword):
    """按文件名关键词找模板。"""
    for t in templates:
        if keyword in t['fileName'] or keyword in t['title'] or keyword in t['id']:
            return t['id']
        # 反向: 模板名包含关键词前缀
        base = keyword.replace('模板', '')
        if base and base in t['title']:
            return t['id']
    return None


def build(templates, concepts, problems):
    """构建图谱。返回 {nodes, links}。"""
    nodes = []
    links = []

    # 分类节点
    for cat, meta in CATEGORIES.items():
        nodes.append({
            'id': 'c:' + cat,
            'type': NODE_CATEGORY,
            'label': cat,
            'size': 22,
            'color': meta['color'],
        })

    # 模板节点
    for t in templates:
        color = CATEGORIES[t['category']]['color']
        nodes.append({
            'id': 't:' + t['id'],
            'type': NODE_TEMPLATE,
            'label': t['title'][:20],
            'category': t['category'],
            'status': t['status'],
            'size': 8 if t['status'] == 'completed' else 6,
            'color': color,
        })
        # belongs_to
        links.append({
            'source': 't:' + t['id'],
            'target': 'c:' + t['category'],
            'type': EDGE_BELONGS,
            'weight': 1,
        })

    # 概念节点 (从 tags 推断)
    concept_map = {}
    for c in concepts:
        cid = 'c:' + c['id']
        concept_map[c['name']] = cid
        nodes.append({
            'id': cid,
            'type': NODE_CONCEPT,
            'label': c['name'],
            'size': 12,
            'color': '#fbbf24',
            'section': c.get('section', ''),
        })

    # 模板 → 概念 (tags)
    for t in templates:
        for tag in t['tags']:
            cid = concept_map.get(tag)
            if not cid:
                cid = 'c:' + tag
                if cid not in [n['id'] for n in nodes]:
                    nodes.append({
                        'id': cid,
                        'type': NODE_CONCEPT,
                        'label': tag,
                        'size': 12,
                        'color': '#fbbf24',
                    })
                concept_map[tag] = cid
            links.append({
                'source': 't:' + t['id'],
                'target': cid,
                'type': EDGE_CONCEPT,
                'weight': 1,
            })

    # 模板 → 题目 (applications)
    problem_map = {}
    for p in problems:
        pid = 'p:' + p['id']
        if pid not in problem_map:
            problem_map[p['id']] = pid
            nodes.append({
                'id': pid,
                'type': NODE_PROBLEM,
                'label': p['id'],
                'contest': p['contest'],
                'difficulty': p['difficulty'],
                'size': 6,
                'color': '#94a3b8',
            })
    for t in templates:
        for app in t['applications']:
            pid = problem_map.get(app['problem'])
            if pid:
                links.append({
                    'source': 't:' + t['id'],
                    'target': pid,
                    'type': EDGE_APPLIED,
                    'weight': 2,
                })

    # 手动 related 边
    for a, b, reason in MANUAL_RELATED:
        ta = _find_template(templates, a)
        tb = _find_template(templates, b)
        if ta and tb and ta != tb:
            links.append({
                'source': 't:' + ta,
                'target': 't:' + tb,
                'type': EDGE_RELATED,
                'weight': 2,
                'reason': reason,
            })

    # tags 重叠 ≥2 → related
    seen_pairs = set()
    for i in range(len(templates)):
        for j in range(i + 1, len(templates)):
            t1, t2 = templates[i], templates[j]
            overlap = set(t1['tags']) & set(t2['tags'])
            if len(overlap) >= 2:
                key = tuple(sorted([t1['id'], t2['id']]))
                if key not in seen_pairs:
                    seen_pairs.add(key)
                    links.append({
                        'source': 't:' + t1['id'],
                        'target': 't:' + t2['id'],
                        'type': EDGE_RELATED,
                        'weight': 1,
                        'reason': '共用标签: ' + ','.join(list(overlap)[:3]),
                    })

    # 手动 derives 边
    for a, b, reason in MANUAL_DERIVES:
        ca = concept_map.get(a)
        cb = concept_map.get(b)
        if not ca:
            ca = 'c:' + a
            if ca not in [n['id'] for n in nodes]:
                nodes.append({'id': ca, 'type': NODE_CONCEPT, 'label': a, 'size': 12, 'color': '#fbbf24'})
                concept_map[a] = ca
        if not cb:
            cb = 'c:' + b
            if cb not in [n['id'] for n in nodes]:
                nodes.append({'id': cb, 'type': NODE_CONCEPT, 'label': b, 'size': 12, 'color': '#fbbf24'})
                concept_map[b] = cb
        links.append({
            'source': ca,
            'target': cb,
            'type': EDGE_DERIVES,
            'weight': 2,
            'reason': reason,
        })

    return {'nodes': nodes, 'links': links}
