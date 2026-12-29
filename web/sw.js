// GTAms service worker.
//
// The game ships frequent rebuilds and players will not hard reload. Two rules keep them current:
//   1. Everything the game is made of (HTML, JS, WASM, manifest) is NETWORK-FIRST: the fresh bytes
//      win whenever the network answers, and the cache is only the offline fallback. A rebuild must
//      land on the very next reload, never a stale bundle.
//   2. version.json is fetched with cache:'no-store' so the build id the page stamps onto its
//      asset URLs is always the one this deploy actually produced.
// The cache is a copy-on-read fallback for offline launches; it is never authoritative online.

const CACHE_NAME = 'gtams-v1';

// Pre-cached only so a first offline launch still has a shell to show. The game assets are
// refreshed on every network hit below, so these entries self-heal to the current build.
const CORE_ASSETS = ['./', './index.html', './manifest.json', './icon-192.png', './icon-512.png'];
// version.json is NOT pre-cached: the page always fetches it with cache:'no-store' to read the live
// build id, and a stale copy here could only ever mislead. The offline fallback for assets is the
// per-request copy the network-first handler stores on every successful load.

self.addEventListener('install', (event) => {
  event.waitUntil(
    caches
      .open(CACHE_NAME)
      .then((cache) => cache.addAll(CORE_ASSETS))
      .then(() => self.skipWaiting())
  );
});

self.addEventListener('activate', (event) => {
  // Drop every old cache (and any legacy gridlock-* names) the moment a new worker activates.
  event
    .waitUntil(
      caches
        .keys()
        .then((keys) =>
          Promise.all(
            keys
              .filter((k) => (k.startsWith('gridlock-') || k.startsWith('gtams-')) && k !== CACHE_NAME)
              .map((k) => caches.delete(k))
          )
        )
    )
    .then(() => self.clients.claim());
});

self.addEventListener('fetch', (event) => {
  if (event.request.method !== 'GET') return;
  const url = new URL(event.request.url);
  if (url.origin !== self.location.origin) return;

  // version.json: never let a cache or the HTTP layer answer it stale; the build id drives every
  // ?v= cache-bust in index.html, so a stale copy would pin players to an old bundle.
  if (url.pathname.endsWith('/version.json') || url.pathname.endsWith('version.json')) {
    event.respondWith(fetch(event.request, { cache: 'no-store' }));
    return;
  }

  const isNav =
    event.request.mode === 'navigate' || url.pathname.endsWith('/') || url.pathname.endsWith('/index.html');
  const isGame = isNav || /\.(js|wasm|json|png)$/i.test(url.pathname);

  if (isGame) {
    // Network-first with a cache-busting pass-through: forward the request exactly as the page sent
    // it (including any ?v= build id), and refresh the offline copy on success. If the network is
    // down, fall back to whatever we last saw — offline still launches.
    event.respondWith(
      fetch(event.request, { cache: 'no-cache' })
        .then((res) => {
          if (res && res.ok && !url.pathname.endsWith('version.json')) {
            const copy = res.clone();
            caches
              .open(CACHE_NAME)
              .then((c) => c.put(event.request, copy))
              .catch(() => {});
          }
          return res;
        })
        .catch(() =>
          caches.match(event.request).then((m) => m || (isNav ? caches.match('./index.html') : Response.error()))
        )
    );
    return;
  }

  // Anything else (fonts, misc): cache-first, refresh in the background.
  event.respondWith(
    caches.match(event.request).then((cached) => {
      const network = fetch(event.request)
        .then((res) => {
          if (res && res.ok) {
            const copy = res.clone();
            caches
              .open(CACHE_NAME)
              .then((c) => c.put(event.request, copy))
              .catch(() => {});
          }
          return res;
        })
        .catch(() => cached);
      return cached || network;
    })
  );
});