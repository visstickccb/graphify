// Vérifie le Worker sans réseau : lecture des serveurs, recherche, mise en ligne par morceaux, adresses refusées. node tests/worker.mjs
import assert from 'assert';
import { readFileSync } from 'fs';
import worker, { depuisSteam, installer, normaliser } from '../worker.js';

const brut = (id, plus = {}, jeu = 'rust') => ({ id, attributes: { name: 'Serveur ' + id, ip: '1.2.3.4', port: 28015, players: 12, maxPlayers: 100, status: 'online', details: { rust_world_seed: 42, rust_world_size: 4500, rust_last_wipe: '2026-12-17T19:00:00Z', rust_queued_players: 3, rust_settings: { rates: { gather: 2 }, upkeep: 0.5 }, ...plus } }, relationships: { game: { data: { id: jeu } } } });
const s = normaliser(brut('7', { rust_maps: { url: 'https://rustmaps.com/map/4500_42', x: 'http://files.facepunch.com/rust/maps/ab/proceduralmap.4500.1.289_ab.map' } }));
assert.deepEqual([s.taille, s.graine, s.taux, s.file, s.adresse], [4500, 42, { recolte: 2, entretien: 0.5 }, 3, '1.2.3.4:28015']);
assert.equal(s.carte.fichier, 'https://files.facepunch.com/rust/maps/ab/proceduralmap.4500.1.289_ab.map');
assert.equal(normaliser({ id: 1, attributes: {} }).nom, 'Serveur sans nom');
assert.equal(normaliser(brut('8', { rust_maps: { url: 'https://mechant.test/x' } })).carte.rustmaps, null);

const hote = (nom, ip, port, plus = {}) => ({ addr: `${ip}:${port + 5}`, gameport: port, steamid: '90', name: nom, appid: 252490, players: 1, max_players: 2, map: 'Procedural Map', gametype: 'mp200,cp37,ptrak,qp4,$r?,v2636,^s,born1766088000,gmrust', ...plus });
const st = depuisSteam(hote('EU Long', '5.6.7.8', 28015));
assert.deepEqual([st.id, st.joueurs, st.places, st.file, st.mode, st.wipe, 'carte' in st], ['5.6.7.8:28015', 37, 200, 4, 'Softcore', '2025-12-18T20:00:00.000Z', false]);
assert.deepEqual([depuisSteam({ addr: '1.1.1.1:2', gameport: 3 }).id, depuisSteam({ addr: '1.1.1.1:2', gameport: 3, players: 5 }).joueurs, depuisSteam({ addr: '1.1.1.1:2', gameport: 3 }).wipe], ['1.1.1.1:3', 5, null]);

