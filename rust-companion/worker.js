// Worker Cloudflare « rust-companion » : sert l'appli depuis KV et relaie les infos de serveurs. Aucun compte, aucune donnée de joueur gardée.
// Mise en ligne : on écrit le commit voulu dans KV (clé « voulu ») ; le réveil de chaque minute va chercher les fichiers et bascule quand tout est là.
const DEPOT = 'https://raw.githubusercontent.com/visstickccb/graphify';
const TYPES = { html: 'text/html; charset=utf-8', js: 'text/javascript; charset=utf-8', css: 'text/css; charset=utf-8', json: 'application/json; charset=utf-8', svg: 'image/svg+xml', png: 'image/png', webp: 'image/webp', woff2: 'font/woff2', webmanifest: 'application/manifest+json; charset=utf-8' };
// connect-src https: est nécessaire : un joueur peut charger la carte de son serveur depuis n'importe quel hébergeur.
const SECURITE = {
  'content-security-policy': "default-src 'none'; script-src 'self'; worker-src 'self'; style-src 'self' 'unsafe-inline'; font-src 'self'; img-src 'self' blob: data: https://files.facepunch.com; connect-src 'self' https:; manifest-src 'self'; base-uri 'none'; form-action 'none'; frame-ancestors 'none'",
  'x-content-type-options': 'nosniff', 'referrer-policy': 'no-referrer', 'permissions-policy': 'camera=(), microphone=(), geolocation=()', 'strict-transport-security': 'max-age=31536000',
};
class Erreur extends Error { constructor(statut, texte) { super(texte); this.statut = statut; } }
const json = (d, statut = 200, cache = 0) => new Response(JSON.stringify(d), { status: statut, headers: { 'content-type': TYPES.json, 'cache-control': cache ? `public, max-age=${cache}` : 'no-store', ...SECURITE } });

export default {
  async fetch(req, env, ctx) {
    const u = new URL(req.url);
    if (req.method !== 'GET' && req.method !== 'HEAD') return json({ erreur: 'Méthode refusée' }, 405);
    try { return u.pathname.startsWith('/api/') ? await api(u, env, ctx) : await fichier(u, env); }
    catch (e) { if (!(e instanceof Erreur)) console.error(e.stack || e); return json({ erreur: e instanceof Erreur ? e.message : 'Une erreur est survenue. Réessaie dans une minute.' }, e.statut || 500); }
  },
  async scheduled(ev, env, ctx) { ctx.waitUntil(installer(env)); },
};

