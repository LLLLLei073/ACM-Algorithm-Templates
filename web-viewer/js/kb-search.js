/* ============ 全文搜索 (FlexSearch) + 向量搜索 (余弦相似度) ============ */
(function () {
  'use strict';

  let templates = [];
  let index = null;
  let useFlex = typeof FlexSearch !== 'undefined';

  const STOPWORDS = new Set(['怎么', '如何', '哪些', '哪个', '什么', '请问', '介绍', '讲解', '一下', '用', '有', '能', '可以', '的', '了', '中', '求', '是', '做', '写', '实现', '基于', '需要', '模板', '算法', '问题', '一个', '一些', '这个', '那个', '这样', '什么样', '有没有', '能否']);

  const FIELD_WEIGHT = {
    title: 9,
    tags: 7,
    description: 5,
    useCases: 5,
    prerequisites: 3,
    comments: 3,
    file: 3,
  };

  function build(list) {
    templates = list;
    buildNGramVectors();
    if (!useFlex) return;
    try {
      index = new FlexSearch.Document({
        tokenize: 'full',
        resolution: 9,
        context: { depth: 2, resolution: 3 },
        document: {
          id: 'id',
          index: [
            'title', 'tags', 'description', 'useCases', 'prerequisites', 'comments', 'file',
          ],
        },
      });
      list.forEach(t => {
        index.add({
          id: t.id,
          title: t.title + ' ' + t.fullName,
          tags: (t.tags || []).join(' '),
          description: t.description,
          useCases: (t.useCases || []).join(' '),
          prerequisites: (t.prerequisites || []).join(' '),
          comments: t.comments || '',
          file: t.fileName,
        });
      });
    } catch (e) {
      useFlex = false;
    }
  }

  function scoreDoc(doc) {
    let s = 0;
    s += (FIELD_WEIGHT.title) * 2;          // 标题命中基础加成
    s += Math.min(8, (doc.tags || '').split(/\s+/).filter(Boolean).length) * 0.1;
    return s;
  }

  function search(q) {
    return searchScored(q).map(x => x.t);
  }

  function searchScored(q) {
    q = (q || '').trim();
    if (!q) return templates.map(t => ({ t, score: 0 }));
    const scored = new Map();
    const got = (id, t, s) => {
      if (!scored.has(id)) scored.set(id, { t: t || null, s: 0 });
      scored.get(id).s += s;
    };

    // 1. FlexSearch 全文检索
    if (useFlex && index) {
      try {
        const res = index.search(q, { enrich: true });
        for (const f of res) {
          const w = FIELD_WEIGHT[f.field] || 2;
          for (let i = 0; i < f.result.length; i++) {
            const r = f.result[i];
            const s = w * (1 - i / Math.max(f.result.length, 20));
            got(r.doc.id, r.doc, s);
          }
        }
      } catch (e) { /* ignore */ }
    }

    // 2. 子串匹配 (标题/标签/描述/注释)，与 FlexSearch 结果合并
    //    IDF 加权: 通用词(如"函数")权重低，特异性词(如"z函数")权重高
    const ql = q.toLowerCase();
    // 去疑问词/语气词，拆出候选词 + 中文 n-gram
    const cleaned = ql.replace(/[？?！!。，,.、：:；;\s]/g, '').trim();
    const words = new Set();
    // a) 按空格/分隔符拆词
    ql.split(/[？?！!。，,.、：:；;\s]+/).forEach(w => { if (w.length >= 2) words.add(w); });
    // b) 去掉首部疑问词后的主体
    const body = cleaned.replace(/^(怎么|如何|哪些|哪个|什么|请问|介绍|讲解|为什么|能否|有没|有没有|是|求|给|做|实现|告诉我|我们)\s*/i, '').replace(/[的了呢吗么吧]+$/, '');
    if (body.length >= 2) words.add(body);
    // c) 中文 n-gram (2-6 字符) 提取核心概念
    if (/[\u4e00-\u9fff]/.test(cleaned)) {
      const maxN = Math.min(6, cleaned.length);
      for (let n = maxN; n >= 2; n--) {
        for (let i = 0; i + n <= cleaned.length; i++) {
          words.add(cleaned.slice(i, i + n));
        }
      }
    }
    const queries = [...words].filter(w => w.length >= 2 && !STOPWORDS.has(w)).slice(0, 40);

    // 预构建每模板 hay
    const hays = templates.map(t => ((t.title || '') + ' ' + (t.fullName || '') + ' ' + (t.description || '') + ' '
      + (t.tags || []).join(' ') + ' ' + (t.comments || '').slice(0, 6000) + ' ' + t.fileName).toLowerCase());

    // 计算每个查询 n-gram 的文档频率 (idf = 稀有词权重高)
    const N = templates.length;
    const df = {};
    for (const wq of queries) {
      let c = 0;
      for (const h of hays) if (h.includes(wq)) c++;
      df[wq] = c;
    }

    templates.forEach((t, i) => {
      const hay = hays[i];
      let s = 0;
      const titleLow = (t.title || '').toLowerCase();
      for (const wq of queries) {
        if (hay.includes(wq)) {
          const idf = Math.log((N + 1) / (df[wq] + 1)) + 1;   // 稀有词权重高
          const lenBoost = Math.min(wq.length, 5) / 2;          // 长 n-gram 更具体
          const fieldBoost = titleLow.includes(wq) ? 3 : (t.tags || []).some(x => x.toLowerCase() === wq) ? 2 : 1;
          s += idf * lenBoost * fieldBoost;
        }
      }
      if (s) got(t.id, t, s);
    });

    // 合并去重
    const out = [];
    for (const [id, v] of scored) {
      out.push({ t: v.t || templates.find(x => x.id === id), score: v.s });
    }
    return out.sort((a, b) => b.score - a.score).slice(0, 40);
  }

  // ---------- 向量搜索 (余弦相似度) ----------
  function cosine(a, b) {
    let dot = 0, na = 0, nb = 0;
    for (let i = 0; i < a.length; i++) {
      dot += a[i] * b[i];
      na += a[i] * a[i];
      nb += b[i] * b[i];
    }
    return na && nb ? dot / (Math.sqrt(na) * Math.sqrt(nb)) : 0;
  }

  // ---------- 本地字符 n-gram TF-IDF 向量 (零依赖语义检索) ----------
  // 与 Python build 端 gen_embeddings.local_ngram 保持一致的哈希参数
  const NGRAM_DIM = 2048;
  const NGRAM_K = 2;       // 2-gram 词汇
  let idf = new Float64Array(NGRAM_DIM);
  let hasNGram = false;

  function ngramTokens(text) {
    const s = String(text || '').toLowerCase().replace(/[^a-z0-9\u4e00-\u9fff]/g, '');
    const tokens = new Map();
    if (s.length < 2) return tokens;
    for (let i = 0; i < s.length - 1; i++) {
      const g = s.slice(i, i + NGRAM_K);
      tokens.set(g, (tokens.get(g) || 0) + 1);
    }
    // 对汉字文本补充 3-gram 增强语义
    if (/[\u4e00-\u9fff]/.test(s)) {
      for (let i = 0; i < s.length - 2; i++) {
        const g = s.slice(i, i + 3);
        tokens.set(g, (tokens.get(g) || 0) + 1);
      }
    }
    return tokens;
  }

  function hashToBucket(gram) {
    // FNV-1a 32bit → [0, DIM)
    let h = 0x811c9dc5;
    for (let i = 0; i < gram.length; i++) {
      h ^= gram.charCodeAt(i);
      h = Math.imul(h, 0x01000193);
    }
    return (h >>> 0) % NGRAM_DIM;
  }

  function buildNGramVectors() {
    // 计算 idf
    const df = new Float64Array(NGRAM_DIM);
    const N = templates.length;
    templates.forEach(t => {
      const seen = new Set();
      for (const g of ngramTokens(embeddingText(t)).keys()) seen.add(hashToBucket(g));
      seen.forEach(b => df[b]++);
    });
    for (let i = 0; i < NGRAM_DIM; i++) {
      idf[i] = df[i] ? Math.log((N + 1) / (df[i] + 0.5)) + 1 : 0;
    }
    // 预计算每个模板向量
    templates.forEach(t => {
      const vec = new Float64Array(NGRAM_DIM);
      const tokens = ngramTokens(embeddingText(t));
      let norm = 0;
      for (const [g, cnt] of tokens) {
        const b = hashToBucket(g);
        const tf = 1 + Math.log(cnt);
        const w = tf * idf[b];
        vec[b] += w;
      }
      for (let i = 0; i < NGRAM_DIM; i++) norm += vec[i] * vec[i];
      norm = Math.sqrt(norm) || 1;
      for (let i = 0; i < NGRAM_DIM; i++) vec[i] /= norm;
      t._ngram = Array.from(vec);
    });
    hasNGram = true;
  }

  function embeddingText(t) {
    return [t.title, t.fullName, t.description, (t.tags || []).join(' '),
            (t.useCases || []).join(' '), (t.prerequisites || []).join(' ')].join('\n');
  }

  function ngramQueryVector(q) {
    const vec = new Float64Array(NGRAM_DIM);
    const tokens = ngramTokens(q);
    let norm = 0;
    for (const [g, cnt] of tokens) {
      const b = hashToBucket(g);
      const tf = 1 + Math.log(cnt);
      vec[b] += tf * idf[b];
    }
    for (let i = 0; i < NGRAM_DIM; i++) norm += vec[i] * vec[i];
    norm = Math.sqrt(norm) || 1;
    for (let i = 0; i < NGRAM_DIM; i++) vec[i] /= norm;
    return vec;
  }

  function vectorSearch(vec, k = 5) {
    // 优先用预计算 Ollama 嵌入
    if (templates.some(t => t.embedding && t.embedding.length)) {
      const scored = [];
      for (const t of templates) {
        const e = t.embedding;
        if (!e || !e.length) continue;
        scored.push({ t, score: cosine(vec, e) });
      }
      return scored.sort((a, b) => b.score - a.score).slice(0, k).map(x => x.t);
    }
    // 本地 n-gram 向量
    if (hasNGram) {
      const scored = [];
      for (const t of templates) {
        if (!t._ngram) continue;
        scored.push({ t, score: cosine(vec, t._ngram) });
      }
      return scored.sort((a, b) => b.score - a.score).slice(0, k).map(x => x.t);
    }
    return [];
  }

  function semanticSearch(q, k = 5) {
    // 先尝试 Ollama bge-m3 (若有)
    if (templates.some(t => t.embedding && t.embedding.length) && hasOllamaEmbed()) {
      // 由调用方注入 Ollama 查询向量
      return null; // 触发外部嵌入
    }
    // 本地 n-gram
    if (hasNGram) return vectorSearch(ngramQueryVector(q), k);
    return null;
  }

  function hasOllamaEmbed() {
    return window.KB && window.KB.ollama && window.KB.ollama.ready;
  }

  window.SearchIndex = {
    build, search, searchScored, vectorSearch, cosine, semanticSearch, ngramQueryVector,
    hasEmbeddings() { return templates.some(t => t.embedding && t.embedding.length); },
    get flexReady() { return useFlex; },
  };
})();
