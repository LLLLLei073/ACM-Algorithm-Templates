# -*- coding: utf-8 -*-
"""模板编译校验: 对每个 .cpp 运行 g++ -fsyntax-only, 标记 compileOk。"""
import subprocess
import os
import shutil
import sys


def gcc_available():
    """检查 g++ 是否可用。"""
    if not shutil.which('g++'):
        return False
    try:
        subprocess.run(['g++', '--version'], capture_output=True, timeout=15)
        return True
    except Exception:
        return False


def check_template(file_path, std='c++17', timeout=60):
    """对单个模板做语法检查。返回 (ok, error_summary)。"""
    cmd = ['g++', f'-std={std}', '-fsyntax-only', file_path]
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout)
        if r.returncode == 0:
            return True, ''
        # 提取错误摘要 (前 3 行)
        errs = [l.strip() for l in r.stderr.splitlines() if l.strip()]
        summary = errs[0][:200] if errs else 'compile error'
        return False, summary
    except subprocess.TimeoutExpired:
        return False, 'timeout (>%ds)' % timeout
    except Exception as e:
        return False, str(e)[:200]


def check_all(templates, base_dir, verbose=False):
    """为所有模板添加 compileOk 字段。返回统计。"""
    stats = {'ok': 0, 'fail': 0, 'skip': 0}
    if not gcc_available():
        print("    ⚠ 未找到 g++ (gcc 未安装), 跳过编译校验")
        for t in templates:
            t['compileOk'] = None
        return stats

    for t in templates:
        path = os.path.join(base_dir, t['filePath'].replace('/', os.sep))
        ok, err = check_template(path)
        t['compileOk'] = ok
        if ok:
            stats['ok'] += 1
        else:
            stats['fail'] += 1
            if verbose:
                print(f"    ✗ {t['fileName'][:50]} :: {err}")
    if verbose:
        print(f"    编译校验: ✓{stats['ok']} / ✗{stats['fail']} / 跳过 {stats['skip']}")
    return stats
