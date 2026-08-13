# -*- coding: utf-8 -*-
"""解析 Markdown 汇总文件，提取 题目/概念/知识点。"""
import re
import os

PROBLEM_PATTERN = r'(H\d+)[-—－](\d+)|(N\d+)[-—－]([A-Z])|(26(?:省赛|summer|集训))[\s\-—－]*([A-Z])'


def _find_problems(text):
    """从文本中提取所有题号，返回集合。"""
    found = set()
    for m in re.finditer(PROBLEM_PATTERN, text):
        if m.group(1):
            found.add(f"{m.group(1)}-{m.group(2)}")
        elif m.group(3):
            found.add(f"{m.group(3)}-{m.group(4)}")
        elif m.group(5):
            contest = '26省赛' if '省赛' in m.group(5) else '26summer'
            found.add(f"{m.group(5).replace('26', '26')}-{m.group(6)}")
    return found


def _parse_table_rows(lines):
    """解析 Markdown 表格，返回行列表 [[cell,...], ...]。"""
    rows = []
    for line in lines:
        line = line.strip()
        if not line.startswith('|'):
            continue
        cells = [c.strip() for c in line.strip('|').split('|')]
        if all(set(c) <= set(':-') for c in cells):
            continue  # 分隔行
        if cells and all(c == '' for c in cells):
            continue
        rows.append(cells)
    return rows


def _find_template_in_cell(cell):
    """从表格单元中找模板文件名/路径。"""
    m = re.search(r'`([^`]*\.cpp)`', cell)
    if m:
        name = m.group(1)
        return os.path.basename(name).rsplit('.cpp', 1)[0]
    m = re.search(r'[`\[]([^`\]|]*模板[^`\]|]*)', cell)
    if m:
        return m.group(1).strip()
    return ''


def parse_knowledge_points(text):
    """解析 集训知识点总汇 的知识点条目 → concepts + relations。"""
    concepts = []
    # 二级标题 → 学科分类
    current_section = ''
    for line in text.split('\n'):
        m = re.match(r'^##\s+(.+)', line)
        if m:
            current_section = m.group(1).strip()
        # 编号知识点: 1. **名称**（别名）
        m2 = re.match(r'^(\d+)\.\s+\*\*(.+?)\*\*\s*(?:（([^）]*)）)?\s*$', line.strip())
        if m2:
            name = m2.group(2).strip()
            alias = m2.group(3) or ''
            concepts.append({
                'id': name,
                'name': name,
                'alias': alias,
                'type': 'technique',
                'section': current_section,
                'templates': [],
                'derived': [],
                'description': '',
                'problems': [],
                'source': '集训知识点总汇.md',
            })
    return concepts


def parse_problem_table(text, source):
    """解析 省赛/多校 逐题表格 → problems。"""
    problems = []
    lines = text.split('\n')
    rows = _parse_table_rows(lines)
    # 找到表头包含 题 或 题号 的行
    for cells in rows:
        joined = ' '.join(cells)
        first = cells[0].strip()
        # 表头行跳过
        if any(k in first for k in ['题', '#', '题号', '编号']):
            continue
        # 题号需含字母(如 A/26B/H3-1002) 或为纯数字(如 1001..1012)
        if not first or not (re.search(r'[A-Z]', first) or re.fullmatch(r'\d{3,}', first)):
            continue
        pid = first.upper()
        # 规范化: A 或 26B
        title = ''
        algorithms = []
        difficulty = 0
        template_ids = []
        for c in cells[1:]:
            if not c or c in ['—', '-']:
                continue
            dm = re.search(r'[★☆]{1,5}', c)
            if dm:
                difficulty = dm.group(0).count('★')
            tm = _find_template_in_cell(c)
            if tm:
                template_ids.append(tm)
            # 算法名 (中文或英文技术词)
            algs = re.findall(r'[A-Za-z][A-Za-z0-9+/\-()]{2,30}', c)
            algorithms.extend(algs)
        # 标题: 找中文描述
        tm_title = re.search(r'[（(]([^（）()]{2,30})[)）]', joined)
        if not title and tm_title:
            title = tm_title.group(1)
        problems.append({
            'id': pid,
            'contest': source.replace('.md', ''),
            'title': title,
            'difficulty': difficulty,
            'algorithms': algorithms,
            'templateIds': template_ids,
            'source': source,
        })
    return problems


def parse_all(base_dir):
    """解析所有 Markdown 汇总文件。返回 (problems, concepts, knowledge_notes)。"""
    md_files = [
        '知识点速查.md',
        '集训知识点总汇.md',
        '2026省赛算法汇总.md',
        '杭电多校5知识点汇总.md',
        '杭电多校6_牛客7知识点汇总.md',
        '杭电多校7知识点汇总.md',
        '杭电多校8知识点汇总.md',
        '牛客多校8知识点汇总.md',
        'CF-Round1115_1116知识点汇总.md',
    ]
    problems = []
    concepts = []
    knowledge_notes = []

    for f in md_files:
        path = os.path.join(base_dir, f)
        if not os.path.exists(path):
            continue
        with open(path, 'r', encoding='utf-8') as fh:
            text = fh.read()
        # 问题表
        if '逐题' in text or '省赛' in f or '多校' in f:
            probs = parse_problem_table(text, f)
            problems.extend(probs)
        # 知识点
        if '要点' in text and ('代表题' in text):
            kps = parse_knowledge_points(text)
            concepts.extend(kps)
        knowledge_notes.append({'file': f, 'text': text})

    # 合并去重
    seen = set()
    uniq_problems = []
    for p in problems:
        key = (p['id'], p['contest'])
        if key not in seen:
            seen.add(key)
            uniq_problems.append(p)
        else:
            # 合并 templateIds
            for up in uniq_problems:
                if (up['id'], up['contest']) == key:
                    for t in p['templateIds']:
                        if t and t not in up['templateIds']:
                            up['templateIds'].append(t)
                    if p['difficulty'] > up['difficulty']:
                        up['difficulty'] = p['difficulty']

    # 概念去重
    seen_c = set()
    uniq_concepts = []
    for c in concepts:
        if c['id'] not in seen_c:
            seen_c.add(c['id'])
            uniq_concepts.append(c)

    return uniq_problems, uniq_concepts, knowledge_notes


def match_template_keywords(cell, templates):
    """将表格中的模板引用关联到具体模板。"""
    name = _find_template_in_cell(cell)
    if not name:
        return []
    for t in templates:
        if t['fileName'].startswith(name) or name in t['fileName'] or t['fileName'] in name:
            return [t['id']]
    # 模糊: 名称包含匹配
    for t in templates:
        if name in t['title']:
            return [t['id']]
    return []
