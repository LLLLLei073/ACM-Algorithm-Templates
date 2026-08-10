/* ============ KB 核心: 数据加载 / 状态 / 事件总线 / 工具 ============ */
(function () {
  'use strict';

  const $ = (id) => document.getElementById(id);

  const KB = {
    data: null,
    state: {
      tab: 'browser',
      query: '',
      part: null,
      cat: null,
      tags: new Set(),
      qa: { q: '' },
    },
    ollama: { ready: false, models: [] },
    _events: {},
    $,

    // ---------- 本地持久化存储 ----------
    store: {
      get(key, def) {
        try {
          const v = localStorage.getItem('kb.' + key);
          return v === null ? def : JSON.parse(v);
        } catch (e) { return def; }
      },
      set(key, val) {
        try { localStorage.setItem('kb.' + key, JSON.stringify(val)); } catch (e) { /* ignore */ }
      },
      // LRU 数组辅助: 加入并去重, 超过上限淘汰最旧
      pushLimit(key, item, limit) {
        const arr = this.get(key, []);
        const i = arr.indexOf(item);
        if (i >= 0) arr.splice(i, 1);
        arr.unshift(item);
        if (arr.length > limit) arr.length = limit;
        this.set(key, arr);
      },
    },

    async init() {
      // 0. 应用主题偏好
      this.applyTheme(this.store.get('theme', 'dark'));

      // 1. 加载数据 (优先用 JS 全局变量，绕过 file:// CORS)
      if (window.__KB_DATA__) {
        this.data = window.__KB_DATA__;
      } else {
        this.data = await this._fetchJson('kb-data.json');
      }
      if (!this.data || !this.data.templates) {
        document.querySelector('.content').innerHTML =
          '<div class="empty">数据加载失败：未找到 kb-data.json，请先运行 <code>python build/build-kb.py</code></div>';
        return;
      }
      this.templates = this.data.templates;
      this._byId = new Map(this.templates.map(t => [t.id, t]));

      // 构建时间
      const ba = $('builtAt');
      if (ba) ba.textContent = this.data.builtAt ? '构建于 ' + this.data.builtAt.slice(0, 10) : '知识库';

      // 2. 构建搜索索引
      if (typeof SearchIndex !== 'undefined') {
        SearchIndex.build(this.templates);
      }

      // 3. 检查 Ollama
      this.checkOllama();

      // 4. 初始化各模块
      if (typeof Browser !== 'undefined') Browser.init(this);
      if (typeof Graph !== 'undefined') Graph.init(this);
      if (typeof Wiki !== 'undefined') Wiki.init(this);
      if (typeof QA !== 'undefined') QA.init(this);
      if (typeof PalCmd !== 'undefined') PalCmd.init(this);

      // 5. 绑定标签页
      this._bindTabs();

      // 6. 快捷键
      this._bindKeys();

      // 7. URL hash 定位
      this._handleHash();

      // 8. 主题按钮
      const tb = $('themeBtn');
      if (tb) tb.onclick = () => this.toggleTheme();

      // 9. 安装按钮
      const ib = $('installBtn');
      if (ib) ib.onclick = async () => {
        if (window.deferredPrompt) {
          window.deferredPrompt.prompt();
          await window.deferredPrompt.userChoice;
          window.deferredPrompt = null;
          ib.style.display = 'none';
        } else {
          ib.textContent = '需服务器访问';
          setTimeout(() => { ib.textContent = '↓'; }, 1500);
        }
      };

      // 10. 移动端导航抽屉
      const mn = $('mobileNavBtn');
      if (mn) mn.onclick = () => {
        const open = document.body.classList.toggle('nav-open');
        mn.textContent = open ? '✕' : '☰';
      };
      document.addEventListener('click', (e) => {
        if (window.innerWidth <= 640 && document.body.classList.contains('nav-open') &&
            !e.target.closest('.sidebar, .qa-side, .graph-side, .wiki-nav, #mobileNavBtn')) {
          document.body.classList.remove('nav-open');
          if (mn) mn.textContent = '☰';
        }
      });

      this.emit('ready', this.data);
    },

    _fetchJson(path) {
      return new Promise((resolve) => {
        const xhr = new XMLHttpRequest();
        xhr.open('GET', path, true);
        xhr.onload = () => {
          try { resolve(JSON.parse(xhr.responseText)); }
          catch (e) { resolve(null); }
        };
        xhr.onerror = () => resolve(null);
        xhr.send();
      });
    },

    getTemplate(id) { return this._byId.get(id) || null; },
    get templatesList() { return this.templates; },

    checkOllama() {
      const el = $('ollamaStatus'), tx = $('ollamaText');
      // 尝试通过本机服务获取 token/模型 (兼容部分本地代理)
      fetch('http://127.0.0.1:11434/api/tags', { mode: 'cors' })
        .then(r => { if (!r.ok) throw 0; return r.json(); })
        .then(j => {
          this.ollama.ready = true;
          this.ollama.models = (j.models || []).map(m => m.name);
          el.className = 'ollama-status ok';
          tx.textContent = this.ollama.models.length ? 'Ollama: ' + this.ollama.models.slice(0, 2).join(', ') : 'Ollama 已连接';
          this.emit('ollama', this.ollama);
        })
        .catch(() => {
          this.ollama.ready = false;
          el.className = 'ollama-status err';
          tx.textContent = 'Ollama 未连接';
          this.emit('ollama', this.ollama);
        });
    },

    _bindTabs() {
      document.getElementById('tabs').addEventListener('click', (e) => {
        const btn = e.target.closest('.tab');
        if (!btn) return;
        this.switchTab(btn.dataset.tab);
      });
    },

    switchTab(name) {
      this.state.tab = name;
      document.querySelectorAll('.tab').forEach(b => b.classList.toggle('on', b.dataset.tab === name));
      document.querySelectorAll('.tab-panel').forEach(p => p.classList.toggle('active', p.id === 'panel-' + name));
      // 切到图谱时若未初始化则渲染
      if (name === 'graph' && typeof Graph !== 'undefined') Graph.show();
      if (name === 'wiki' && typeof Wiki !== 'undefined') Wiki.show();
      if (name === 'qa' && typeof QA !== 'undefined') QA.focus();
      if (name === 'browser' && typeof Browser !== 'undefined') Browser.refreshNav();
      this.emit('tab', name);
    },

    _bindKeys() {
      document.addEventListener('keydown', (e) => {
        const tgt = e.target;
        const isEl = tgt && typeof tgt.matches === 'function';
        const typing = isEl && tgt.matches('input, textarea');
        const inQA = this.state.tab === 'qa' && isEl && tgt.id === 'qaText';
        if (e.key === '/' && !typing && !inQA) { e.preventDefault(); const s = $('search'); if (s) { s.focus(); s.select(); } }
        if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'k' && !inQA) { e.preventDefault(); const s = $('search'); if (s) { s.focus(); s.select(); } }
        if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'p') { e.preventDefault(); if (typeof PalCmd !== 'undefined') PalCmd.open(); }
        if (this.state.tab !== 'browser' || typing) return;
        const list = [...document.querySelectorAll('.card')];
        if (!list.length) return;
        let idx = list.findIndex(c => c.classList.contains('focus'));
        if (e.key === 'j') { idx = idx < 0 ? 0 : (idx + 1) % list.length; this._focus(list[idx]); }
        else if (e.key === 'k') { idx = idx < 0 ? 0 : (idx - 1 + list.length) % list.length; this._focus(list[idx]); }
        else if (e.key === 'Enter' && idx >= 0) Browser.toggle(list[idx]);
        else if (e.key === 'Escape') {
          document.getElementById('search').value = '';
          this.state.query = ''; this.state.part = null; this.state.cat = null; this.state.tags.clear();
          if (typeof Browser !== 'undefined') Browser.refresh();
        }
      });
    },

    _focus(card) {
      document.querySelectorAll('.card').forEach(c => c.classList.remove('focus'));
      card.classList.add('focus');
      card.scrollIntoView({ block: 'nearest', behavior: 'smooth' });
    },

    _handleHash() {
      const h = decodeURIComponent(location.hash.slice(1) || '');
      if (h && h.startsWith('t:')) {
        const id = h.slice(2);
        this.switchTab('browser');
        setTimeout(() => { if (typeof Browser !== 'undefined') Browser.goTo(id); }, 300);
      } else if (h === 'qa') {
        this.switchTab('qa');
      } else if (h === 'graph') {
        this.switchTab('graph');
      }
    },

    // ---------- 工具 ----------
    esc(s) {
      return String(s == null ? '' : s)
        .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;')
        .replace(/"/g, '&quot;').replace(/'/g, '&#39;');
    },

    on(evt, fn) { (this._events[evt] = this._events[evt] || []).push(fn); },
    emit(evt, data) { (this._events[evt] || []).forEach(fn => fn(data)); },

    catMeta(cat) {
      const meta = {
        '数据结构': { cls: 'tag-ds', color: '#fb7185', tag: 'DS' },
        '图论': { cls: 'tag-graph', color: '#7dd3fc', tag: 'Graph' },
        '字符串': { cls: 'tag-str', color: '#fdba74', tag: 'Str' },
        '数学': { cls: 'tag-math', color: '#86efac', tag: 'Math' },
        '其他': { cls: 'tag-other', color: '#c4b5fd', tag: 'Other' },
      };
      return meta[cat] || { cls: 'tag-other', color: '#c4b5fd', tag: '?' };
    },

    statusLabel(s) {
      return { completed: '✓', partial: '◐', draft: '✗' }[s] || '?';
    },

    // ---------- 主题 ----------
    applyTheme(theme) {
      document.documentElement.dataset.theme = theme;
      const btn = $('themeBtn');
      if (btn) btn.textContent = theme === 'light' ? '☀️' : '🌙';
    },
    toggleTheme() {
      const cur = this.store.get('theme', 'dark');
      const next = cur === 'light' ? 'dark' : 'light';
      this.store.set('theme', next);
      this.applyTheme(next);
      // 图谱颜色基于分类色, 浅色主题下重新渲染
      if (this.state.tab === 'graph' && typeof Graph !== 'undefined') Graph.show();
    },
  };

  window.KB = KB;
})();
