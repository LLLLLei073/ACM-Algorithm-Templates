/* ============ 命令面板 (Ctrl+P) ============ */
(function () {
  'use strict';

  let KB;
  let items = [];
  let sel = -1;

  function init(kb) {
    KB = kb;
    const overlay = KB.$('palOverlay');
    const input = KB.$('palInput');
    const list = KB.$('palList');

    overlay.addEventListener('click', (e) => { if (e.target === overlay) close(); });
    input.addEventListener('input', () => { sel = -1; render(input.value); });
    input.addEventListener('keydown', (e) => {
      if (e.key === 'Escape') { close(); return; }
      if (e.key === 'ArrowDown') { e.preventDefault(); sel = (sel + 1) % items.length; paint(); }
      else if (e.key === 'ArrowUp') { e.preventDefault(); sel = (sel - 1 + items.length) % items.length; paint(); }
      else if (e.key === 'Enter') { e.preventDefault(); if (items[sel]) run(items[sel]); }
    });
    list.addEventListener('click', (e) => {
      const el = e.target.closest('.pal-item');
      if (!el) return;
      const idx = +el.dataset.idx;
      run(items[idx]);
    });
  }

  function buildItems(q) {
    q = (q || '').trim().toLowerCase();
    const base = [
      { k: 'nav', d: '模板浏览', run: () => { KB.switchTab('browser'); close(); } },
      { k: 'nav', d: 'AI 问答', run: () => { KB.switchTab('qa'); close(); } },
      { k: 'nav', d: '知识图谱', run: () => { KB.switchTab('graph'); close(); } },
      { k: 'nav', d: 'Wiki 文档', run: () => { KB.switchTab('wiki'); close(); } },
      { k: 'act', d: '切换主题（深浅色）', run: () => { KB.toggleTheme(); close(); } },
      { k: 'act', d: '查看收藏夹', run: () => { KB.switchTab('browser'); if (typeof Browser !== 'undefined') Browser.toggleFavView(true); close(); } },
    ];
    if (q) {
      // 模板搜索
      const results = typeof SearchIndex !== 'undefined' ? SearchIndex.search(q).slice(0, 8) : [];
      const tplItems = results.map(t => ({
        k: 'tpl',
        d: t.title,
        run: () => { KB.switchTab('browser'); setTimeout(() => Browser.goTo(t.id), 200); close(); },
      }));
      const cmds = base.filter(b => b.d.toLowerCase().includes(q));
      return [...cmds, ...tplItems];
    }
    return base;
  }

  function render(q) {
    items = buildItems(q);
    const list = KB.$('palList');
    if (!items.length) {
      list.innerHTML = '<div class="pal-empty">无匹配命令或模板</div>';
      return;
    }
    list.innerHTML = items.map((it, i) =>
      `<div class="pal-item" data-idx="${i}"><span class="k">${KB.esc(it.k)}</span><span class="d">${KB.esc(it.d)}</span></div>`).join('');
    sel = 0;
    paint();
  }

  function paint() {
    const list = KB.$('palList');
    [...list.querySelectorAll('.pal-item')].forEach((el, i) => {
      el.classList.toggle('sel', i === sel);
      if (i === sel) el.scrollIntoView({ block: 'nearest' });
    });
  }

  function run(it) { if (it && it.run) it.run(); }

  function open() {
    KB.$('palOverlay').hidden = false;
    const input = KB.$('palInput');
    input.value = '';
    input.focus();
    render('');
  }

  function close() {
    KB.$('palOverlay').hidden = true;
    KB.$('palInput').blur();
  }

  window.PalCmd = { init, open, close };
})();
