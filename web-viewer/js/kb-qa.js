/* ============ AI 智能问答 (RAG) ============ */
(function () {
  'use strict';

  let KB;
  const OLLAMA_URL = 'http://127.0.0.1:11434';
  // 模型自动选择: 优先专用嵌入模型，否则回退聊天模型
  const PREFER_CHAT = ['qwen2.5:7b', 'qwen2.5:14b', 'qwen3', 'qwen2', 'llama3', 'deepseek'];
  const PREFER_EMBED = ['bge-m3', 'nomic-embed-text', 'qwen', 'llama3'];
  let CHAT_MODEL = 'qwen2.5:7b';
  let EMBED_MODEL = 'bge-m3';
  let chatHistory = [];               // 多轮对话上下文 [{role, content}]
  const MAX_HISTORY = 6;              // 保留最近 N 轮

  const SYSTEM_PROMPT = `你是一个 ACM/ICPC 算法竞赛助手，精通 C++ 竞赛编程。
你的知识来源是用户提供的算法模板库（C++ 代码 + 中文注释 + 元数据）。

回答规则:
1. 优先使用提供的模板内容回答，不要编造模板库中不存在的算法。
2. 回答结构建议: 算法名称 → 核心思路 → 复杂度 → 适用场景 → 注意事项。
3. 需要代码时，从提供的模板中摘取关键片段，不要完整粘贴大段代码。
4. 如果问题适合多个算法，请对比并说明各自的适用场景。
5. 全程用中文回答，复杂度用数学符号 (如 O(n log n))。
6. 回答末尾列出你参考的模板，格式: [模板名1]、[模板名2]。`;

  // ---- 滚动跟随控制 ----
  let stickToBottom = true;            // 是否自动跟随底部 (用户上滑后置 false)
  let programmaticScroll = false;       // 标记程序化滚动 (用于区分用户滚动)
  let lastUserScrollTop = null;         // 用户上次滚动位置 (检测滚动方向)
  const SCROLL_THRESHOLD = 90;          // 距底部多少像素内视为"在底部" (仅用于向下滚动恢复跟随)

  function init(kb) {
    KB = kb;
    KB.$('qaSend').onclick = () => send();
    KB.$('qaText').addEventListener('keydown', (e) => {
      if ((e.ctrlKey || e.metaKey) && e.key === 'Enter') { e.preventDefault(); send(); }
    });
    KB.$('qaSuggest').addEventListener('click', (e) => {
      const c = e.target.closest('.qchip');
      if (!c) return;
      KB.$('qaText').value = c.textContent.trim();
      send();
    });
    KB.$('qaSearch').addEventListener('input', (e) => {
      // 在库内做关键词检索并直接展示结果
      if (!e.target.value.trim()) return;
      const list = SearchIndex.search(e.target.value.trim()).slice(0, 8);
      appendBotMessage('关键词检索结果：', null);
      const srcs = [];
      list.forEach(t => srcs.push({ id: t.id, title: t.title }));
      addSourcesToLast(srcs);
    });
    KB.on('ollama', (o) => {
      selectModels(o.models || []);
      updateStatus();
      populateModelSelect();
    });

    // 模型选择
    const modelSel = KB.$('qaModel');
    modelSel.addEventListener('change', () => {
      CHAT_MODEL = modelSel.value || (KB.ollama.models || [])[0] || 'qwen2.5:7b';
      KB.store.set('qaModel', modelSel.value);
      updateStatus();
    });
    // 清空上下文
    KB.$('qaClearCtx').onclick = () => {
      chatHistory = [];
      const note = KB.$('qaNote');
      note.innerHTML = '对话上下文已清空';
      setTimeout(updateStatus, 1500);
    };

    // 滚动监听: 用户上滑 → 立即脱离跟随; 下滑到底 → 恢复跟随
    const thread = KB.$('qaThread');
    thread.addEventListener('scroll', onThreadScroll);

    // wheel 即时捕获向上滚动意图 (比 scroll 事件更早触发)
    thread.addEventListener('wheel', (e) => {
      if (e.deltaY < 0) {
        stickToBottom = false;
        updateJumpBtn();
      }
    }, { passive: true });

    // 回到最新按钮
    KB.$('qaJump').addEventListener('click', () => {
      stickToBottom = true;
      updateJumpBtn();
      scrollBottom(true);
    });
  }

  function onThreadScroll() {
    if (programmaticScroll) return; // 程序化滚动不改变状态
    const thread = KB.$('qaThread');
    const st = thread.scrollTop;
    if (lastUserScrollTop !== null && st < lastUserScrollTop - 1) {
      // 用户向上滚动 → 立即脱离跟随 (即使只滚 1px)
      stickToBottom = false;
    } else if (isNearBottom()) {
      // 用户向下滚动到达底部 → 恢复跟随
      stickToBottom = true;
    }
    lastUserScrollTop = st;
    updateJumpBtn();
  }

  function isNearBottom() {
    const thread = KB.$('qaThread');
    return thread.scrollHeight - thread.scrollTop - thread.clientHeight < SCROLL_THRESHOLD;
  }

  function updateJumpBtn() {
    const btn = KB.$('qaJump');
    if (btn) btn.classList.toggle('show', !stickToBottom);
  }

  function selectModels(models) {
    if (!models || !models.length) return;
    const saved = KB.store.get('qaModel', '');
    // 选择聊天模型
    const chatPick = models.find(m => PREFER_CHAT.some(p => m.includes(p)))
      || models.find(m => /qwen|llama|deepseek|gemma|mistral/.test(m))
      || models[0];
    CHAT_MODEL = saved && models.includes(saved) ? saved : (chatPick || models[0]);
    // 选择嵌入模型
    const embedPick = models.find(m => PREFER_EMBED.some(p => m.includes(p) && !/chat|instruct|vision/.test(m)))
      || models.find(m => /embed|bge|text-embedding/.test(m))
      || chatPick;
    EMBED_MODEL = embedPick || CHAT_MODEL;
  }

  function populateModelSelect() {
    const sel = KB.$('qaModel');
    const models = KB.ollama.models || [];
    const saved = KB.store.get('qaModel', '');
    sel.innerHTML = '<option value="">自动选择</option>' +
      models.map(m => `<option value="${KB.esc(m)}">${KB.esc(m)}</option>`).join('');
    sel.value = models.includes(saved) ? saved : '';
  }

  function focus() { KB.$('qaText').focus(); }

  function updateStatus() {
    // 顶栏状态由 kb-core 更新，这里只需控制备注
    const note = KB.$('qaNote');
    if (KB.ollama.ready) {
      note.innerHTML = 'Ollama 已连接 · 回答模型 <code>' + KB.esc(CHAT_MODEL) + '</code> · 检索模型 <code>' + KB.esc(EMBED_MODEL) + '</code> · 语义检索 (RAG)';
    } else {
      note.innerHTML = 'AI 回答未连接。步骤: ① <code>ollama serve</code> ② <code>ollama pull qwen2.5:7b</code> ③ 设置环境变量 <code>OLLAMA_ORIGINS=*</code> 后重启 Ollama（file:// 页面访问需要）。未连接时自动使用本地关键词/语义检索。';
    }
  }

  async function send() {
    const input = KB.$('qaText');
    const q = input.value.trim();
    if (!q) return;
    input.value = '';
    // 发送新问题: 仅当用户在底部时跟随; 若在阅读历史则保留位置, 显示"最新"按钮
    const wasNearBottom = isNearBottom();
    stickToBottom = wasNearBottom;
    updateJumpBtn();
    appendUserMessage(q);

    const bot = appendBotMessage('思考中…', null);

    // 1. 检索
    let retrieved = [];
    // a) 尝试 Ollama bge-m3 语义检索 (若存在预计算嵌入 + 嵌入模型可用)
    if (KB.ollama.ready && SearchIndex.hasEmbeddings()) {
      try { retrieved = await retrieveByEmbedding(q); } catch (e) { retrieved = []; }
    }
    // b) 本地 n-gram 语义检索 (零依赖，始终可用)
    if (!retrieved.length) {
      retrieved = SearchIndex.vectorSearch(SearchIndex.ngramQueryVector(q), 6);
    }
    // c) 关键词全文检索补充
    if (!retrieved.length) {
      retrieved = SearchIndex.search(q).slice(0, 6);
    }

    const sources = retrieved.map(t => ({ id: t.id, title: t.title }));

    if (!KB.ollama.ready) {
      // 降级: 直接展示检索结果
      setBotText(bot, '当前 Ollama 未连接，无法生成智能回答。以下是检索到的相关模板（点击可查看代码）：');
      addSourcesToLast(sources);
      return;
    }

    // 2. 组装上下文 + 调用 LLM
    try {
      const context = buildContext(retrieved.slice(0, 4));
      const answer = await chat(q, context, bot);
      chatHistory.push({ role: 'user', content: q });
      chatHistory.push({ role: 'assistant', content: answer });
      if (chatHistory.length > MAX_HISTORY) chatHistory.splice(0, chatHistory.length - MAX_HISTORY);
      setBotText(bot, answer, false);
      addSourcesToLast(sources);
    } catch (e) {
      setBotText(bot, '回答失败：' + (e.message || e), false);
      addSourcesToLast(sources);
    }
  }

  async function retrieveByEmbedding(q) {
    if (!SearchIndex.hasEmbeddings()) return [];
    const resp = await fetch(OLLAMA_URL + '/api/embed', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ model: EMBED_MODEL, input: q }),
    });
    if (!resp.ok) return [];
    const j = await resp.json();
    const vec = (j.embeddings || [])[0];
    if (!vec) return [];
    return SearchIndex.vectorSearch(vec, 6);
  }

  function buildContext(ts) {
    let ctx = '以下是相关的算法模板，请基于它们回答用户的问题:\n\n';
    ts.forEach((t, i) => {
      ctx += `--- 模板 ${i + 1}: ${t.title} ---\n`;
      ctx += `分类: ${t.category}\n`;
      ctx += `描述: ${t.description}\n`;
      ctx += `复杂度: ${t.complexity.raw || t.complexity.query || '—'}\n`;
      ctx += `用途: ${(t.useCases || []).join('; ') || '—'}\n`;
      if (t.prerequisites && t.prerequisites.length) ctx += `前提: ${t.prerequisites.slice(0, 3).join('; ')}\n`;
      ctx += `关键代码:\n${extractKeyCode(t.code, 1600)}\n\n`;
    });
    return ctx;
  }

  function extractKeyCode(code, maxLen) {
    if (!code) return '';
    let out = code;
    if (out.length > maxLen) out = out.slice(0, maxLen) + '\n// ... (截断)';
    return out;
  }

  async function chat(q, context, botEl) {
    // 组装多轮上下文: 最近 N 轮历史 + 当前检索上下文
    const historyMsgs = chatHistory.map(h => ({ role: h.role, content: h.content }));
    const messages = [
      { role: 'system', content: SYSTEM_PROMPT },
      ...historyMsgs.slice(-MAX_HISTORY),
      { role: 'user', content: context + '\n\n用户问题: ' + q },
    ];
    const resp = await fetch(OLLAMA_URL + '/api/chat', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({
        model: CHAT_MODEL,
        stream: true,
        think: false,
        messages,
      }),
    });
    if (!resp.ok) {
      const t = await resp.text().catch(() => '');
      throw new Error(`Ollama 返回 ${resp.status}: ${t.slice(0, 120)}`);
    }
    const reader = resp.body.getReader();
    const decoder = new TextDecoder();
    let text = '';
    setBotText(botEl, '', true);
    while (true) {
      const { done, value } = await reader.read();
      if (done) break;
      const chunk = decoder.decode(value, { stream: true });
      const lines = chunk.split('\n').filter(l => l.trim());
      for (const line of lines) {
        try {
          const j = JSON.parse(line);
          if (j.message && j.message.content) {
            text += j.message.content;
            setBotText(botEl, text, true);
          }
        } catch (e) { /* partial line */ }
      }
    }
    return text;
  }

  // ---------- UI 辅助 ----------
  function appendUserMessage(text) {
    const inner = KB.$('qaInner');
    const div = document.createElement('div');
    div.className = 'msg user';
    div.innerHTML = `<div class="avatar">你</div><div class="bubble">${KB.esc(text)}</div>`;
    inner.appendChild(div);
    scrollBottom();
    return div;
  }

  function appendBotMessage(text, sources) {
    const inner = KB.$('qaInner');
    const div = document.createElement('div');
    div.className = 'msg bot';
    div.innerHTML = `<div class="avatar">Λ</div><div class="bubble">${KB.esc(text)}<button type="button" class="qa-copy-ans" title="复制回答">⧉</button></div>`;
    div.querySelector('.qa-copy-ans').addEventListener('click', (e) => {
      e.stopPropagation();
      const md = div._markdown || div.querySelector('.bubble').textContent;
      copyText(md, e.currentTarget);
    });
    inner.appendChild(div);
    scrollBottom();
    return div;
  }

  function setBotText(botEl, text, streaming) {
    const bubble = botEl.querySelector('.bubble');
    botEl._markdown = text;
    bubble.innerHTML = renderMarkdown(text);
    // 复制按钮
    if (!bubble.querySelector('.qa-copy-ans')) {
      const cb = document.createElement('button');
      cb.type = 'button';
      cb.className = 'qa-copy-ans';
      cb.title = '复制回答';
      cb.textContent = '⧉';
      cb.addEventListener('click', (e) => {
        e.stopPropagation();
        copyText(botEl._markdown || bubble.textContent, cb);
      });
      bubble.appendChild(cb);
    }
    if (streaming) {
      const cur = document.createElement('span');
      cur.className = 'qa-cursor';
      cur.textContent = '▌';
      bubble.appendChild(cur);
    } else {
      // 回答完成后对代码块语法高亮
      bubble.querySelectorAll('pre code').forEach(el => { if (typeof HL !== 'undefined') HL.highlight(el); });
    }
    scrollBottom();
  }

  function copyText(text, btn) {
    navigator.clipboard.writeText(text).then(() => {
      btn.textContent = '✓';
      btn.classList.add('ok');
      setTimeout(() => { btn.textContent = '⧉'; btn.classList.remove('ok'); }, 1200);
    }).catch(() => {
      btn.textContent = '!';
      setTimeout(() => { btn.textContent = '⧉'; }, 1200);
    });
  }

  function renderMarkdown(text) {
    if (typeof marked === 'undefined' || !marked.parse) {
      return formatTextBasic(text);
    }
    try {
      // 1. 先提取代码块和行内代码 (保护 $ 不被当作数学公式)
      const codeBlocks = [];
      let processed = text.replace(/```[\s\S]*?```/g, (m) => {
        codeBlocks.push(m);
        return `\x00CB${codeBlocks.length - 1}\x00`;
      });
      processed = processed.replace(/`[^`]+`/g, (m) => {
        codeBlocks.push(m);
        return `\x00CB${codeBlocks.length - 1}\x00`;
      });

      // 2. 提取数学公式，替换为占位符
      const maths = [];
      // display math: $$...$$ (可跨行)
      processed = processed.replace(/\$\$([\s\S]+?)\$\$/g, (_, m) => {
        maths.push({ display: true, tex: m });
        return `\x00MATH${maths.length - 1}\x00`;
      });
      // \[...\] display math
      processed = processed.replace(/\\\[([\s\S]+?)\\\]/g, (_, m) => {
        maths.push({ display: true, tex: m });
        return `\x00MATH${maths.length - 1}\x00`;
      });
      // inline math: $...$ (不跨行，至少1字符，排除 \$)
      processed = processed.replace(/(?<!\\)\$([^\n$]+?)\$/g, (_, m) => {
        maths.push({ display: false, tex: m });
        return `\x00MATH${maths.length - 1}\x00`;
      });
      // \(...\) inline math
      processed = processed.replace(/\\\(([^)]+?)\\\)/g, (_, m) => {
        maths.push({ display: false, tex: m });
        return `\x00MATH${maths.length - 1}\x00`;
      });

      // 3. 恢复代码块 (让 marked 处理代码块)
      processed = processed.replace(/\x00CB(\d+)\x00/g, (_, i) => codeBlocks[parseInt(i)] || '');

      // 4. marked 渲染 Markdown
      let html = marked.parse(processed, { breaks: true, gfm: true });

      // 5. 替换数学占位符为 KaTeX 渲染结果
      if (typeof katex !== 'undefined') {
        html = html.replace(/\x00MATH(\d+)\x00/g, (_, i) => {
          const m = maths[parseInt(i)];
          if (!m) return '';
          try {
            return katex.renderToString(m.tex, {
              displayMode: m.display,
              throwOnError: false,
              output: 'html',
            });
          } catch (e) {
            return '$' + m.tex + (m.display ? '$' : '');
          }
        });
      }
      // 清理未匹配的占位符 (流式输出中公式未闭合)
      html = html.replace(/\x00MATH\d+\x00/g, '');
      return html;
    } catch (e) {
      return formatTextBasic(text);
    }
  }

  function formatTextBasic(text) {
    let t = KB.esc(text);
    t = t.replace(/```(?:cpp|c\+\+|c)?\n([\s\S]*?)```/g, (_m, code) =>
      `<pre><code>${KB.esc(code)}</code></pre>`);
    t = t.replace(/`([^`]+)`/g, '<code>$1</code>');
    t = t.replace(/\*\*(.+?)\*\*/g, '<b>$1</b>');
    t = t.replace(/\n/g, '<br>');
    return t;
  }

  function addSourcesToLast(sources) {
    const msgs = [...KB.$('qaInner').querySelectorAll('.msg.bot')];
    const last = msgs[msgs.length - 1];
    if (!last) return;
    const bubble = last.querySelector('.bubble');
    if (!bubble) return;
    const div = document.createElement('div');
    div.className = 'sources';
    div.innerHTML = sources.map(s =>
      `<span class="src" data-src="${KB.esc(s.id)}">📎 ${KB.esc(s.title)}</span>`).join('');
    bubble.appendChild(div);
    div.querySelectorAll('[data-src]').forEach(el => el.addEventListener('click', () => {
      const id = el.dataset.src;
      KB.switchTab('browser');
      setTimeout(() => Browser.goTo(id), 250);
    }));
    scrollBottom();
  }

  function scrollBottom(force) {
    const thread = KB.$('qaThread');
    if (!force && !stickToBottom) return; // 用户已上滑时不打扰
    programmaticScroll = true;
    thread.scrollTop = thread.scrollHeight;
    lastUserScrollTop = thread.scrollTop;
    requestAnimationFrame(() => { programmaticScroll = false; });
    if (force) {
      stickToBottom = true;
      updateJumpBtn();
    }
  }

  window.QA = { init, focus, send };
})();
