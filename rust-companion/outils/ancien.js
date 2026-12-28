// Worker de l'ancienne adresse, « rust-companion » : renvoie vers VX Roam avec ce que le joueur avait gardé dans son navigateur (app/etat.js, reprendre).
const NEUF = 'https://vx-roam.visstickcb.workers.dev/';
const PAGE = `<!doctype html><html lang="fr"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><meta name="referrer" content="origin"><title>VX Roam</title>
<body style="margin:0;display:grid;place-content:center;min-height:100vh;background:#0c0e0c;color:#e9ece6;font:16px system-ui;text-align:center"><p>L'appli s'appelle maintenant VX Roam.<br><a style="color:#b9f34a" href="${NEUF}">Ouvrir VX Roam</a></p>
<script>const e = localStorage.getItem('rust-companion'); let s = ''; if (e) for (const o of new TextEncoder().encode(e)) s += String.fromCharCode(o);
location.replace('${NEUF}' + (s && '#reprise=' + btoa(s).replace(/\\+/g, '-').replace(/\\//g, '_').replace(/=+$/, '')) + location.hash);</script></html>`;
// L'ancien service worker sert encore l'appli depuis son cache : celui-ci le remplace, vide tout et recharge.
const SW = `addEventListener('install', () => skipWaiting());
addEventListener('activate', e => e.waitUntil((async () => { for (const k of await caches.keys()) await caches.delete(k); await registration.unregister(); for (const c of await clients.matchAll({ type: 'window' })) c.navigate(c.url); })()));`;

export default {
  fetch(r) {
    const sw = new URL(r.url).pathname === '/sw.js';
    return new Response(sw ? SW : PAGE, { headers: { 'content-type': `text/${sw ? 'javascript' : 'html'}; charset=utf-8`, 'cache-control': 'no-cache' } });
  },
};
