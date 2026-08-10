/* Service Worker: 缓存核心资源支持离线 (需 http(s)/localhost 环境, file:// 不支持 SW) */
const CACHE = 'acm-kb-v1';
const ASSETS = [
  './',
  './index.html',
  './tokens.css',
  './css/kb.css',
  './kb-data.js',
  './lib/flexsearch.min.js',
  './lib/d3.min.js',
  './lib/marked.min.js',
  './lib/katex/katex.min.js',
  './lib/katex/katex.min.css',
  './js/kb-core.js',
  './js/highlight.js',
  './js/kb-search.js',
  './js/kb-palette.js',
  './js/kb-browser.js',
  './js/kb-graph.js',
  './js/kb-wiki.js',
  './js/kb-qa.js',
];

self.addEventListener('install', (e) => {
  e.waitUntil(
    caches.open(CACHE).then((c) => c.addAll(ASSETS)).then(() => self.skipWaiting())
  );
});

self.addEventListener('activate', (e) => {
  e.waitUntil(
    caches.keys().then((keys) => Promise.all(
      keys.filter((k) => k !== CACHE).map((k) => caches.delete(k))
    )).then(() => self.clients.claim())
  );
});

self.addEventListener('fetch', (e) => {
  // 仅缓存同源 GET 请求
  if (e.request.method !== 'GET' || !e.request.url.startsWith(self.location.origin)) return;
  e.respondWith(
    caches.match(e.request).then((cached) => {
      if (cached) return cached;
      return fetch(e.request).then((resp) => {
        const copy = resp.clone();
        if (resp.ok) {
          caches.open(CACHE).then((c) => c.put(e.request, copy));
        }
        return resp;
      }).catch(() => cached);
    })
  );
});
