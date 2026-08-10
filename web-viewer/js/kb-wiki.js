/* ============ Wiki 文档模块 ============ */
(function () {
  'use strict';

  let KB;
  let pages = [];
  let activePage = 'overview';

  const CAT_ORDER = ['数据结构', '图论', '字符串', '数学', '其他'];

  function init(kb) {
    KB = kb;
    buildPages();
    renderNav();
    renderPage('overview');
    KB.on('tab', (name) => { if (name === 'wiki') renderPage(activePage); });
  }

  function show() { renderPage(activePage); }

  function buildPages() {
    pages = [
      { id: 'overview', name: '总览' },
      { id: 'complexity', name: '复杂度对比' },
      { id: 'compare', name: '算法对比' },
      { id: 'path', name: '学习路径' },
      { id: 'contest', name: '比赛复盘' },
    ];
  }

  function renderNav() {
    KB.$('wikiNav').innerHTML = pages.map(p =>
      `<div class="wn-item${p.id === activePage ? ' on' : ''}" data-wpage="${p.id}">${KB.esc(p.name)}</div>`).join('');
    KB.$('wikiNav').addEventListener('click', (e) => {
      const it = e.target.closest('[data-wpage]');
      if (!it) return;
      activePage = it.dataset.wpage;
      renderNav();
      renderPage(activePage);
    });
  }

  function renderPage(id) {
    const el = KB.$('wikiInner');
    const fn = {
      overview: renderOverview,
      complexity: renderComplexity,
      compare: renderCompare,
      path: renderPath,
      contest: renderContest,
    }[id] || renderOverview;
    el.innerHTML = fn();
    el.querySelectorAll('[data-topen]').forEach(a => a.addEventListener('click', (e) => {
      const tid = e.target.dataset.topen;
      KB.switchTab('browser');
      setTimeout(() => Browser.goTo(tid), 250);
    }));
  }

  // ---------- 总览 ----------
  function renderOverview() {
    const d = KB.data;
    const tpl = d.templates;
    const completed = tpl.filter(t => t.status === 'completed').length;
    const drafts = tpl.filter(t => t.status !== 'completed').length;
    const pct = Math.round(completed / tpl.length * 100);
    const catCounts = CAT_ORDER.map(c => ({ cat: c, n: tpl.filter(t => t.category === c).length }));

    let html = `<div class="wc-head">总览</div><div class="wc-sub">ACM 算法模板知识库 · 构建于 ${KB.esc(d.builtAt || '')}</div>`;
    html += `<div class="stats-grid">
      <div class="stat-card"><div class="v">${tpl.length}</div><div class="k">模板文件</div></div>
      <div class="stat-card"><div class="v">${d.problems.length}</div><div class="k">比赛题目</div></div>
      <div class="stat-card"><div class="v">${d.concepts.length}</div><div class="k">知识点</div></div>
      <div class="stat-card"><div class="v">${d.graph.nodes.length}</div><div class="k">图谱节点</div></div>
      <div class="stat-card"><div class="v">${d.graph.links.length}</div><div class="k">图谱关系</div></div>
    </div>`;

    html += `<h2>完成度</h2>
      <div class="bar-label"><span>已完成 ${completed} · 草稿/待补 ${drafts}</span><span>${pct}%</span></div>
      <div class="progress-bar"><div class="fill" style="width:${pct}%"></div></div>`;

    html += `<h2>分类分布</h2>`;
    for (const { cat, n } of catCounts) {
      const p = Math.round(n / tpl.length * 100);
      const color = KB.catMeta(cat).color;
      html += `<div class="bar-label"><span>${KB.esc(cat)} (${n})</span><span>${p}%</span></div>
        <div class="progress-bar"><div class="fill" style="width:${p}%; background:${color}"></div></div>`;
    }

    html += `<h2>题解 / 草稿清单</h2><table>
      <tr><th>文件</th><th>状态</th><th>分类</th></tr>`;
    tpl.filter(t => t.part === 'solution' || t.status !== 'completed').forEach(t => {
      html += `<tr><td><a class="tlink" data-topen="${KB.esc(t.id)}">${KB.esc(t.title)}</a></td>
        <td>${KB.statusLabel(t.status)} ${KB.esc(t.status)}</td><td>${KB.esc(t.category)}</td></tr>`;
    });
    html += `</table>`;
    return html;
  }

  // ---------- 复杂度对比 ----------
  function renderComplexity() {
    let html = `<div class="wc-head">复杂度对比</div><div class="wc-sub">各模板预处理 / 查询复杂度一览（自动生成）</div>`;
    for (const cat of CAT_ORDER) {
      const items = KB.templates.filter(t => t.category === cat && t.part === 'algo' && t.status === 'completed');
      if (!items.length) continue;
      html += `<h2>${KB.esc(cat)} (${items.length})</h2><table>
        <tr><th>算法</th><th>预处理</th><th>查询 / 单次</th><th>复杂度原文</th></tr>`;
      items.forEach(t => {
        html += `<tr><td><a class="tlink" data-topen="${KB.esc(t.id)}">${KB.esc(t.title)}</a></td>
          <td>${KB.esc(t.complexity.preprocess || '—')}</td>
          <td>${KB.esc(t.complexity.query || '—')}</td>
          <td>${KB.esc(t.complexity.raw || '')}</td></tr>`;
      });
      html += `</table>`;
    }
    return html;
  }

  // ---------- 算法对比 ----------
  function renderCompare() {
    const groups = buildCompareGroups();
    let html = `<div class="wc-head">算法对比</div><div class="wc-sub">同类算法横向对比 · 何时选哪个（自动从标签/关系生成）</div>`;
    for (const g of groups) {
      html += `<h2>${KB.esc(g.name)}</h2><div class="cmp-grid">`;
      for (const t of g.items) {
        html += `<div class="cmp-card">
          <h3><a class="tlink" data-topen="${KB.esc(t.id)}">${KB.esc(t.title)}</a></h3>
          <div class="row"><b>复杂度</b> ${KB.esc(t.complexity.raw || '—')}</div>
          <div class="row"><b>用途</b> ${KB.esc((t.useCases || []).join('；') || t.description)}</div>
          <div class="row"><b>标签</b> ${KB.esc((t.tags || []).join('、'))}</div>
        </div>`;
      }
      html += `</div>`;
    }
    if (!groups.length) html += `<div class="empty">暂无对比组</div>`;
    return html;
  }

  function buildCompareGroups() {
    const byTag = {};
    KB.templates.filter(t => t.part === 'algo').forEach(t => {
      (t.tags || []).forEach(tag => {
        (byTag[tag] = byTag[tag] || []).push(t);
      });
    });
    // 选取 2-4 个同标签的组
    const groups = [];
    const preferred = [
      ['区间查询', ['线段树', '树状数组', 'ST表', '主席树']],
      ['SCC', ['Tarjan', 'Kosaraju']],
      ['字符串匹配', ['KMP', 'AC自动机', '后缀数组', '后缀自动机']],
      ['异或', ['线性基', '带右端值异或线性基', '01-Trie']],
      ['网络流', ['Dinic', 'MCMF', '匈牙利']],
      ['动态规划', ['经典DP', '区间DP', '数位DP', '状压DP', '期望DP']],
      ['博弈', ['博弈SG', '巴什博弈']],
      ['数论', ['数论合集', '素数筛', 'Miller-Rabin']],
    ];
    for (const [name, keys] of preferred) {
      const items = keys.map(k => KB.templates.find(t => t.title.includes(k) || (t.tags || []).includes(k))).filter(Boolean);
      if (items.length >= 2) groups.push({ name, items: items.slice(0, 5) });
    }
    return groups;
  }

  // ---------- 学习路径 ----------
  function renderPath() {
    const paths = buildPaths();
    let html = `<div class="wc-head">学习路径</div><div class="wc-sub">基于知识图谱的依赖关系生成推荐学习顺序（点击节点跳转模板）</div>`;
    for (const p of paths) {
      html += `<h2>${KB.esc(p.name)}</h2>`;
      for (const seq of p.sequences) {
        html += `<div style="margin-bottom:10px;">`;
        for (let i = 0; i < seq.length; i++) {
          const s = seq[i];
          if (s.type === 'template') {
            html += `<span class="path-node"><span class="pn" data-topen="${KB.esc(s.id)}">${KB.esc(s.label)}</span></span>`;
          } else {
            html += `<span class="path-node"><span class="pn" style="cursor:default; color:var(--muted)">${KB.esc(s.label)}</span></span>`;
          }
          if (i < seq.length - 1) html += `<span class="arrow">→</span>`;
        }
        html += `</div>`;
      }
    }
    return html;
  }

  function buildPaths() {
    const paths = [];
    // 从 derives 边构建链
    const derives = KB.data.graph.links.filter(l => l.type === 'derives');
    const findTmpl = (label) => KB.templates.find(t => t.title.includes(label) || t.title.includes(label.replace('树链剖分', '树链剖分')));

    // 数据结构链
    const dsChain = [['并查集', null], ['Kruskal 重构树', null], ['最小生成树', null]];
    const seq1 = [t('并查集'), t('Kruskal 重构树'), t('最小生成树')];
    // 区间数据结构
    const seq2 = [t('单调栈'), t('笛卡尔树')];
    const seq3 = [t('线段树'), t('主席树'), t('点分树')];
    // 字符串
    const seq4 = [t('KMP'), t('AC自动机'), t('后缀数组'), t('后缀自动机')];
    // 图论
    const seq5 = [t('Tarjan'), t('2-SAT')];
    const seq6 = [t('网络流'), t('最大权闭合子图')];
    // 数论/多项式
    const seq7 = [t('NTT'), t('多项式全家桶')];

    const clean = (seq) => seq.filter(Boolean);
    paths.push({ name: '数据结构', sequences: [clean(seq1), clean(seq2), clean(seq3)].filter(s => s.length >= 2) });
    paths.push({ name: '字符串', sequences: [clean(seq4)].filter(s => s.length >= 2) });
    paths.push({ name: '图论', sequences: [clean(seq5), clean(seq6)].filter(s => s.length >= 2) });
    paths.push({ name: '数论 / 多项式', sequences: [clean(seq7)].filter(s => s.length >= 2) });

    function t(label) {
      const tpl = KB.templates.find(x =>
        x.title.includes(label) ||
        (x.tags || []).some(tg => tg === label) ||
        (label && x.title.includes(label)));
      return tpl ? { type: 'template', id: tpl.id, label: tpl.title } : { type: 'concept', label };
    }
    return paths;
  }

  // ---------- 比赛复盘 ----------
  function renderContest() {
    const d = KB.data;
    let html = `<div class="wc-head">比赛复盘</div><div class="wc-sub">省赛 / 多校 / 集训 题目-算法映射与频率统计</div>`;

    // 分组
    const byContest = {};
    d.problems.forEach(p => {
      (byContest[p.contest] = byContest[p.contest] || []).push(p);
    });

    for (const [contest, probs] of Object.entries(byContest)) {
      html += `<h2>${KB.esc(contest)} (${probs.length} 题)</h2><table>
        <tr><th>题号</th><th>难度</th><th>算法 / 模板</th></tr>`;
      probs.sort((a, b) => a.id.localeCompare(b.id)).forEach(p => {
        const stars = '★'.repeat(p.difficulty || 0) || '—';
        const tmpls = (p.templateIds || []).map(tid => {
          const t = KB.templates.find(x => x.id.includes(tid) || tid.includes(x.id.split(/[,，]/)[0]));
          return t ? `<a class="tlink" data-topen="${KB.esc(t.id)}">${KB.esc(t.title)}</a>` : KB.esc(tid);
        }).join('、');
        html += `<tr><td><b>${KB.esc(p.id)}</b></td><td>${stars}</td><td>${tmpls}</td></tr>`;
      });
      html += `</table>`;
    }

    // 频率统计
    const freq = {};
    d.problems.forEach(p => (p.templateIds || []).forEach(t => {
      const tpl = KB.templates.find(x => x.id.includes(t) || t.includes(x.id.split(/[,，]/)[0]));
      const name = tpl ? tpl.title.split(/[ (（/]/)[0] : t;
      freq[name] = (freq[name] || 0) + 1;
    }));
    // 使用热力图: 按 usageContests 统计 模板×场次
    const usageTpls = KB.templates.filter(t => (t.usageCount || 0) > 0)
      .sort((a, b) => (b.usageCount || 0) - (a.usageCount || 0)).slice(0, 20);
    if (usageTpls.length) {
      const maxU = usageTpls[0].usageCount;
      html += `<h2>模板使用热力图 (按题目/应用引用)</h2>`;
      usageTpls.forEach(t => {
        const pct = (t.usageCount / maxU * 100).toFixed(0);
        html += `<div class="freq-bar"><span class="fname">${KB.esc(t.title.split(/[ (（/]/)[0])}</span>
          <div class="fbar"><div class="ffill" style="width:${pct}%; background:var(--color-accent-deep)"></div></div>
          <span class="fcount">${t.usageCount}</span></div>`;
        if (t.usageContests && t.usageContests.length) {
          html += `<div style="font:500 10px/1.6 var(--font-mono);color:var(--color-muted);margin:-4px 0 10px 138px">场次: ${KB.esc(t.usageContests.join(' · '))}</div>`;
        }
      });
    }

    // 模板质量评分分布
    const ql = {};
    KB.templates.forEach(t => { ql[t.quality] = (ql[t.quality] || 0) + 1; });
    html += `<h2>模板质量评分分布</h2><div class="stats-grid">`;
    [0, 1, 2, 3, 4, 5].forEach(s => {
      const n = ql[s] || 0;
      const pct = KB.templates.length ? (n / KB.templates.length * 100).toFixed(0) : 0;
      html += `<div class="stat-card"><div class="v" style="font-size:16px">${'★'.repeat(s)}${'☆'.repeat(5 - s)}</div>
        <div class="k">${n} 个模板 · ${pct}%</div></div>`;
    });
    html += `</div>`;

    // 编译状态
    const ok = KB.templates.filter(t => t.compileOk === true).length;
    const fail = KB.templates.filter(t => t.compileOk === false).length;
    const skip = KB.templates.filter(t => t.compileOk === null).length;
    html += `<h2>编译校验</h2>
      <div class="bar-label"><span>✓ 可编译 ${ok} · ⚠ 失败 ${fail} · 未校验 ${skip}</span><span>${skip ? '运行 build-kb.py --check' : ''}</span></div>
      <div class="progress-bar"><div class="fill" style="width:${KB.templates.length ? (ok / KB.templates.length * 100).toFixed(0) : 0}%"></div></div>`;

    return html;
  }

  window.Wiki = { init, show };
})();