const vus = [], vrai = globalThis.fetch, garde = new Map();
globalThis.caches = { default: { async match(r) { return garde.get(r.url)?.clone(); }, async put(r, x) { garde.set(r.url, x); } } };
globalThis.fetch = async (u, o) => {
  vus.push(String(u));
  const x = new URL(u), rep = d => new Response(JSON.stringify(d), { headers: { 'content-type': 'application/json' } });
  if (x.host === 'api.battlemetrics.com') {
    if (x.pathname === '/servers/404') return new Response('', { status: 404 });
    if (x.pathname === '/servers/9') return rep({ data: brut('9', {}, 'ark') });
    if (x.pathname.startsWith('/servers/')) return rep({ data: brut(x.pathname.split('/')[2]) });
    return rep({ data: [brut('1'), brut('2')] });
  }
  if (x.host === 'api.steampowered.com') {
    assert.equal(x.searchParams.get('key'), 'CLE-STEAM');
    const f = x.searchParams.get('filter'), t = [hote('EU Long', '5.6.7.8', 28015), hote('EU Court', '5.6.7.8', 28025), hote('RUSTY Main', '9.9.9.9', 28015, { gametype: 'mp100,cp90' })];
    assert.ok(f.startsWith('\\appid\\252490\\'), f);
    const [, k, v] = f.match(/\\252490\\(\w+)\\(.*)$/);
    return rep({ response: { servers: t.filter(s => k === 'gameaddr' ? s.addr.startsWith(v + ':') : s.name.includes(v.replaceAll('*', ''))) } });
  }
  if (x.host === 'cloudflare-dns.com') return rep(x.searchParams.get('name') === 'play.eu.test' ? { Answer: [{ type: 5, data: 'x' }, { type: 1, data: '5.6.7.8' }] } : { Status: 3 });
  if (x.host === 'api.rustmaps.com') {
    if (o.headers['x-api-key'] !== 'CLE-RM') return new Response('', { status: 401 });
    const g = x.pathname.split('/').pop();
    return g === '404' || g === '409' ? new Response('{}', { status: +g }) : rep({ meta: {}, data: { size: 4500, imageUrl: 'https://content.rustmaps.com/a.png', rawImageUrl: 'https://content.rustmaps.com/b.png', monuments: [{ type: 'Launch Site', coordinates: { x: 10, y: -20 } }, { type: 'Fishing Village B', coordinates: { x: 0, y: 0 } }, { type: 'Water Well A', coordinates: { x: 1, y: 1 } }] } });
  }
  if (x.host === 'raw.githubusercontent.com') return x.pathname.endsWith('fichiers.json') ? rep(FICHIERS) : new Response(x.pathname.split('/').pop());
  throw new Error('réseau inattendu ' + u);
};
const FICHIERS = ['index.html', ...Array.from({ length: 6 }, (_, i) => `f${i}.js`)];
const kv = new Map(), env = { FICHIERS: { async get(k) { return kv.has(k) ? kv.get(k) : null; }, async put(k, v) { kv.set(k, typeof v === 'string' ? v : new TextDecoder().decode(v)); }, async delete(k) { kv.delete(k); }, async list({ prefix = '' } = {}) { return { keys: [...kv.keys()].filter(k => k.startsWith(prefix)).map(name => ({ name })), list_complete: true }; } } };
const cherche = async q => JSON.parse((await va('/api/serveurs?q=' + encodeURIComponent(q))).t);
const va = async (c, o) => { const r = await worker.fetch(new Request('https://x.test' + c, o), env, { waitUntil: p => p }); return { s: r.status, h: r.headers, t: await r.text() }; };

// Sans clé : un message clair, jamais d'appel inutile.
assert.equal((await va('/api/serveurs?q=rusty')).s, 503); assert.equal((await va('/api/serveurs/5.6.7.8%3A28015')).s, 503); assert.equal((await va('/api/serveurs/123')).s, 400); assert.equal(vus.length, 0);
// Avec la clé Steam gratuite : adresse, nom de domaine, nom du serveur, relecture d'un favori.
env.STEAM_KEY = 'CLE-STEAM';
for (const [q, noms] of [['client.connect 5.6.7.8:28025', ['EU Court']], ['5.6.7.8', ['EU Long']], ['play.eu.test', ['EU Long']], ['5.6.7.8:1234', ['EU Long', 'EU Court']], ['rusty', ['RUSTY Main']], ['EU \\appid\\1', []], ['inconnu.test', []]]) assert.deepEqual((await cherche(q)).serveurs.map(s => s.nom), noms, q);
assert.equal(JSON.parse((await va('/api/serveurs/5.6.7.8%3A28015')).t).serveur.nom, 'EU Long');
assert.deepEqual(JSON.parse((await va('/api/serveurs/5.6.7.8:9999')).t).serveur, { id: '5.6.7.8:9999', statut: 'offline', joueurs: 0 });
assert.equal((await va('/api/serveurs?q=123')).s, 400);
// Carte RustMaps, si le propriétaire a une clé.
env.RUSTMAPS_KEY = 'CLE-RM';
assert.deepEqual(JSON.parse((await va('/api/carte?taille=4500&graine=7')).t), { taille: 4500, image: 'https://content.rustmaps.com/b.png', lieux: [['launch-site', 10, -20], ['fishing-village', 0, 0]] });
assert.deepEqual([(await va('/api/carte?taille=4500&graine=404')).s, (await va('/api/carte?taille=4500&graine=409')).s], [404, 409]);
env.RUSTMAPS_KEY = 'fausse'; { const r = await va('/api/carte?taille=4500&graine=8'); assert.equal(r.s, 502); assert.ok(!r.t.includes('fausse')); }
delete env.RUSTMAPS_KEY;
assert.ok(garde.size > 5 && ![...garde.keys()].some(k => /CLE|key=/.test(k)), 'une clé ne doit jamais entrer dans le cache');
const slugs = Object.keys((await import('../outils/monuments.mjs')).LIEUX), rm = readFileSync(new URL('../worker.js', import.meta.url), 'utf8').match(/const RM = \{(.*)\};/)[1];
for (const [, s] of rm.matchAll(/: '([^']+)'/g)) assert.ok(slugs.includes(s), 'fiche inconnue : ' + s);

