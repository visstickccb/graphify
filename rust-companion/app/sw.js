// Hors ligne : l'appli s'ouvre et calcule sans réseau. Chaque version a son dossier /v/<commit>/, donc rien n'est jamais périmé.
const RACINE = "./", APPLI = 'appli', IMAGES = 'images', MAX_IMAGES = 600;

addEventListener('install', e => e.waitUntil((async () => {
  const c = await caches.open(APPLI), liste = await (await fetch(RACINE + 'fichiers.json')).json();
  await c.addAll(liste.filter(f => !f.startsWith('exemple/') && !f.endsWith('.html') && !['sw.js', 'manifest.webmanifest'].includes(f)).map(f => RACINE + f));
  await c.put('/', await fetch('/', { cache: 'no-cache' }));
  await skipWaiting();
})()));
addEventListener('activate', e => e.waitUntil((async () => {
  const c = await caches.open(APPLI);
  for (const r of await c.keys()) { const p = new URL(r.url).pathname; if (p.startsWith('/v/') && !p.startsWith(RACINE)) await c.delete(r); }
  await clients.claim();
})()));

addEventListener('notificationclick', e => { e.notification.close(); e.waitUntil(clients.matchAll({ type: 'window' }).then(l => l[0] ? l[0].focus() : clients.openWindow('/'))); });

const garder = async (nom, req, rep) => { if (rep.ok) { const c = await caches.open(nom); await c.put(req, rep.clone()); if (nom === IMAGES) { const k = await c.keys(); if (k.length > MAX_IMAGES) await c.delete(k[0]); } } return rep; };
addEventListener('fetch', e => {
  const r = e.request, u = new URL(r.url);
  if (r.method !== 'GET') return;
  if (r.mode === 'navigate' && u.origin === location.origin) return e.respondWith(fetch(r).then(x => garder(APPLI, u.pathname, x)).catch(async () => await caches.match(u.pathname) || caches.match('/')));
  if (u.origin === location.origin && u.pathname.startsWith('/v/')) return e.respondWith(caches.match(r).then(x => x || fetch(r).then(y => garder(APPLI, r, y))));
  if (u.origin === 'https://files.facepunch.com' && u.pathname.startsWith('/rust/item/')) e.respondWith(caches.match(u.href).then(x => x || fetch(u.href, { mode: 'cors' }).then(y => garder(IMAGES, u.href, y))));
});
