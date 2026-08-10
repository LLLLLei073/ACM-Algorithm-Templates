/* ============ 知识图谱模块 (D3.js 力导向图) ============ */
(function () {
  'use strict';

  let KB;
  let nodes = [], links = [];
  let simulation = null;
  let svg = null, g = null, nodeG = null;
  let renderScheduled = false;
  let curGraph = null;
  let currentZoom = 1;             // 当前缩放倍数
  const LABEL_THRESHOLD = 1.15;    // 缩放超过此值时显示节点名字

  const TYPE_SIZE = { template: 7, concept: 11, category: 20, problem: 6 };
  const TYPE_COLOR = {
    template: (t) => KB.catMeta(t.category).color,
    concept: '#fbbf24',
    category: '#94a3b8',
    problem: '#64748b',
  };

  function init(kb) {
    KB = kb;
    setupSvg();
    bindControls();
  }

  function setupSvg() {
    svg = KB.$('graphSvg');
    g = document.createElementNS('http://www.w3.org/2000/svg', 'g');
    svg.appendChild(g);
  }

  function bindControls() {
    KB.$('gReset').onclick = () => { if (simulation) simulation.alpha(1).restart(); };
    KB.$('gSearch').addEventListener('input', (e) => highlightNode(e.target.value));
    document.querySelectorAll('[data-gtype],[data-getype]').forEach(cb =>
      cb.addEventListener('change', () => rebuild()));
    KB.$('gPathBtn').onclick = () => findPath();
    KB.$('gPathA').addEventListener('keydown', (e) => { if (e.key === 'Enter') findPath(); });
    KB.$('gPathB').addEventListener('keydown', (e) => { if (e.key === 'Enter') findPath(); });
    KB.$('gExport').onclick = () => exportSvg();
  }

  // ---------- 路径查询 (BFS 无向最短关系路径) ----------
  function findPath() {
    const qa = KB.$('gPathA').value.trim().toLowerCase();
    const qb = KB.$('gPathB').value.trim().toLowerCase();
    const res = KB.$('gPathResult');
    const nodesAll = curGraph ? curGraph.nodes : (KB.data.graph ? KB.data.graph.nodes : []);
    // 匹配节点: 优先 id/标签精确 → id 前缀 → 包含
    const match = (q) => {
      if (!q) return null;
      const ql = q.toLowerCase();
      let n = nodesAll.find(n => n.id.toLowerCase() === ql) || nodesAll.find(n => (n.label || '').toLowerCase() === ql);
      if (n) return n;
      n = nodesAll.find(n => n.id.toLowerCase().startsWith(ql));
      if (n) return n;
      return nodesAll.find(n => (n.label || '').toLowerCase().startsWith(ql)
        || (n.label || '').toLowerCase().includes(ql) || n.id.toLowerCase().includes(ql)) || null;
    };
    const na = match(qa), nb = match(qb);
    if (!na || !nb) {
      res.innerHTML = `<div class="gp-none">未找到起点或终点节点</div>`;
      return;
    }
    // BFS 无向图
    const adj = new Map();
    (curGraph ? curGraph.links : KB.data.graph.links).forEach(l => {
      const s = typeof l.source === 'object' ? l.source.id : l.source;
      const t = typeof l.target === 'object' ? l.target.id : l.target;
      if (!adj.has(s)) adj.set(s, []);
      if (!adj.has(t)) adj.set(t, []);
      adj.get(s).push(t);
      adj.get(t).push(s);
    });
    // BFS
    const prev = new Map();
    const visited = new Set([na.id]);
    const queue = [na.id];
    while (queue.length) {
      const cur = queue.shift();
      if (cur === nb.id) break;
      for (const nx of (adj.get(cur) || [])) {
        if (!visited.has(nx)) {
          visited.add(nx);
          prev.set(nx, cur);
          queue.push(nx);
        }
      }
    }
    if (!prev.has(nb.id) && na.id !== nb.id) {
      res.innerHTML = `<div class="gp-none">两点之间无关系路径</div>`;
      return;
    }
    // 重建路径
    const path = [];
    let cur = nb.id;
    while (cur !== undefined) { path.unshift(cur); if (cur === na.id) break; cur = prev.get(cur); }
    // 展示
    const labels = new Map(nodesAll.map(n => [n.id, n.label]));
    res.innerHTML = path.map((id, i) =>
      `<span class="gp-node" data-gn="${KB.esc(id)}">${KB.esc(labels.get(id) || id)}</span>` +
      (i < path.length - 1 ? '<span class="gp-arrow">→</span>' : '')).join('');
    res.querySelectorAll('.gp-node').forEach(el => el.addEventListener('click', () => {
      highlightPath([el.dataset.gn], []);
    }));
    highlightPath(path, edgesOnPath(path, curGraph ? curGraph.links : KB.data.graph.links));
    // 若路径较短则自动放大定位
    const first = nodeG ? nodeG.querySelector('.gnode') : null;
  }

  function edgesOnPath(pathIds, links) {
    const set = new Set(pathIds);
    return links.filter(l => {
      const s = typeof l.source === 'object' ? l.source.id : l.source;
      const t = typeof l.target === 'object' ? l.target.id : l.target;
      return set.has(s) && set.has(t);
    }).map(l => (typeof l.source === 'object' ? l.source.id : l.source) + '|' + (typeof l.target === 'object' ? l.target.id : l.target));
  }

  function highlightPath(nodeIds, edgeKeys) {
    if (!nodeG) return;
    const nset = new Set(nodeIds);
    nodeG.querySelectorAll('.gnode').forEach(gn => {
      gn.classList.toggle('path', nset.has(gn.__data__ && gn.__data__.id));
    });
    const eset = new Set(edgeKeys);
    // link 数据里 source/target 在 forceLink 后是对象
    const linkG = g.querySelectorAll('line');
    linkG.forEach(ln => {
      const d = ln.__data__;
      if (!d) return;
      const key = (d.source.id || d.source) + '|' + (d.target.id || d.target);
      ln.classList.toggle('path', eset.has(key));
    });
  }

  // ---------- 导出 SVG ----------
  function exportSvg() {
    if (!svg) return;
    const clone = svg.cloneNode(true);
    clone.setAttribute('xmlns', 'http://www.w3.org/2000/svg');
    clone.setAttribute('width', svg.clientWidth || 900);
    clone.setAttribute('height', svg.clientHeight || 600);
    // 确保背景色
    const bg = document.createElementNS('http://www.w3.org/2000/svg', 'rect');
    bg.setAttribute('width', '100%');
    bg.setAttribute('height', '100%');
    bg.setAttribute('fill', getComputedStyle(document.documentElement).getPropertyValue('--color-paper').trim() || '#ffffff');
    clone.insertBefore(bg, clone.firstChild);
    const xml = '<?xml version="1.0" encoding="UTF-8"?>\n' + new XMLSerializer().serializeToString(clone);
    const blob = new Blob([xml], { type: 'image/svg+xml;charset=utf-8' });
    const a = document.createElement('a');
    a.href = URL.createObjectURL(blob);
    a.download = 'kb-graph.svg';
    a.click();
    URL.revokeObjectURL(a.href);
  }

  function show() {
    if (!curGraph || curGraph !== KB.data.graph) rebuild();
  }

  function rebuild() {
    curGraph = KB.data.graph;
    applyFilters();
    renderScheduled = true;
    requestAnimationFrame(draw);
  }

  function applyFilters() {
    const showType = {};
    const showEType = {};
    document.querySelectorAll('[data-gtype]').forEach(cb => showType[cb.dataset.gtype] = cb.checked);
    document.querySelectorAll('[data-getype]').forEach(cb => showEType[cb.dataset.getype] = cb.checked);

    const raw = KB.data.graph;
    const keepNode = (n) => {
      const type = n.type;
      if (showType[type] === false) return false;
      return true;
    };
    nodes = raw.nodes.filter(keepNode);
    const nodeIds = new Set(nodes.map(n => n.id));

    // 只保留与可见节点相关且边类型开启的边
    links = raw.links.filter(l => {
      if (!showEType[l.type]) return false;
      const sId = typeof l.source === 'object' ? l.source.id : l.source;
      const tId = typeof l.target === 'object' ? l.target.id : l.target;
      return nodeIds.has(sId) && nodeIds.has(tId);
    });

    // 统计各类节点数并更新侧栏计数
    const stats = { template: 0, concept: 0, category: 0, problem: 0 };
    raw.nodes.forEach(n => stats[n.type] = (stats[n.type] || 0) + 1);
    Object.entries(stats).forEach(([type, count]) => {
      const cb = document.querySelector(`[data-gtype="${type}"]`);
      if (cb) {
        const label = cb.closest('label');
        if (label) {
          const base = label.textContent.replace(/\(\d+\)/, '').trim();
          label.textContent = `${base} (${count})`;
        }
      }
    });
  }

  function draw() {
    if (!renderScheduled) return;
    renderScheduled = false;
    if (typeof d3 === 'undefined') {
      g.innerHTML = '<text x="20" y="30" fill="#7f8f9f" font-size="13">D3.js 未加载，图谱不可用</text>';
      return;
    }

    const width = svg.clientWidth || 900;
    const height = svg.clientHeight || 600;
    svg.setAttribute('viewBox', `0 0 ${width} ${height}`);
    g.innerHTML = '';

    const linkG = document.createElementNS('http://www.w3.org/2000/svg', 'g');
    nodeG = document.createElementNS('http://www.w3.org/2000/svg', 'g');
    g.appendChild(linkG);
    g.appendChild(nodeG);

    const nodeMap = new Map(nodes.map(n => [n.id, n]));
    const linkData = links.map(l => ({
      source: (typeof l.source === 'object' ? l.source.id : l.source),
      target: (typeof l.target === 'object' ? l.target.id : l.target),
      type: l.type, weight: l.weight || 1, reason: l.reason || '',
    })).filter(l => nodeMap.has(l.source) && nodeMap.has(l.target));

    const edgeColors = {
      belongs_to: '#64748b', has_concept: '#fbbf24', applied_in: '#94a3b8',
      related: '#2dd4bf', derives: '#f472b6',
    };
    const edgeDashes = { applied_in: '5 4', related: '2 3' };
    const edgeOpacity = { belongs_to: 0.25, has_concept: 0.4, applied_in: 0.35, related: 0.45, derives: 0.5 };

    // 用同一份节点数组驱动力导向与 DOM 绑定
    const simNodes = nodes.map(n => ({ ...n, x: width / 2 + (Math.random() - 0.5) * 200, y: height / 2 + (Math.random() - 0.5) * 200 }));
    const simMap = new Map(simNodes.map(n => [n.id, n]));

    // 密集布局: 更短边长 + 更强拉力 + 弱斥力 + 向心力
    simulation = d3.forceSimulation(simNodes)
      .force('link', d3.forceLink(linkData).id(d => d.id)
        .distance(l => ({ belongs_to: 38, has_concept: 55, applied_in: 60, related: 72, derives: 44 }[l.type] || 55))
        .strength(l => 0.5))
      .force('charge', d3.forceManyBody().strength(d => d.type === 'category' ? -180 : -85))
      .force('center', d3.forceCenter(width / 2, height / 2))
      .force('x', d3.forceX(width / 2).strength(0.1))
      .force('y', d3.forceY(height / 2).strength(0.1))
      .force('collision', d3.forceCollide().radius(d => TYPE_SIZE[d.type] + 3))
      .on('tick', () => { drawTicked(); });

    const lines = d3.select(linkG).selectAll('line').data(linkData).join('line')
      .attr('stroke', l => edgeColors[l.type])
      .attr('stroke-width', l => Math.min(2.2, 0.5 + (l.weight || 1) * 0.5))
      .attr('stroke-opacity', l => edgeOpacity[l.type])
      .attr('stroke-dasharray', l => edgeDashes[l.type] || '');

    const d3nodes = d3.select(nodeG).selectAll('g').data(simNodes).join('g')
      .attr('class', 'gnode')
      .style('cursor', 'pointer')
      .call(d3.drag()
        .on('start', (e, d) => { if (!e.active) simulation.alphaTarget(0.3).restart(); d.fx = d.x; d.fy = d.y; })
        .on('drag', (e, d) => { d.fx = e.x; d.fy = e.y; })
        .on('end', (e, d) => { if (!e.active) simulation.alphaTarget(0); d.fx = null; d.fy = null; }));

    d3nodes.append('circle')
      .attr('r', d => TYPE_SIZE[d.type])
      .attr('fill', d => d.type === 'template' ? KB.catMeta(d.category).color : TYPE_COLOR[d.type])
      .attr('fill-opacity', d => d.status === 'draft' ? 0.45 : 0.85)
      .attr('stroke', '#070b10')
      .attr('stroke-width', 1.2);

    // 节点名字标签 (缩放达到阈值时显示, 反缩放保持文字大小与距离恒定)
    d3nodes.append('text')
      .attr('class', 'nlabel')
      .attr('text-anchor', 'middle')
      .attr('transform', d => `translate(0, ${(TYPE_SIZE[d.type] + 5) / Math.max(currentZoom, 1)}) scale(${1 / Math.max(currentZoom, 1)})`)
      .attr('font-size', d => d.type === 'category' ? 13 : (d.type === 'concept' ? 11 : 9.5))
      .attr('font-weight', d => d.type === 'category' ? 700 : 500)
      .text(shortLabel)
      .classed('show', () => currentZoom >= LABEL_THRESHOLD);

    d3nodes.append('title').text(d => d.label);

    d3nodes.on('mouseover', (e, d) => {
      nodeG.querySelectorAll('.gnode').forEach(gn => {
        const connected = links.some(l =>
          (l.source === d.id && l.target === (gn.__data__ && gn.__data__.id)) ||
          (l.target === d.id && l.source === (gn.__data__ && gn.__data__.id)));
        gn.style.opacity = (connected || gn.__data__ === d) ? 1 : 0.12;
      });
      linkG.querySelectorAll('line').forEach(ln => {
        const ld = ln.__data__;
        ln.style.opacity = (ld.source === d.id || ld.target === d.id) ? 0.9 : 0.05;
      });
    }).on('mouseout', () => {
      nodeG.querySelectorAll('.gnode').forEach(gn => gn.style.opacity = 1);
      linkG.querySelectorAll('line').forEach(ln => ln.style.opacity = '');
    });

    d3nodes.on('click', (e, d) => showDetail(d, e));

    function drawTicked() {
      lines.attr('x1', l => l.source.x).attr('y1', l => l.source.y)
        .attr('x2', l => l.target.x).attr('y2', l => l.target.y);
      d3nodes.attr('transform', d => `translate(${d.x},${d.y})`);
    }

    // 缩放/平移
    const zoom = d3.zoom().scaleExtent([0.15, 4])
      .on('zoom', (e) => {
        currentZoom = e.transform.k;
        g.setAttribute('transform', e.transform);
        updateLabels(currentZoom);
      });
    d3.select(svg).call(zoom);
    d3.select(svg).on('dblclick.zoom', null); // 禁用默认双击缩放
    window.__kbZoom = zoom;

    // 双击画布重置
    svg.addEventListener('dblclick', (e) => {
      if (e.target === svg && window.__kbZoom) {
        d3.select(svg).transition().duration(300).call(window.__kbZoom.transform, d3.zoomIdentity);
      }
    });
  }

  // 缩放达到阈值时显示/隐藏节点名字, 并反缩放保持文字大小与距离恒定
  function updateLabels(scale) {
    const show = scale >= LABEL_THRESHOLD;
    const inv = 1 / Math.max(scale, 1);
    d3.selectAll('.nlabel')
      .classed('show', show)
      .attr('transform', d => `translate(0, ${(TYPE_SIZE[d.type] + 5) * inv}) scale(${inv})`);
  }

  // 短标签 (去掉括号/英文/长标题, 避免稠密图重叠)
  function shortLabel(d) {
    if (d.type === 'category' || d.type === 'problem') return d.label;
    let s = String(d.label || '');
    s = s.split('/')[0].trim();
    s = s.replace(/[（(].*$/, '').trim();
    s = s.replace(/^(模板|算法)[：:\s]*/, '');
    if (s.length > 9) s = s.slice(0, 9);
    return s;
  }

  function highlightNode(q) {
    q = (q || '').trim().toLowerCase();
    if (!q) {
      nodeG.querySelectorAll('.gnode').forEach(gn => gn.style.opacity = 1);
      return;
    }
    nodeG.querySelectorAll('.gnode').forEach(gn => {
      const d = gn.__data__;
      const match = (d.label || '').toLowerCase().includes(q) || d.id.toLowerCase().includes(q);
      gn.style.opacity = match ? 1 : 0.1;
      if (match) {
        try { gn.closest('svg').dispatchEvent(new CustomEvent('dummy')); } catch (e) {}
        const el = gn.querySelector('circle');
        el.setAttribute('r', (parseFloat(el.getAttribute('r')) || 8) * 1.6);
      }
    });
  }

  function showDetail(d, ev) {
    const el = KB.$('gDetail');
    let html = `<h3>${KB.esc(d.label)}</h3>`;
    html += `<div class="gd-sub">${KB.esc(d.id)} · ${KB.esc(d.type)}</div>`;
    if (d.type === 'template') {
      const t = KB.getTemplate(d.id.replace(/^t:/, ''));
      if (t) {
        html += `<div class="gd-row"><b>分类</b> ${KB.esc(t.category)}</div>`;
        html += `<div class="gd-row"><b>复杂度</b> ${KB.esc(t.complexity.raw || t.complexity.query || '—')}</div>`;
        html += `<div class="gd-row"><b>状态</b> ${KB.statusLabel(t.status)} ${KB.esc(t.status)}</div>`;
        const rel = (t.related || []).map(id => { const r = KB.getTemplate(id); return r ? r.title : ''; }).filter(Boolean);
        if (rel.length) html += `<div class="gd-row"><b>相关</b> ${KB.esc(rel.join('、'))}</div>`;
        html += `<button class="icon-btn gd-btn" data-gopen="${KB.esc(t.id)}">打开模板代码</button>`;
      }
    } else if (d.type === 'concept') {
      const usedBy = nodes.filter(n => n.type === 'template').filter(n =>
        links.some(l => (l.source === d.id && l.target === n.id) || (l.source === n.id && l.target === d.id)));
      if (usedBy.length) html += `<div class="gd-row"><b>涉及模板 (${usedBy.length})</b><br>${KB.esc(usedBy.slice(0, 10).map(n => n.label).join('、'))}</div>`;
    } else if (d.type === 'category') {
      const members = nodes.filter(n => n.type === 'template' && n.category === d.label);
      html += `<div class="gd-row"><b>模板数</b> ${members.length}</div>`;
    } else if (d.type === 'problem') {
      const using = nodes.filter(n => n.type === 'template').filter(n =>
        links.some(l => (l.source === d.id && l.target === n.id) || (l.source === n.id && l.target === d.id)));
      if (using.length) html += `<div class="gd-row"><b>使用模板</b> ${KB.esc(using.map(n => n.label).join('、'))}</div>`;
    }
    el.innerHTML = html;
    el.classList.add('show');
    el.querySelector('[data-gopen]')?.addEventListener('click', (e) => {
      const id = e.target.dataset.gopen;
      KB.switchTab('browser');
      setTimeout(() => Browser.goTo(id), 250);
    });
    // 阻止冒泡避免误触发
    ev.stopPropagation();
  }

  window.Graph = { init, show, rebuild };
})();