env.BATTLEMETRICS_TOKEN = 'CLE-BM';
for (const q of ['123', 'https://www.battlemetrics.com/servers/rust/123', 'battlemetrics.com/servers/rust/123']) assert.equal(JSON.parse((await va('/api/serveurs?q=' + encodeURIComponent(q))).t).serveurs[0].id, '123', q);
assert.equal(JSON.parse((await va('/api/serveurs?q=' + encodeURIComponent('client.connect 1.2.3.4:28015'))).t).serveurs.length, 2);
assert.ok(new URL(vus.at(-1)).searchParams.get('filter[search]') === '"1.2.3.4:28015"');
for (const [c, st] of [['/api/serveurs?q=a', 400], ['/api/serveurs/404', 404], ['/api/serveurs/9', 404], ['/api/carte?taille=99999&graine=1', 400], ['/api/carte?taille=4500&graine=1', 404], ['/api/rien', 404]]) { const r = await va(c); assert.equal(r.s, st, c); assert.ok(JSON.parse(r.t).erreur); }
assert.equal((await va('/', { method: 'POST' })).s, 405);

// Mise en ligne : deux passages, l'ancienne version reste, la plus vieille part.
const [A, B, C] = ['a', 'b', 'c'].map(x => x.repeat(40));
assert.equal((await va('/')).s, 503);
kv.set('voulu', A); await installer(env, 4); assert.equal(kv.get('actif'), undefined, 'pas de bascule tant que tout n’est pas là');
await installer(env, 4); assert.equal(kv.get('actif'), A);
kv.set(`${A}/index.html`, '<meta content="SITE/images/ile.webp"><script src="./app.js">'); const p = await va('/'); assert.ok(p.t.includes(`"/v/${A}/app.js`)); assert.match(p.t, new RegExp(`content="https://[^/"]+/v/${A}/images/ile.webp"`)); assert.ok(p.h.get('content-security-policy').includes("script-src 'self'"));
kv.set(`${A}/daily-raid.html`, '<meta content="SITE/images/x.jpg"><script src="./raid-du-jour.js">'); { const d = await va('/daily-raid'); assert.equal(d.s, 200); assert.ok(d.t.includes(`"/v/${A}/raid-du-jour.js`) && d.t.includes(`/v/${A}/images/x.jpg`)); }
for (const v of [B, C]) { kv.set('voulu', v); await installer(env, 9); }
assert.deepEqual([kv.get('actif'), kv.has(`${A}/index.html`), kv.has(`${B}/index.html`)], [C, false, true]);
assert.equal((await va(`/v/${C}/f0.js`)).h.get('cache-control'), 'public, max-age=31536000, immutable');
assert.equal((await va(`/v/${C}/../voulu`)).s, 302); assert.equal((await va(`/v/${C}/rien.js`)).s, 404); assert.equal((await va('/nimporte')).s, 302);
assert.ok(kv.has(`${C}/worker.js`)); for (const f of ['app/f0.js', 'worker.js']) assert.ok(vus.includes(`https://raw.githubusercontent.com/visstickccb/graphify/${C}/rust-companion/${f}`), f); assert.ok(JSON.parse(readFileSync(new URL('../app/fichiers.json', import.meta.url))).includes('fichiers.json'), 'le mode hors ligne lit cette liste');
kv.set('voulu', '../../autre'); await installer(env); assert.equal(kv.get('actif'), C);
globalThis.fetch = vrai;
// L'ancienne adresse renvoie vers la nouvelle et remplace l'ancien service worker. « new Function » relit les scripts sans les lancer.
const ancien = (await import('../outils/ancien.js')).default, lu = async p => (await ancien.fetch({ url: 'https://ancien.test' + p })).text();
assert.match(await lu('/carte'), /location\.replace\('https:\/\/vx-roam\./); new Function((await lu('/')).match(/<script>([^]*)<\/script>/)[1]);
assert.match(await lu('/sw.js'), /unregister/); new Function(await lu('/sw.js'));
console.log('worker ok');
