# -*- coding: utf-8 -*-
"""解析 .cpp 模板文件，提取结构化元数据。"""
import re
import os

from config import (DRAFT_MARKERS, PARTIAL_MARKERS, KEYWORD_CONCEPTS,
                    CATEGORIES, PROBLEM_PATTERN)


def _clean_line(line):
    """去掉行首注释符号和空白。"""
    s = line.strip()
    s = re.sub(r'^/\*\*?\s*', '', s)
    s = re.sub(r'^\*\s*', '', s)
    s = re.sub(r'^\*\*?\s*', '', s)
    return s.strip()


def _extract_header_comment(code):
    """提取文件头部第一个 /** ... */ 注释块。"""
    m = re.search(r'/\*\*([\s\S]*?)\*/\s*', code)
    if not m:
        return None
    return m.group(1)


def _split_blocks(lines):
    """按字段标题切分头部注释为区块列表 [(label, [lines]), ...]。"""
    # 字段标题：中文冒号/全角/半角，如 前提条件： 同算法多用途: 下标约定:
    field_re = re.compile(r'^([\u4e00-\u9fff0-9A-Za-z\s()（）·\-+/]{2,20})[：:]\s*$')
    blocks = []
    cur = ('_head', [])
    for raw in lines:
        line = _clean_line(raw)
        if not line:
            continue
        m = field_re.match(line)
        if m and cur[0] != '_head':
            blocks.append(cur)
            cur = (m.group(1).strip(), [])
        elif m and cur[0] == '_head' and len(cur[1]) > 1:
            # 标题后紧跟另一个标题
            blocks.append(cur)
            cur = (m.group(1).strip(), [])
        else:
            cur[1].append(line)
    if cur[1] or cur[0] != '_head':
        blocks.append(cur)
    return blocks


def _is_field_line(line):
    return re.match(r'^[\u4e00-\u9fff0-9A-Za-z\s()（）·\-+/]{2,20}[：:]\s*$', line) is not None


def _is_decorative(line):
    """装饰行: 全由 = - * # ~ 组成。"""
    if not line:
        return False
    cleaned = line.replace(' ', '').replace('·', '')
    if not cleaned:
        return True
    return all(ch in '=-*#~_.' for ch in cleaned)


def _is_warning(line):
    """警告/标记行: 以 ⚠❗** 开头 或含 '同算法多用途:' 作为首行。"""
    return line.startswith(('⚠', '❗')) or '====' in line[:20]


def _clean_title(t):
    """清理标题中的 ** *** 星号包裹。"""
    t = t.strip()
    t = re.sub(r'^\*+', '', t)
    t = re.sub(r'\*+$', '', t)
    return t.strip()


def parse_header(header):
    """从头部注释块提取字段。返回 dict。"""
    if not header:
        return {}
    lines = header.split('\n')
    # 第一个有效行 → title (跳过装饰/警告/字段行)
    title = ''
    desc_lines = []
    idx = 0
    for i, raw in enumerate(lines):
        t = _clean_line(raw)
        if not t:
            continue
        if _is_decorative(t):
            continue
        if _is_warning(t) and not title:
            continue
        if _is_field_line(t) and not title:
            continue
        if not title:
            title = _clean_title(t)
            idx = i + 1
        else:
            break
    # 第二行及后续非字段/装饰/警告行 → 描述
    for raw in lines[idx:]:
        t = _clean_line(raw)
        if not t:
            continue
        if _is_decorative(t) or _is_warning(t):
            continue
        if _is_field_line(t):
            break
        desc_lines.append(t)

    # 提取字段区块
    blocks = _split_blocks(lines[idx:])

    prereqs = []
    uses = []
    complexity_raw = ''
    index_conv = []
    for label, body in blocks:
        lname = label.strip()
        if '前提' in lname:
            for b in body:
                b = b.lstrip('-•* ')
                if b:
                    prereqs.append(b)
        elif '多用途' in lname or '用途' in lname:
            for b in body:
                b = re.sub(r'^\s*\d+[)）.]\s*', '', b)
                b = b.lstrip('-•* ')
                if b:
                    uses.append(b)
        elif '复杂度' in lname or '时间' in lname:
            complexity_raw = ' '.join(body).strip()
        elif '下标' in lname or '约定' in lname:
            index_conv = body

    # 从描述行尝试提取复杂度
    if not complexity_raw:
        for d in desc_lines:
            m = re.search(r'(?:复杂度|时间复杂度)[:：]?\s*(O\([^)]+\)[^\n，。;；]*)', d)
            if m:
                complexity_raw = m.group(1)
                break
        if not complexity_raw:
            m = re.search(r'复杂度[:：]?\s*([^，。;；]+)', ' '.join(desc_lines))
            if m:
                complexity_raw = m.group(1).strip()

    return {
        'fullName': title,
        'description': ' '.join(desc_lines).strip(),
        'prerequisites': prereqs,
        'useCases': uses,
        'complexity_raw': complexity_raw,
        'indexConvention': index_conv,
    }


