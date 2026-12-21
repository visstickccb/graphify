// Vérifie le Worker sans réseau : lecture des serveurs, recherche, mise en ligne par morceaux, adresses refusées. node tests/worker.mjs
import assert from 'assert';
import worker, { installer, normaliser } from '../worker.js';

const brut = (id, plus = {}, jeu = 'rust') => ({ id, attributes: { name: 'Serveur ' + id, ip: '1.2.3.4', port: 28015, players: 12, maxPlayers: 100, status: 'online', details: { rust_world_seed: 42, rust_world_size: 4500, rust_last_wipe: '2026-12-17T19:00:00Z', rust_queued_players: 3, rust_settings: { rates: { gather: 2 }, upkeep: 0.5 }, ...plus } }, relationships: { game: { data: { id: jeu } } } });
const s = normaliser(brut('7', { rust_maps: { url: 'https://rustmaps.com/map/4500_42', x: 'http://files.facepunch.com/rust/maps/ab/proceduralmap.4500.1.289_ab.map' } }));
assert.deepEqual([s.taille, s.graine, s.taux, s.file, s.adresse], [4500, 42, { recolte: 2, entretien: 0.5 }, 3, '1.2.3.4:28015']);
assert.equal(s.carte.fichier, 'https://files.facepunch.com/rust/maps/ab/proceduralmap.4500.1.289_ab.map');
assert.equal(normaliser({ id: 1, attributes: {} }).nom, 'Serveur sans nom');
assert.equal(normaliser(brut('8', { rust_maps: { url: 'https://mechant.test/x' } })).carte.rustmaps, null);

const vus = [], vrai = globalThis.fetch;
globalThis.fetch = async u => {
  vus.push(String(u));
  const x = new URL(u), rep = d => new Response(JSON.stringify(d), { headers: { 'content-type': 'application/json' } });
  if (x.host === 'api.battlemetrics.com') {
    if (x.pathname === '/servers/404') return new Response('', { status: 404 });
    if (x.pathname === '/servers/9') return rep({ data: brut('9', {}, 'ark') });
    if (x.pathname.startsWith('/servers/')) return rep({ data: brut(x.pathname.split('/')[2]) });
    return rep({ data: [brut('1'), brut('2')] });
  }
  if (x.host === 'raw.githubusercontent.com') return x.pathname.endsWith('fichiers.json') ? rep(FICHIERS) : new Response(x.pathname.split('/').pop());
  throw new Error('réseau inattendu ' + u);
};
const FICHIERS = ['index.html', ...Array.from({ length: 6 }, (_, i) => `f${i}.js`)];
const kv = new Map(), env = { FICHIERS: { async get(k) { return kv.has(k) ? kv.get(k) : null; }, async put(k, v) { kv.set(k, typeof v === 'string' ? v : new TextDecoder().decode(v)); }, async delete(k) { kv.delete(k); }, async list({ prefix = '' } = {}) { return { keys: [...kv.keys()].filter(k => k.startsWith(prefix)).map(name => ({ name })), list_complete: true }; } } };
const va = async (c, o) => { const r = await worker.fetch(new Request('https://x.test' + c, o), env, { waitUntil() {} }); return { s: r.status, h: r.headers, t: await r.text() }; };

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
kv.set(`${A}/index.html`, '<script src="./app.js">'); const p = await va('/'); assert.ok(p.t.includes(`"/v/${A}/app.js`)); assert.ok(p.h.get('content-security-policy').includes("script-src 'self'"));
for (const v of [B, C]) { kv.set('voulu', v); await installer(env, 9); }
assert.deepEqual([kv.get('actif'), kv.has(`${A}/index.html`), kv.has(`${B}/index.html`)], [C, false, true]);
assert.equal((await va(`/v/${C}/f0.js`)).h.get('cache-control'), 'public, max-age=31536000, immutable');
assert.equal((await va(`/v/${C}/../voulu`)).s, 302); assert.equal((await va(`/v/${C}/rien.js`)).s, 404); assert.equal((await va('/nimporte')).s, 302);
kv.set('voulu', '../../autre'); await installer(env); assert.equal(kv.get('actif'), C);
globalThis.fetch = vrai;
console.log('worker ok');