/* ---------- Fichiers de l'appli ---------- */
const ext = p => p.split('.').pop();
async function fichier(u, env) {
  const v = u.pathname.match(/^\/v\/([0-9a-f]{40})\/([\w./-]+)$/);
  if (v && !v[2].includes('..')) {
    const f = await env.FICHIERS.get(`${v[1]}/${v[2]}`, { type: 'stream', cacheTtl: 86400 });
    return f ? new Response(f, { headers: { 'content-type': TYPES[ext(v[2])] || 'application/octet-stream', 'cache-control': 'public, max-age=31536000, immutable', ...SECURITE } }) : json({ erreur: 'Fichier introuvable' }, 404);
  }
  const nom = { '/': 'index.html', '/sw.js': 'sw.js', '/manifest.webmanifest': 'manifest.webmanifest' }[u.pathname], actif = await env.FICHIERS.get('actif', { cacheTtl: 60 });
  if (!actif) return new Response('Rust Companion arrive dans une minute.', { status: 503, headers: { 'content-type': 'text/plain; charset=utf-8', 'retry-after': '60' } });
  if (!nom) return Response.redirect(new URL('/', u), 302);
  // Les adresses relatives de ces trois fichiers pointent vers la version active : le reste peut être gardé en cache pour toujours.
  const t = (await env.FICHIERS.get(`${actif}/${nom}`, { cacheTtl: 300 })).replaceAll('"./', `"/v/${actif}/`);
  return new Response(t, { headers: { 'content-type': TYPES[ext(nom)], 'cache-control': 'no-cache', ...SECURITE } });
}
export async function installer(env, max = 40) {
  const [voulu, actif] = await Promise.all([env.FICHIERS.get('voulu'), env.FICHIERS.get('actif')]);
  if (!/^[0-9a-f]{40}$/.test(voulu || '') || voulu === actif) return;
  const base = `${DEPOT}/${voulu}/rust-companion/app/`, prendre = async f => { const r = await fetch(base + f); if (!r.ok) throw new Error(`${f} : ${r.status}`); return r; };
  const liste = await (await prendre('fichiers.json')).json(), la = new Set();
  for (let c; ;) { const l = await env.FICHIERS.list({ prefix: voulu + '/', cursor: c }); l.keys.forEach(k => la.add(k.name)); if (l.list_complete) break; c = l.cursor; }
  // shortcut: 40 fichiers par passage, la limite gratuite est de 50 requêtes ; le passage suivant finit le travail.
  const manque = liste.filter(f => !la.has(`${voulu}/${f}`)), lot = manque.slice(0, max);
  for (const f of lot) await env.FICHIERS.put(`${voulu}/${f}`, await (await prendre(f)).arrayBuffer());
  if (manque.length > lot.length) return;
  await env.FICHIERS.put('actif', voulu);
  // On garde la version précédente pour ceux qui ont encore l'appli ouverte.
  const vieux = await env.FICHIERS.list();
  for (const k of vieux.keys) if (/^[0-9a-f]{40}\//.test(k.name) && !k.name.startsWith(voulu) && !(actif && k.name.startsWith(actif))) await env.FICHIERS.delete(k.name);
}

/* ---------- API ---------- */
async function api(u, env, ctx) {
  const p = u.pathname.slice(5), q = k => u.searchParams.get(k) || '';
  if (p === 'serveurs') { const t = q('q').trim(); if (t.length < 2 || t.length > 120) throw new Erreur(400, 'Entre un identifiant, une adresse ou un nom.'); return json({ serveurs: await trouver(t, env, ctx) }); }
  const s = p.match(/^serveurs\/(\d{1,12})$/);
  if (s) return json({ serveur: await unServeur(s[1], env, ctx) });
  if (p === 'carte') { const [t, g] = [Number(q('taille')), Number(q('graine'))]; if (!(Number.isInteger(t) && t >= 1000 && t <= 6000 && Number.isInteger(g) && g >= 0 && g <= 2147483647)) throw new Erreur(400, 'Taille ou graine invalide.'); return json(await carte(t, g, env, ctx), 200, 3600); }
  if (p === 'version') return json(await version(ctx), 200, 3600);
  throw new Erreur(404, 'Adresse inconnue');
}
// Lit une adresse externe en gardant la réponse en cache le temps voulu.
async function lire(url, secondes, ctx, entetes = {}) {
  const cle = new Request(url), c = globalThis.caches?.default, deja = await c?.match(cle);
  if (deja) return deja;
  let r;
  try { r = await fetch(url, { headers: { 'user-agent': 'rust-companion', ...entetes }, signal: AbortSignal.timeout(9000) }); } catch { throw new Erreur(504, 'Le service ne répond pas. Réessaie dans une minute.'); }
  if (r.status === 429) throw new Erreur(429, 'Trop de demandes en même temps. Réessaie dans une minute.');
  if (!r.ok) throw new Erreur(r.status === 404 ? 404 : 502, r.status === 404 ? 'Introuvable.' : 'Le service ne répond pas correctement.');
  const g = new Response(r.body, { headers: { 'content-type': r.headers.get('content-type') || '', 'cache-control': `public, max-age=${secondes}` } });
  if (c) ctx.waitUntil(c.put(cle, g.clone()));
  return g;
}

const BM = 'https://api.battlemetrics.com/servers';
const battlemetrics = (url, env, ctx, s) => lire(url, s, ctx, env.BATTLEMETRICS_TOKEN ? { authorization: `Bearer ${env.BATTLEMETRICS_TOKEN}` } : {}).then(r => r.json());
const n = v => Number.isFinite(Number(v)) && v !== null && v !== '' ? Number(v) : null;
const date = v => { const d = new Date(v); return v && !isNaN(d) ? d.toISOString() : null; };
export function normaliser(d) {
  const a = d.attributes, x = a.details || {}, m = x.rust_maps || {}, r = x.rust_settings || {}, t = r.rates || {}, brut = JSON.stringify(x), taux = {};
  if (n(t.gather) > 0) taux.recolte = n(t.gather);
  if (n(t.craft) > 0) taux.fabrication = n(t.craft);
  if (n(r.upkeep) !== null) taux.entretien = n(r.upkeep);
  if (n(r.decay) !== null) taux.decay = n(r.decay);
  return {
    id: String(d.id), nom: String(a.name || 'Serveur sans nom').slice(0, 200), adresse: a.ip && a.port ? `${a.ip}:${a.port}` : '', statut: a.status, joueurs: n(a.players) || 0, places: n(a.maxPlayers) || 0, file: n(x.rust_queued_players) || 0,
    taille: n(x.rust_world_size) || n(m.size), graine: n(x.rust_world_seed) ?? n(m.seed), typeCarte: x.map ? String(x.map).slice(0, 80) : null, wipe: date(x.rust_last_wipe), prochainWipe: date(x.rust_next_wipe), groupe: n(r.groupLimit), mode: x.rust_gamemode && x.rust_gamemode !== 'standard' ? String(x.rust_gamemode).slice(0, 40) : null, taux,
    carte: { fichier: brut.match(/https?:\/\/[^"\\\s]+?\.map(?=["\\?\s])/)?.[0].replace(/^http:/, 'https:') || null, rustmaps: /^https:\/\/rustmaps\.com\//.test(m.url || '') ? m.url : null },
    description: String(x.rust_description || '').replace(/\\n/g, '\n').replace(/\\t/g, ' ').slice(0, 2000),
  };
}
async function unServeur(id, env, ctx) {
  const j = await battlemetrics(`${BM}/${id}`, env, ctx, 55).catch(e => { throw e.statut === 404 ? new Erreur(404, 'Aucun serveur ne porte cet identifiant.') : e; });
  if (j.data?.relationships?.game?.data?.id !== 'rust') throw new Erreur(404, "Cet identifiant n'est pas celui d'un serveur Rust.");
  return normaliser(j.data);
}
async function trouver(t, env, ctx) {
  const id = t.match(/^(?:https?:\/\/)?(?:www\.)?battlemetrics\.com\/servers\/rust\/(\d+)/i)?.[1] || (/^\d{1,12}$/.test(t) ? t : null);
  if (id) return [await unServeur(id, env, ctx)];
  const adresse = t.replace(/^(client\.)?connect\s+/i, ''), j = await battlemetrics(`${BM}?${new URLSearchParams({ 'filter[game]': 'rust', 'filter[search]': /^[\w.-]+:\d+$/.test(adresse) ? `"${adresse}"` : adresse, 'page[size]': '15' })}`, env, ctx, 55);
  const l = (j.data || []).map(normaliser), exact = l.filter(s => s.adresse === adresse);
  return exact.length ? exact : l.sort((a, b) => (b.statut === 'online') - (a.statut === 'online') || b.joueurs - a.joueurs);
}

// Carte par taille et graine, seulement si le propriétaire du site a ajouté une clé RustMaps.
async function carte(taille, graine, env, ctx) {
  if (!env.RUSTMAPS_KEY) throw new Erreur(404, 'Carte automatique indisponible.');
  const j = await (await lire(`https://api.rustmaps.com/v4/maps/${taille}/${graine}`, 86400, ctx, { 'x-api-key': env.RUSTMAPS_KEY })).json(), d = j.data;
  if (!d?.imageUrl) throw new Erreur(404, "Cette carte n'est pas encore générée.");
  return { taille: d.size, image: d.rawImageUrl || d.imageUrl, lieux: (d.monuments || []).map(m => [String(m.type), n(m.coordinates?.x), n(m.coordinates?.y)]).filter(m => m[1] !== null && m[2] !== null) };
}

// Dernière mise à jour officielle, lue dans le flux de Facepunch.
async function version(ctx) {
  const t = await (await lire('https://rust.facepunch.com/rss/news', 3600, ctx)).text(), i = t.split('<item>').slice(1).find(x => /<link>https:\/\/rust\.facepunch\.com\/news\//.test(x));
  const c = k => i?.match(new RegExp(`<${k}>([\\s\\S]*?)</${k}>`))?.[1].replace(/<!\[CDATA\[|\]\]>/g, '').replace(/&amp;/g, '&').replace(/&#39;|&apos;/g, "'").replace(/&quot;/g, '"');
  if (!c('title')) throw new Erreur(502, 'Flux officiel illisible.');
  return { titre: c('title').slice(0, 120), url: c('link'), date: (date(c('pubDate')) || '').slice(0, 10) };
}