def extract_complexity(raw):
    """从复杂度原文提取 预处理/查询/空间。"""
    if not raw:
        return {'preprocess': '', 'query': '', 'space': '', 'raw': ''}
    comp = {'preprocess': '', 'query': '', 'space': '', 'raw': raw}
    # 匹配所有 O(...)
    os_ = re.findall(r'O\([^)]*\)', raw)
    if len(os_) >= 2:
        comp['preprocess'] = os_[0]
        comp['query'] = os_[1]
    elif len(os_) == 1:
        comp['query'] = os_[0]
    # 尝试按 '/' 拆分 建/改查
    if '/' in raw and not comp['preprocess']:
        parts = [p.strip() for p in raw.split('/')]
        if len(parts) >= 2:
            comp['preprocess'] = parts[0]
            comp['query'] = parts[1]
    return comp


def extract_applications(code):
    """从文末 应用示例 提取题目映射。"""
    apps = []
    # 找 应用示例 相关段落
    for m in re.finditer(r'应用示例[:：]\s*([^\n]*)', code):
        line = m.group(0)
        after = code[m.end():m.end() + 1200]
        # 提取题号
        prob = ''
        pm = re.search(PROBLEM_PATTERN, line)
        if pm:
            prob = (pm.group(1).replace('26', '') + '-' + pm.group(2)) if pm.group(1).startswith('26') and pm.group(1) != '26summer' else (pm.group(1) + '-' + pm.group(2) if pm.group(2) else pm.group(1))
            # 规范化
        title = line.strip()
        # 提取题目名称
        t = re.search(r'(?:题\s*)?([\u4e00-\u9fff][\u4e00-\u9fff0-9（）()、\s]{2,40})', title)
        if prob and t:
            apps.append({
                'problem': prob,
                'title': t.group(1).strip(),
                'desc': after[:80].split('\n')[0].strip()[:60],
            })
    return apps


def extract_tags(full_name, file_name, uses):
    """从文件名/注释提取标签。"""
    tags = []
    text = full_name + ' ' + file_name
    for kw, tag in KEYWORD_CONCEPTS.items():
        if kw in text:
            if tag not in tags:
                tags.append(tag)
    # 从 uses 提取常用算法名
    for u in uses:
        for kw, tag in KEYWORD_CONCEPTS.items():
            if kw in u and tag not in tags:
                tags.append(tag)
    return tags[:12]


def detect_status(header, code):
    """判断文件状态。"""
    full = header + ' ' + code[:3000]
    for m in DRAFT_MARKERS:
        if m in full:
            return 'draft'
    for m in PARTIAL_MARKERS:
        if m in full:
            return 'partial'
    return 'completed'


def extract_code_comments(code):
    """提取代码中的注释文本 (用于全文搜索)。"""
    comments = re.findall(r'//[^\n]*|/\*[\s\S]*?\*/', code)
    return ' '.join(c.strip() for c in comments if c.strip())


def quality_score(fields, applications, code):
    """模板质量评分 (0-5 星)。"""
    score = 0
    detail = {}
    # 描述
    if fields.get('description') and len(fields['description']) > 10:
        score += 1; detail['description'] = True
    else:
        detail['description'] = False
    # 复杂度
    if fields.get('complexity_raw'):
        score += 1; detail['complexity'] = True
    else:
        detail['complexity'] = False
    # 前提条件
    if len(fields.get('prerequisites', [])) >= 1:
        score += 1; detail['prerequisites'] = True
    else:
        detail['prerequisites'] = False
    # 用途/多用途
    if len(fields.get('useCases', [])) >= 1:
        score += 1; detail['useCases'] = True
    else:
        detail['useCases'] = False
    # 应用示例
    if applications:
        score += 1; detail['applications'] = True
    else:
        detail['applications'] = False
    # 额外: 注释覆盖率高
    if 'comments' in fields and len(fields.get('comments', '')) > 500:
        detail['richComments'] = True
    return score, detail


def parse_cpp(file_path, category):
    """解析单个 .cpp 文件。"""
    with open(file_path, 'r', encoding='utf-8', errors='replace') as f:
        code = f.read()

    file_name = os.path.basename(file_path)
    rel_path = file_path.replace('\\', '/')

    header = _extract_header_comment(code)
    fields = parse_header(header) if header else {}

    title = fields.get('fullName', '').strip()
    if not title:
        title = file_name.rsplit('.cpp', 1)[0]

    uses = fields.get('useCases', [])
    # 从头部注释提取应用示例题号
    applications = extract_applications(header or '') if header else []
    if not applications:
        applications = extract_applications(code)

    complexity = extract_complexity(fields.get('complexity_raw', ''))

    # 描述为空时回退到文件名 (文件名含丰富信息)
    description = fields.get('description', '').strip()
    if not description:
        description = file_name.rsplit('.cpp', 1)[0]

    is_contest = bool(re.match(r'^(26|H\d|N\d)', file_name))

    # 质量评分
    q, qDetail = quality_score(fields, applications, code)

    return {
        'id': file_name.rsplit('.cpp', 1)[0],
        'fileName': file_name,
        'filePath': rel_path,
        'category': category,
        'categoryCode': CATEGORIES[category]['code'],
        'title': title,
        'fullName': title,
        'description': description,
        'complexity': complexity,
        'prerequisites': fields.get('prerequisites', []),
        'useCases': uses,
        'indexConvention': fields.get('indexConvention', []),
        'tags': extract_tags(title, file_name, uses),
        'status': detect_status(header or '', code),
        'isDraft': detect_status(header or '', code) != 'completed',
        'applications': applications,
        'related': [],
        'quality': q,
        'qualityDetail': qDetail,
        'code': code,
        'comments': extract_code_comments(code),
        'part': 'solution' if is_contest else 'algo',
    }
