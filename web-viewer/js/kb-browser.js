/* ============ 模板浏览模块 ============ */
(function () {
  'use strict';

  let KB;
  let compareIds = [];        // 对比模式选中的模板
  let favView = false;        // 是否只显示收藏

  function init(kb) {
    KB = kb;
    const s = KB.$('search');
    s.addEventListener('input', () => {
      KB.state.query = s.value;
      // 记录搜索历史 (防抖)
      if (s.value.trim().length >= 2) {
        KB.store.pushLimit('searchHist', s.value.trim(), 12);
      }
      refresh(); buildNav();
    });
    s.addEventListener('keydown', (e) => { if (e.key === 'Enter' && e.target.value.trim()) { e.preventDefault(); } });
    // 聚焦时显示搜索历史下拉
    s.addEventListener('focus', showSearchHist);

    KB.$('tagClear').onclick = () => { KB.state.tags.clear(); refresh(); buildNav(); };
    KB.$('expandAll').onclick = () => document.querySelectorAll('.card').forEach(c => setOpen(c, true));
    KB.$('collapseAll').onclick = () => document.querySelectorAll('.card').forEach(c => setOpen(c, false));

    KB.$('cmpBtn').onclick = () => openCompare();
    KB.$('cmpClear').onclick = () => { compareIds = []; updateCmpBtn(); };
    KB.$('favBtn').onclick = () => { favView = !favView; refresh(); buildNav(); };

    KB.$('nav').addEventListener('click', (e) => {
      const el = e.target.closest('[data-act]');
      if (!el) return;
      const act = el.dataset.act;
      if (act === 'all') { KB.state.part = null; KB.state.cat = null; favView = false; }
      else if (act === 'part') {
        KB.state.part = KB.state.part === el.dataset.part && !KB.state.cat ? null : el.dataset.part;
        KB.state.cat = null; favView = false;
      } else if (act === 'cat') {
        const part = el.dataset.part, cat = el.dataset.cat;
        if (KB.state.part === part && KB.state.cat === cat) KB.state.cat = null;
        else { KB.state.part = part; KB.state.cat = cat; }
        favView = false;
      } else if (act === 'fav') {
        favView = !favView;
      }
      refresh(); buildNav();
    });

    KB.$('gallery').addEventListener('click', (e) => {
      const actEl = e.target.closest('[data-act]');
      if (!actEl) return;
      const card = actEl.closest('.card');
      const act = actEl.dataset.act;
      if (act === 'toggle') setOpen(card, !card.classList.contains('open'));
      else if (act === 'fav') {
        e.stopPropagation();
        toggleFav(card.dataset.id, actEl);
      } else if (act === 'cmp') {
        e.stopPropagation();
        toggleCompare(card.dataset.id, actEl);
      } else if (act === 'tag') {
        e.stopPropagation();
        const tag = actEl.dataset.tag;
        KB.state.tags.has(tag) ? KB.state.tags.delete(tag) : KB.state.tags.add(tag);
        refresh(); buildNav();
      } else if (act === 'go') {
        e.stopPropagation();
        goTo(actEl.dataset.go);
      } else if (act === 'copy') {
        e.stopPropagation();
        copyCode(card, actEl);
      }
    });

    // 点击空白关闭搜索历史
    document.addEventListener('click', (e) => {
      if (!e.target.closest('.search')) hideSearchHist();
    });

    refresh();
    buildNav();
    updateCmpBtn();
    updateFavBtn();
  }

  // ---------- 收藏 ----------
  function getFavs() { return KB.store.get('favs', []); }
  function isFav(id) { return getFavs().includes(id); }
  function toggleFav(id, btn) {
    const favs = getFavs();
    const i = favs.indexOf(id);
    if (i >= 0) favs.splice(i, 1); else favs.unshift(id);
    KB.store.set('favs', favs);
    if (btn) btn.classList.toggle('faved', isFav(id));
    if (btn) btn.textContent = isFav(id) ? '★' : '☆';
    updateFavBtn();
    if (favView) refresh();
  }
  function updateFavBtn() {
    const n = getFavs().length;
    const el = KB.$('favCount');
    if (el) el.textContent = n;
    KB.$('favBtn').classList.toggle('fav-active', favView);
  }

  // ---------- 对比 ----------
  function toggleCompare(id, btn) {
    const i = compareIds.indexOf(id);
    if (i >= 0) compareIds.splice(i, 1); else if (compareIds.length < 3) compareIds.push(id);
    if (btn) btn.classList.toggle('cmp-on', compareIds.includes(id));
    updateCmpBtn();
  }
  function updateCmpBtn() {
    const btn = KB.$('cmpBtn');
    btn.textContent = `对比 (${compareIds.length})`;
    btn.disabled = compareIds.length < 2;
    // 卡片上的对比按钮状态同步
    document.querySelectorAll('[data-act="cmp"]').forEach(b => {
      b.classList.toggle('cmp-on', compareIds.includes(b.closest('.card').dataset.id));
    });
  }

  // ---------- 搜索历史 ----------
  function showSearchHist() {
    const hist = KB.store.get('searchHist', []);
    if (!hist.length || KB.state.query) return;
    const histEl = document.createElement('div');
    histEl.className = 'search-hist';
    histEl.innerHTML = hist.map((h, i) =>
      `<div class="sh-item" data-h="${KB.esc(h)}"><span>🕘</span>${KB.esc(h)}</div>`).join('');
    document.querySelector('.search').appendChild(histEl);
    histEl.querySelectorAll('.sh-item').forEach((el, i) => {
      el.addEventListener('click', () => {
        KB.$('search').value = el.dataset.h;
        KB.state.query = el.dataset.h;
        hideSearchHist();
        refresh(); buildNav();
      });
      el.addEventListener('mouseenter', () => {
        histEl.querySelectorAll('.sh-item').forEach(x => x.classList.remove('on'));
        el.classList.add('on');
      });
    });
    histEl.addEventListener('mouseleave', () => histEl.remove());
  }
  function hideSearchHist() {
    document.querySelector('.search-hist')?.remove();
  }

  function visibleList() {
    const q = (KB.state.query || '').trim().toLowerCase();
    const tagSet = KB.state.tags;
    const favs = getFavs();
    let list = KB.templates.filter(t => {
      if (favView && !favs.includes(t.id)) return false;
      if (KB.state.part && t.part !== KB.state.part) return false;
      if (KB.state.cat && t.category !== KB.state.cat) return false;
      if (tagSet.size && !(t.tags || []).some(x => tagSet.has(x))) return false;
      return true;
    });
    if (q && typeof SearchIndex !== 'undefined') {
      // 相关度排序
      const scored = new Map(SearchIndex.searchScored(q).map(x => [x.t.id, x.score]));
      list = list.filter(t => scored.has(t.id));
      list.sort((a, b) => (scored.get(b.id) || 0) - (scored.get(a.id) || 0));
    }
    return list;
  }

  function buildTagChips() {
    const cnt = {};
    KB.templates.forEach(t => (t.tags || []).forEach(x => cnt[x] = (cnt[x] || 0) + 1));
    const tags = Object.keys(cnt).sort((a, b) => cnt[b] - cnt[a]);
    const chips = KB.$('tagChips');
    chips.innerHTML = tags.map(tg =>
      `<span class="chip${KB.state.tags.has(tg) ? ' on' : ''}" data-tag="${KB.esc(tg)}">${KB.esc(tg)}<span style="opacity:.55">·${cnt[tg]}</span></span>`
    ).join('');
    KB.$('tagCount').textContent = tags.length;
    KB.$('tagChips').querySelectorAll('.chip').forEach(chip =>
      chip.addEventListener('click', () => {
        const t = chip.dataset.tag;
        KB.state.tags.has(t) ? KB.state.tags.delete(t) : KB.state.tags.add(t);
        refresh(); buildNav();
      }));
  }

  function buildNav() {
    buildTagChips();
    const nav = KB.$('nav');
    const parts = KB.data.parts || [{ code: 'algo', name: '算法模板' }, { code: 'solution', name: '题解/草稿' }];
    const favN = getFavs().length;
    const bits = [];
    bits.push(`<div class="nav-item all${!KB.state.part && !KB.state.cat && !favView ? ' on' : ''}" data-act="all"><span>全部</span></div>`);
    bits.push(`<div class="nav-item${favView ? ' on' : ''}" data-act="fav"><span>★ 收藏</span><span style="margin-left:auto;font-family:var(--font-mono);font-size:10.5px;color:var(--color-muted)">${favN}</span></div>`);
    // 最近查看
    const recents = KB.store.get('recentView', []).map(id => KB.getTemplate(id)).filter(Boolean);
    if (recents.length) {
      bits.push(`<div class="nav-part"><span class="code">recent</span>最近查看<span class="n">${recents.length}</span></div>`);
      recents.slice(0, 8).forEach(t => {
        bits.push(`<div class="nav-cat" data-act="go" data-go="${KB.esc(t.id)}"><span>${KB.esc(t.title.slice(0, 22))}</span></div>`);
      });
    }
    for (const p of parts) {
      const inPart = KB.templates.filter(t => t.part === p.code);
      bits.push(`<div class="nav-part"><span class="code">${KB.esc(p.code)}</span>${KB.esc(p.name)}<span class="n">${inPart.length}</span></div>`);
      const cats = ['数据结构', '图论', '字符串', '数学', '其他'].filter(c => inPart.some(t => t.category === c));
      for (const cat of cats) {
        const n = inPart.filter(t => t.category === cat).length;
        const on = KB.state.part === p.code && KB.state.cat === cat;
        bits.push(`<div class="nav-cat${on ? ' on' : ''}" data-act="cat" data-part="${KB.esc(p.code)}" data-cat="${KB.esc(cat)}"><span>${KB.esc(cat)}</span><span class="n">${n}</span></div>`);
      }
    }
    nav.innerHTML = bits.join('');
  }

  function buildCard(t) {
    const c = KB.catMeta(t.category);
    const rel = t.related || [];
    const el = document.createElement('section');
    el.className = 'card';
    el.id = 'card-' + t.id;
    el.dataset.id = t.id;
    const faved = isFav(t.id);
    const badge = t.status !== 'completed' ? `<span class="badge">${KB.statusLabel(t.status)}</span>` : '';
    const q = t.quality ? `<span class="badge" title="质量 ${t.quality}/5">${'★'.repeat(Math.round(t.quality))}${'☆'.repeat(5 - Math.round(t.quality))}</span>` : '';
    const compileBadge = t.compileOk === false ? `<span class="badge cbadge-fail" title="编译失败">⚠</span>`
      : t.compileOk === true ? `<span class="badge cbadge-ok" title="可编译">✓</span>` : '';
    el.innerHTML =
      `<div class="head" data-act="toggle">
        <span class="tag ${c.cls}">${c.tag}</span>
        <span class="title">${KB.esc(t.title)}${badge}${q}${compileBadge}</span>
        <span class="act">
          <button type="button" class="i-btn${faved ? ' faved' : ''}" data-act="fav" title="收藏">${faved ? '★' : '☆'}</button>
          <button type="button" class="i-btn${compareIds.includes(t.id) ? ' cmp-on' : ''}" data-act="cmp" title="加入对比">±</button>
          <span class="toggle">▾</span>
        </span>
      </div>
      <div class="metas">${(t.tags || []).map(m => `<span class="meta" data-act="tag" data-tag="${KB.esc(m)}">${KB.esc(m)}</span>`).join('')}</div>
      <div class="body">
        <div class="code-bar"><span class="file">${KB.esc(t.filePath)}</span><button type="button" class="copy" data-act="copy">复制</button></div>
        <pre><code>${KB.esc(t.code)}</code></pre>
        ${rel.length ? `<div class="rel"><div class="lbl">相关模板</div><div class="list">${rel.map(id => {
          const r = KB.getTemplate(id);
          return r ? `<span class="go" data-act="go" data-go="${KB.esc(id)}">${KB.esc(r.title)}</span>` : '';
        }).join('')}</div></div>` : ''}
      </div>`;
    return el;
  }

  function setOpen(card, open) {
    card.classList.toggle('open', open);
    const tg = card.querySelector('.toggle');
    if (tg) tg.textContent = open ? '▴' : '▾';
    const code = card.querySelector('code');
    if (open && typeof HL !== 'undefined') HL.highlight(code);
    if (open && code && !code.dataset.foldInit) {
      applyCodeFold(code);
    }
  }

  // ---------- 代码折叠 ----------
  // 计算折叠区间: 匹配函数/结构体/类 起始行, 花括号配对找结束
  function computeFoldRanges(code) {
    const lines = code.split('\n');
    const ranges = [];
    const sigRe = /^\s*(?:(?:inline\s+|static\s+|constexpr\s+|template\s*<[^>]*>\s*)*)(?:(?:struct|class|namespace|union|enum)\s+\w+|(?:(?:void|int|ll|long\s+long|bool|char|double|float|string|auto|unsigned|size_t|pair\s*<[^>]*>|vector\s*<[^>]*>|array\s*<[^>]*>)\s+[\w:<>,\s&*]+))\s*\([^;]*\)\s*(?:const\s*)?\{?$/;
    const depth = [];
    for (let i = 0; i < lines.length; i++) {
      const t = lines[i];
      // 跳过注释/预处理起始行
      const trimmed = t.trim();
      if (trimmed.startsWith('#') || trimmed.startsWith('//') || trimmed.startsWith('/*') || trimmed.startsWith('*')) continue;
      if (sigRe.test(t) || /^\s*struct\s+\w+\s*\{/.test(t) || /^\s*class\s+\w+/.test(t)) {
        // 找这个函数的结束: 从该行起花括号平衡
        let bal = 0, j = i;
        let started = false;
        for (; j < lines.length; j++) {
          // 粗略去字符串/注释
          const s = lines[j].replace(/"(?:\\.|[^"\\])*"/g, '').replace(/'[^']*'/g, '').replace(/\/\/.*$/, '');
          for (const ch of s) {
            if (ch === '{') { bal++; started = true; }
            else if (ch === '}') { bal--; }
          }
          if (started && bal === 0) break;
        }
        if (j > i) {
          ranges.push({ start: i, end: j, sig: t });
        }
      }
    }
    return ranges;
  }

  // 行级语法高亮 (带多行注释状态), 用于折叠后的分段渲染
  function highlightLines(code) {
    if (typeof HL === 'undefined') return code;
    const out = [];
    let inBlockComment = false;
    for (const line of code.split('\n')) {
      let hl = line;
      if (inBlockComment) {
        // 整行作为注释, 但检查是否闭合
        const endIdx = hl.indexOf('*/');
        if (endIdx >= 0) {
          const rest = hl.slice(endIdx + 2);
          inBlockComment = false;
          hl = `<span class="tok-cm">${KB.esc(hl.slice(0, endIdx + 2))}</span>` + HL.highlightCpp(rest);
        } else {
          hl = `<span class="tok-cm">${KB.esc(hl)}</span>`;
        }
      } else {
        // 检查行内是否开启块注释
        const st = line.indexOf('/*');
        const ln = line.indexOf('//');
        if (st >= 0 && (ln < 0 || st < ln)) {
          const endIdx = line.indexOf('*/', st + 2);
          if (endIdx < 0) {
            inBlockComment = true;
            const before = HL.highlightCpp(line.slice(0, st));
            hl = before + `<span class="tok-cm">${KB.esc(line.slice(st))}</span>`;
          } else {
            hl = HL.highlightCpp(line);
          }
        } else {
          hl = HL.highlightCpp(line);
        }
      }
      out.push(hl);
    }
    return out;
  }

  function applyCodeFold(code) {
    code.dataset.foldInit = '1';
    const raw = code.textContent;
    const ranges = computeFoldRanges(raw);
    if (!ranges.length) return;
    const lines = highlightLines(raw);
    // 反转折叠区间, 从后往前包裹
    const htmlParts = lines.slice();
    for (let k = ranges.length - 1; k >= 0; k--) {
      const r = ranges[k];
      const sig = htmlParts[r.start];
      const body = htmlParts.slice(r.start + 1, r.end + 1).join('\n');
      const wrapped = `<div class="fold">
        <div class="fold-hd"><button type="button" class="fold-btn" aria-expanded="true">▾</button><span class="fold-sig">${sig}</span></div>
        <div class="fold-body">${body}</div>
      </div>`;
      htmlParts.splice(r.start, r.end - r.start + 1, wrapped);
    }
    code.innerHTML = htmlParts.join('\n');
    // 绑定折叠
    code.querySelectorAll('.fold').forEach(f => {
      const btn = f.querySelector('.fold-btn');
      btn.addEventListener('click', (e) => {
        e.stopPropagation();
        const body = f.querySelector('.fold-body');
        const collapsed = body.style.display === 'none';
        body.style.display = collapsed ? '' : 'none';
        btn.textContent = collapsed ? '▾' : '▸';
        btn.setAttribute('aria-expanded', collapsed);
      });
    });
    // 默认折叠大函数 (>40 行) 提升可读性
    code.querySelectorAll('.fold').forEach(f => {
      const body = f.querySelector('.fold-body');
      if (body && body.textContent.split('\n').length > 40) {
        body.style.display = 'none';
        f.querySelector('.fold-btn').textContent = '▸';
        f.querySelector('.fold-btn').setAttribute('aria-expanded', 'false');
      }
    });
  }

  function render() {
    const list = visibleList();
    const gallery = KB.$('gallery');
    gallery.innerHTML = '';
    if (!list.length) {
      gallery.innerHTML = '<div class="empty">未找到匹配的模板</div>';
    } else if ((KB.state.query || '').trim()) {
      // 搜索模式: 按相关度平铺
      for (const t of list) gallery.appendChild(buildCard(t));
    } else {
      const parts = KB.data.parts || [{ code: 'algo', name: '算法模板' }, { code: 'solution', name: '题解/草稿' }];
      for (const p of parts) {
        const inPart = list.filter(t => t.part === p.code);
        if (!inPart.length) continue;
        const ph = document.createElement('div');
        ph.className = 'part';
        ph.innerHTML = `<span class="code">${KB.esc(p.code)}</span>${KB.esc(p.name)}<span class="line"></span>`;
        gallery.appendChild(ph);
        for (const cat of ['数据结构', '图论', '字符串', '数学', '其他']) {
          const inCat = inPart.filter(t => t.category === cat);
          if (!inCat.length) continue;
          const ch = document.createElement('div');
          ch.className = 'cat';
          ch.textContent = `${cat} · ${inCat.length}`;
          gallery.appendChild(ch);
          for (const t of inCat) gallery.appendChild(buildCard(t));
        }
      }
    }
    const crumb = KB.$('crumb'), countEl = KB.$('count');
    const partsN = [];
    if (KB.state.part) partsN.push((KB.data.parts || []).find(p => p.code === KB.state.part)?.name || KB.state.part);
    if (KB.state.cat) partsN.push(KB.state.cat);
    if (KB.state.tags.size) partsN.push('标签: ' + [...KB.state.tags].join(' / '));
    if (KB.state.query.trim()) partsN.push(`“${KB.state.query.trim()}”`);
    crumb.textContent = partsN.length ? partsN.join(' · ') : '全部模板';
    countEl.textContent = `${list.length}/${KB.templates.length}`;
  }

  function refresh() { render(); }
  function refreshNav() { buildNav(); }

  function goTo(id) {
    // 记录最近查看
    KB.store.pushLimit('recentView', id, 10);
    let card = document.getElementById('card-' + id);
    if (!card) {
      KB.state.part = null; KB.state.cat = null; KB.state.tags.clear();
      KB.$('search').value = '';
      refresh(); buildNav();
      card = document.getElementById('card-' + id);
    }
    if (!card) return;
    setOpen(card, true);
    card.scrollIntoView({ behavior: 'smooth', block: 'center' });
    card.animate([{ boxShadow: '0 0 0 2px var(--color-accent)' }, { boxShadow: '0 0 0 0 transparent' }], { duration: 900, easing: 'ease-out' });
    location.hash = 't:' + encodeURIComponent(id);
  }

  function toggle(card) { setOpen(card, !card.classList.contains('open')); }

  // ---------- 对比模式 ----------
  function openCompare() {
    const ids = compareIds.slice();
    const panel = KB.$('cmpPanel');
    panel.hidden = false;
    panel.innerHTML = '';
    const head = document.createElement('div');
    head.className = 'cmp-head';
    head.innerHTML = `<h2>模板对比</h2><button class="cmp-export" id="cmpExport">导出为 .cpp</button><button class="icon-btn cmp-close" id="cmpClose">关闭</button>`;
    panel.appendChild(head);
    const grid = document.createElement('div');
    grid.className = 'cmp-grid';
    ids.forEach(id => {
      const t = KB.getTemplate(id);
      if (!t) return;
      const c = KB.catMeta(t.category);
      const col = document.createElement('div');
      col.className = 'cmp-col';
      col.innerHTML = `
        <div class="cmp-meta">
          <span class="tag ${c.cls}" style="margin-bottom:6px;display:inline-block">${c.tag}</span>
          <h3>${KB.esc(t.title)}</h3>
          <div class="row"><b>复杂度</b> ${KB.esc(t.complexity.raw || t.complexity.query || '—')}</div>
          <div class="row"><b>用途</b> ${KB.esc((t.useCases || []).join('；') || t.description)}</div>
          <div class="row"><b>标签</b> ${KB.esc((t.tags || []).join('、'))}</div>
          <button class="cmp-remove" data-rm="${KB.esc(id)}">从对比中移除</button>
        </div>
        <pre><code>${KB.esc(t.code)}</code></pre>`;
      grid.appendChild(col);
    });
    panel.appendChild(grid);
    head.querySelector('#cmpClose').onclick = () => { panel.hidden = true; };
    head.querySelector('#cmpExport').onclick = () => exportTemplates(ids.map(id => KB.getTemplate(id)).filter(Boolean));
    panel.querySelectorAll('[data-rm]').forEach(btn => btn.onclick = () => {
      const i = compareIds.indexOf(btn.dataset.rm);
      if (i >= 0) compareIds.splice(i, 1);
      updateCmpBtn();
      openCompare();
    });
    // 代码高亮
    panel.querySelectorAll('pre code').forEach(el => { if (typeof HL !== 'undefined') HL.highlight(el); });
  }

  // ---------- 导出 ----------
  function exportTemplates(templates) {
    const sep = '// ' + '='.repeat(60) + '\n';
    const header = '// ACM 模板打包导出 · ' + new Date().toISOString().slice(0, 10) + '\n// 共 ' + templates.length + ' 个模板\n\n';
    const body = templates.map(t =>
      sep + '// ' + t.filePath + '\n' + sep + '\n' + t.code).join('\n\n');
    const blob = new Blob([header + body], { type: 'text/plain;charset=utf-8' });
    const a = document.createElement('a');
    a.href = URL.createObjectURL(blob);
    a.download = 'ACM_templates_' + templates.length + '.cpp';
    a.click();
    URL.revokeObjectURL(a.href);
  }

  function toggleFavView(v) { favView = v; refresh(); buildNav(); }

  function copyCode(card, btn) {
    const id = card.dataset.id;
    const t = KB.getTemplate(id);
    if (!t) return;
    navigator.clipboard.writeText(t.code).then(() => {
      btn.textContent = '已复制'; btn.classList.add('ok');
      setTimeout(() => { btn.textContent = '复制'; btn.classList.remove('ok'); }, 1200);
    }).catch(() => {
      btn.textContent = '失败';
      setTimeout(() => { btn.textContent = '复制'; }, 1200);
    });
  }

  window.Browser = { init, refresh, refreshNav, goTo, toggle, visibleList, render, buildCard, setOpen, toggleFavView, exportTemplates, toggleFav };
})();
