/* ============ 模板浏览模块 ============ */
(function () {
  'use strict';

  let KB;

  function init(kb) {
    KB = kb;
    const s = KB.$('search');
    s.addEventListener('input', () => { KB.state.query = s.value; refresh(); buildNav(); });
    s.addEventListener('keydown', (e) => { if (e.key === 'Enter' && e.target.value.trim()) { e.preventDefault(); } });

    KB.$('tagClear').onclick = () => { KB.state.tags.clear(); refresh(); buildNav(); };
    KB.$('expandAll').onclick = () => document.querySelectorAll('.card').forEach(c => setOpen(c, true));
    KB.$('collapseAll').onclick = () => document.querySelectorAll('.card').forEach(c => setOpen(c, false));

    KB.$('nav').addEventListener('click', (e) => {
      const el = e.target.closest('[data-act]');
      if (!el) return;
      const act = el.dataset.act;
      if (act === 'all') { KB.state.part = null; KB.state.cat = null; }
      else if (act === 'part') {
        KB.state.part = KB.state.part === el.dataset.part && !KB.state.cat ? null : el.dataset.part;
        KB.state.cat = null;
      } else if (act === 'cat') {
        const part = el.dataset.part, cat = el.dataset.cat;
        if (KB.state.part === part && KB.state.cat === cat) KB.state.cat = null;
        else { KB.state.part = part; KB.state.cat = cat; }
      }
      refresh(); buildNav();
    });

    KB.$('gallery').addEventListener('click', (e) => {
      const actEl = e.target.closest('[data-act]');
      if (!actEl) return;
      const card = actEl.closest('.card');
      const act = actEl.dataset.act;
      if (act === 'toggle') setOpen(card, !card.classList.contains('open'));
      else if (act === 'tag') {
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

    refresh();
    buildNav();
  }

  function visibleList() {
    const q = (KB.state.query || '').trim().toLowerCase();
    const tagSet = KB.state.tags;
    let list = KB.templates.filter(t => {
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
    const bits = [];
    bits.push(`<div class="nav-item all${!KB.state.part && !KB.state.cat ? ' on' : ''}" data-act="all"><span>全部</span></div>`);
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
    const badge = t.status !== 'completed' ? `<span class="badge">${KB.statusLabel(t.status)}</span>` : '';
    el.innerHTML =
      `<div class="head" data-act="toggle">
        <span class="tag ${c.cls}">${c.tag}</span>
        <span class="title">${KB.esc(t.title)}${badge}</span>
        <span class="toggle">▾</span>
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
    card.animate([{ boxShadow: '0 0 0 2px var(--accent)' }, { boxShadow: '0 0 0 0 transparent' }], { duration: 900, easing: 'ease-out' });
    location.hash = 't:' + encodeURIComponent(id);
  }

  function toggle(card) { setOpen(card, !card.classList.contains('open')); }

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

  window.Browser = { init, refresh, refreshNav, goTo, toggle, visibleList, render, buildCard, setOpen };
})();
