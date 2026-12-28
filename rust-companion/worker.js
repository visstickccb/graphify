// Worker Cloudflare « vx-roam » : sert l'appli depuis KV, relaie les infos de serveurs et héberge les escouades en direct. Aucun compte, aucune adresse IP gardée.
// Mise en ligne : on écrit le commit voulu dans KV (clé « voulu ») ; le réveil de chaque minute va chercher les fichiers et bascule quand tout est là. Ensuite outils/assets.js.
const DEPOT = 'https://raw.githubusercontent.com/visstickccb/graphify';
const TYPES = { html: 'text/html; charset=utf-8', js: 'text/javascript; charset=utf-8', css: 'text/css; charset=utf-8', json: 'application/json; charset=utf-8', svg: 'image/svg+xml', png: 'image/png', webp: 'image/webp', jpg: 'image/jpeg', mp3: 'audio/mpeg', woff2: 'font/woff2', webmanifest: 'application/manifest+json; charset=utf-8' };
// connect-src https: est nécessaire : un joueur peut charger la carte de son serveur depuis n'importe quel hébergeur.
const SECURITE = {
  'content-security-policy': "default-src 'none'; script-src 'self'; worker-src 'self'; style-src 'self' 'unsafe-inline'; font-src 'self'; img-src 'self' blob: data: https://files.facepunch.com; connect-src 'self' https: wss:; media-src blob:; manifest-src 'self'; base-uri 'none'; form-action 'none'; frame-ancestors 'none'",
  'x-content-type-options': 'nosniff', 'referrer-policy': 'no-referrer', 'permissions-policy': 'camera=(), microphone=(), geolocation=()', 'strict-transport-security': 'max-age=31536000',
};
class Erreur extends Error { constructor(statut, texte) { super(texte); this.statut = statut; } }
const json = (d, statut = 200, cache = 0) => new Response(JSON.stringify(d), { status: statut, headers: { 'content-type': TYPES.json, 'cache-control': cache ? `public, max-age=${cache}` : 'no-store', ...SECURITE } });

export default {
  async fetch(req, env, ctx) {
    const u = new URL(req.url), salle = u.pathname.match(/^\/api\/escouade\/([A-HJ-NP-Z2-9]{8})$/);
    if (salle) {
      if (req.headers.get('upgrade') !== 'websocket') return json({ erreur: 'Cette adresse sert au direct.' }, 426);
      if (req.headers.get('origin') !== u.origin) return json({ erreur: 'Origine refusée' }, 403);
      return env.ESCOUADES.get(env.ESCOUADES.idFromName(salle[1])).fetch(req);
    }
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
  const nom = { '/': 'index.html', '/sw.js': 'sw.js', '/manifest.webmanifest': 'manifest.webmanifest', '/raid-du-jour': 'raid-du-jour.html', '/daily-raid': 'daily-raid.html' }[u.pathname], actif = await env.FICHIERS.get('actif', { cacheTtl: 60 });
  if (!actif) return new Response('VX Roam arrive dans une minute.', { status: 503, headers: { 'content-type': 'text/plain; charset=utf-8', 'retry-after': '60' } });
  if (!nom) return Response.redirect(new URL('/', u), 302);
  // Les adresses relatives de ces fichiers pointent vers la version active : le reste peut être gardé en cache pour toujours. L'image des aperçus (Discord) veut une adresse entière.
  const t = (await env.FICHIERS.get(`${actif}/${nom}`, { cacheTtl: 300 })).replaceAll('"./', `"/v/${actif}/`).replace('"SITE/', `"${u.origin}/v/${actif}/`);
  return new Response(t, { headers: { 'content-type': TYPES[ext(nom)], 'cache-control': 'no-cache', ...SECURITE } });
}
export async function installer(env, max = 40) {
  const [voulu, actif] = await Promise.all([env.FICHIERS.get('voulu'), env.FICHIERS.get('actif')]);
  if (!/^[0-9a-f]{40}$/.test(voulu || '') || voulu === actif) return;
  const base = `${DEPOT}/${voulu}/rust-companion/`, prendre = async f => { const r = await fetch(base + (f === 'worker.js' ? f : 'app/' + f)); if (!r.ok) throw new Error(`${f} : ${r.status}`); return r; };
  // worker.js suit, pour que outils/assets.js mette aussi le code à jour.
  const liste = [...await (await prendre('fichiers.json')).json(), 'worker.js'], la = new Set();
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
  const s = p.replace(/%3a/i, ':').match(/^serveurs\/(\d{1,12}|\d{1,3}(?:\.\d{1,3}){3}:\d{2,5})$/);
  if (s) return json({ serveur: await unServeur(s[1], env, ctx) });
  if (p === 'carte') { const [t, g] = [Number(q('taille')), Number(q('graine'))]; if (!(Number.isInteger(t) && t >= 1000 && t <= 6000 && Number.isInteger(g) && g >= 0 && g <= 2147483647)) throw new Erreur(400, 'Taille ou graine invalide.'); return json(await carte(t, g, env, ctx), 200, 3600); }
  if (p === 'version') return json(await version(ctx), 200, 3600);
  throw new Erreur(404, 'Adresse inconnue');
}
// Lit une adresse externe en gardant la réponse en cache le temps voulu. `secret` s'ajoute à l'adresse sans jamais entrer dans le cache ni dans un message.
async function lire(url, secondes, ctx, entetes = {}, secret = '') {
  const cle = new Request(url), c = globalThis.caches?.default, deja = await c?.match(cle);
  if (deja) return deja;
  let r;
  try { r = await fetch(url + secret, { headers: { 'user-agent': 'vx-roam', ...entetes }, signal: AbortSignal.timeout(9000) }); } catch { throw new Erreur(504, 'Le service ne répond pas. Réessaie dans une minute.'); }
  if (r.status === 429) throw new Erreur(429, 'Trop de demandes en même temps. Réessaie dans une minute.');
  if (r.status === 401 || r.status === 403) throw new Erreur(502, 'Ce service refuse la clé du site : son propriétaire doit la vérifier.');
  if (r.status === 409) throw new Erreur(409, 'RustMaps dessine cette carte en ce moment. Réessaie dans quelques minutes.');
  if (!r.ok) throw new Erreur(r.status === 404 ? 404 : 502, r.status === 404 ? 'Introuvable.' : 'Le service ne répond pas correctement.');
  const g = new Response(r.body, { headers: { 'content-type': r.headers.get('content-type') || '', 'cache-control': `public, max-age=${secondes}` } });
  if (c) ctx.waitUntil(c.put(cle, g.clone()));
  return g;
}

// Deux sources au choix du propriétaire : BattleMetrics (payant, connaît la carte et les taux) ou Steam (clé gratuite).
const BM = 'https://api.battlemetrics.com/servers';
const battlemetrics = (url, env, ctx, s) => lire(url, s, ctx, { authorization: `Bearer ${env.BATTLEMETRICS_TOKEN}` }).then(r => r.json());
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

// Étiquettes officielles, en entier ou en une lettre : https://wiki.facepunch.com/rust/server-browser-tags
const MODES = { hardcore: 'Hardcore', h: 'Hardcore', softcore: 'Softcore', s: 'Softcore', pve: 'PvE', p: 'PvE', roleplay: 'Roleplay', r: 'Roleplay', creative: 'Créatif', c: 'Créatif', training: 'Entraînement', d: 'Entraînement', broyale: 'Battle royale', j: 'Battle royale', builds: 'Construction', k: 'Construction', primitive: 'Primitif', u: 'Primitif' };
export function depuisSteam(x) {
  const tags = String(x.gametype || '').split(',').map(t => t.replace(/^\W+/, '')), lu = p => n(tags.find(t => new RegExp(`^${p}\\d+$`).test(t))?.slice(p.length)), id = `${String(x.addr).split(':')[0]}:${x.gameport}`;
  return { id, nom: String(x.name || 'Serveur sans nom').slice(0, 200), adresse: id, statut: 'online', joueurs: lu('cp') ?? n(x.players) ?? 0, places: lu('mp') ?? n(x.max_players) ?? 0, file: lu('qp') || 0, typeCarte: x.map ? String(x.map).slice(0, 80) : null, wipe: lu('born') ? date(lu('born') * 1000) : null, mode: tags.map(t => MODES[t]).find(Boolean) || null, taux: {} };
}
async function steam(filtre, env, ctx) {
  const j = await (await lire(`https://api.steampowered.com/IGameServersService/GetServerList/v1/?${new URLSearchParams({ limit: '100', filter: `\\appid\\252490${filtre}` })}`, 55, ctx, {}, `&key=${env.STEAM_KEY}`)).json();
  return (j.response?.servers || []).map(depuisSteam);
}
// « client.connect play.monserveur.com » : Steam ne connaît que les adresses IP.
async function adresseIp(hote, ctx) {
  if (/^\d+(\.\d+){3}$/.test(hote)) return hote;
  const j = await (await lire(`https://cloudflare-dns.com/dns-query?${new URLSearchParams({ type: 'A', name: hote })}`, 300, ctx, { accept: 'application/dns-json' })).json();
  return j.Answer?.find(a => a.type === 1)?.data;
}
async function trouverSteam(t, env, ctx) {
  const [, hote, port] = t.match(/^([a-z\d-]+(?:\.[a-z\d-]+)+)(?::(\d{2,5}))?$/i) || [], ip = hote && await adresseIp(hote, ctx);
  if (ip) { const l = await steam(`\\gameaddr\\${ip}`, env, ctx), exact = l.filter(s => s.id === `${ip}:${port || 28015}`); if (l.length) return exact.length ? exact : l; }
  // Steam ne dit pas s'il tient compte des majuscules : on essaie les écritures courantes.
  const nom = t.replace(/[\\*]/g, ' ').trim();
  for (const v of new Set([nom, nom.toUpperCase(), nom.replace(/(^|\s)\S/g, c => c.toUpperCase())])) { const l = await steam(`\\name_match\\*${v}*`, env, ctx); if (l.length) return l.sort((a, b) => b.joueurs - a.joueurs).slice(0, 20); }
  return [];
}

async function unServeur(id, env, ctx) {
  if (id.includes(':')) {
    if (!env.STEAM_KEY) throw new Erreur(503, PAS_DE_CLE);
    // Steam ne liste que les serveurs allumés : absent veut dire hors ligne.
    return (await steam(`\\gameaddr\\${id.split(':')[0]}`, env, ctx)).find(s => s.id === id) || { id, statut: 'offline', joueurs: 0 };
  }
  if (!env.BATTLEMETRICS_TOKEN) throw new Erreur(400, "Ce site ne lit pas les numéros BattleMetrics. Entre l'adresse du serveur ou son nom.");
  const j = await battlemetrics(`${BM}/${id}`, env, ctx, 55).catch(e => { throw e.statut === 404 ? new Erreur(404, 'Aucun serveur ne porte cet identifiant.') : e; });
  if (j.data?.relationships?.game?.data?.id !== 'rust') throw new Erreur(404, "Cet identifiant n'est pas celui d'un serveur Rust.");
  return normaliser(j.data);
}
const PAS_DE_CLE = "La recherche de serveurs n'est pas encore activée sur ce site.";
async function trouver(t, env, ctx) {
  const id = t.match(/^(?:https?:\/\/)?(?:www\.)?battlemetrics\.com\/servers\/rust\/(\d+)/i)?.[1] || (/^\d{1,12}$/.test(t) ? t : null);
  if (id) return [await unServeur(id, env, ctx)];
  const adresse = t.replace(/^(client\.)?connect\s+/i, '');
  if (!env.BATTLEMETRICS_TOKEN) { if (!env.STEAM_KEY) throw new Erreur(503, PAS_DE_CLE); return trouverSteam(adresse, env, ctx); }
  const j = await battlemetrics(`${BM}?${new URLSearchParams({ 'filter[game]': 'rust', 'filter[search]': /^[\w.-]+:\d+$/.test(adresse) ? `"${adresse}"` : adresse, 'page[size]': '15' })}`, env, ctx, 55);
  const l = (j.data || []).map(normaliser), exact = l.filter(s => s.adresse === adresse);
  return exact.length ? exact : l.sort((a, b) => (b.statut === 'online') - (a.statut === 'online') || b.joueurs - a.joueurs);
}

// Noms de RustMaps → fiches de l'appli. Le reste (puits, lacs, rochers) n'a pas de fiche.
const RM = { 'gas station': 'gas-station', supermarket: 'supermarket', warehouse: 'mining-outpost', lighthouse: 'lighthouse', 'small harbor': 'harbor', 'large harbor': 'harbor', airfield: 'airfield', junkyard: 'junkyard', 'launch site': 'launch-site', 'military tunnels': 'military-tunnel', powerplant: 'power-plant', trainyard: 'train-yard', 'water treatment': 'water-treatment', 'sphere tank': 'dome', 'bandit town': 'bandit-camp', 'sewer branch': 'sewer-branch', 'satellite dish': 'satellite', outpost: 'outpost', excavator: 'excavator', 'sulfur quarry': 'sulfur-quarry', 'stone quarry': 'stone-quarry', 'hqm quarry': 'hqm-quarry', 'large oilrig': 'large-oil-rig', 'small oilrig': 'oil-rig', 'fishing village': 'fishing-village', ranch: 'ranch', 'large barn': 'barn', 'tunnel entrance': 'tunnel-entrance', 'underwater lab': 'underwater-lab', 'military base': 'desert-base', 'arctic research base': 'arctic-base', 'nuclear missile silo': 'missile-silo', 'ferry terminal': 'ferry-terminal', radtown: 'radtown', ziggurat: 'ziggurat', 'apartments complex': 'apartments' };
// Carte par taille et graine, seulement si le propriétaire du site a ajouté une clé RustMaps.
async function carte(taille, graine, env, ctx) {
  if (!env.RUSTMAPS_KEY) throw new Erreur(404, 'Carte automatique indisponible.');
  const j = await (await lire(`https://api.rustmaps.com/v4/maps/${taille}/${graine}`, 86400, ctx, { 'x-api-key': env.RUSTMAPS_KEY }).catch(e => { throw e.statut === 404 ? new Erreur(404, "RustMaps n'a pas encore cette carte. Demande-la sur rustmaps.com, puis reviens.") : e; })).json(), d = j.data;
  if (!d?.imageUrl) throw new Erreur(502, 'RustMaps a envoyé une réponse illisible.');
  return { taille: d.size, image: d.rawImageUrl || d.imageUrl, lieux: (d.monuments || []).map(m => [RM[String(m.type).toLowerCase().replace(/ [a-e]$/, '')], n(m.coordinates?.x), n(m.coordinates?.y)]).filter(m => m[0] && m[1] !== null && m[2] !== null) };
}

// Dernière mise à jour officielle, lue dans le flux de Facepunch.
async function version(ctx) {
  const t = await (await lire('https://rust.facepunch.com/rss/news', 3600, ctx)).text(), i = t.split('<item>').slice(1).find(x => /<link>https:\/\/rust\.facepunch\.com\/news\//.test(x));
  const c = k => i?.match(new RegExp(`<${k}>([\\s\\S]*?)</${k}>`))?.[1].replace(/<!\[CDATA\[|\]\]>/g, '').replace(/&amp;/g, '&').replace(/&#39;|&apos;/g, "'").replace(/&quot;/g, '"');
  if (!c('title')) throw new Erreur(502, 'Flux officiel illisible.');
  return { titre: c('title').slice(0, 120), url: c('link'), date: (date(c('pubDate')) || '').slice(0, 10) };
}

/* ---------- Escouade : une salle par code, en direct ---------- */
// Un tableau partagé « clé → valeur ». La salle s'efface après 14 jours sans changement.
const SALLE = { gens: 12, cles: 400, message: 6000, vie: 14 * 864e5 }, CLE = /^[a-z]:[\w-]{1,40}$/;
export class Escouade {
  constructor(ctx) {
    this.ctx = ctx; this.debit = new WeakMap(); this.reveil = 0;
    // Le « p » de présence reçoit sa réponse sans réveiller la salle.
    ctx.setWebSocketAutoResponse(new WebSocketRequestResponsePair('p', 'p'));
    ctx.blockConcurrencyWhile(async () => { this.doc = await ctx.storage.list(); });
  }
  gens(sauf) { return this.ctx.getWebSockets().filter(w => w !== sauf).map(w => w.deserializeAttachment()).sort((a, b) => a.a - b.a); }
  dire(x, sauf) { const s = JSON.stringify(x); for (const w of this.ctx.getWebSockets()) if (w !== sauf) try { w.send(s); } catch { /* déjà parti */ } }
  async fetch(req) {
    const [client, ws] = Object.values(new WebSocketPair()), neuf = new URL(req.url).searchParams.has('neuf'), la = this.doc.has('salle');
    // Un navigateur ne lit pas le refus d'une connexion : on l'accepte, puis on la ferme avec la raison.
    const refus = neuf && la ? 4009 : !neuf && !la ? 4004 : this.ctx.getWebSockets().length >= SALLE.gens ? 4001 : 0;
    if (refus) { ws.accept(); ws.close(refus); return new Response(null, { status: 101, webSocket: client }); }
    this.ctx.acceptWebSocket(ws);
    const moi = crypto.randomUUID().slice(0, 8); ws.serializeAttachment({ id: moi, nom: 'Joueur', c: 0, a: Date.now() });
    if (!la) this.ecrire('salle', Date.now());
    const doc = Object.fromEntries(this.doc); delete doc.salle; ws.send(JSON.stringify({ t: 'tout', moi, h: Date.now(), doc, gens: this.gens() }));
    return new Response(null, { status: 101, webSocket: client });
  }
  ecrire(k, v) {
    if (v === null) { this.doc.delete(k); this.ctx.storage.delete(k); } else { this.doc.set(k, v); this.ctx.storage.put(k, v); }
    if (Date.now() - this.reveil > 36e5) { this.reveil = Date.now(); this.ctx.storage.setAlarm(this.reveil + SALLE.vie); }
  }
  webSocketMessage(ws, brut) {
    // 15 messages par seconde en moyenne, 40 d'un coup : au-delà, on ignore.
    const la = Date.now(), d = this.debit.get(ws) || { n: 40, t: la }; d.n = Math.min(40, d.n + (la - d.t) * .015); d.t = la; this.debit.set(ws, d);
    if (d.n < 1 || typeof brut !== 'string' || brut.length > SALLE.message) return; d.n--;
    let m; try { m = JSON.parse(brut); } catch { return; }
    const moi = ws.deserializeAttachment(), q = moi.id;
    if (m?.t === 'moi') { ws.serializeAttachment({ ...moi, nom: String(m.nom || '').trim().slice(0, 20) || 'Joueur', c: Math.abs(m.c | 0) % 8, k: String(m.k || '').slice(0, 60) }); this.dire({ t: 'gens', gens: this.gens() }); }
    else if (m?.t === 'met' && CLE.test(m.k) && (m.v === null || m.v && typeof m.v === 'object' && !Array.isArray(m.v))) {
      if (m.v && !this.doc.has(m.k) && this.doc.size > SALLE.cles) return ws.send('{"t":"plein"}');
      this.ecrire(m.k, m.v); this.dire({ t: 'met', k: m.k, v: m.v, q }, ws);
    } else if (m?.t === 'plus' && CLE.test(m.k) && Number.isFinite(m.n)) {
      // L'addition se fait ici : deux joueurs qui déposent en même temps comptent tous les deux.
      const v = this.doc.get(m.k); if (!Number.isFinite(v?.fait)) return;
      const x = { ...v, fait: Math.max(0, v.fait + m.n) }; this.ecrire(m.k, x); this.dire({ t: 'met', k: m.k, v: x, q });
    } else if ((m?.t === 'vu' || m?.t === 'ping') && [m.x, m.z].every(Number.isFinite)) this.dire({ t: m.t, q, k: String(m.k || '').slice(0, 60), n: String(m.n || '').slice(0, 8), x: Math.round(m.x), z: Math.round(m.z) }, m.t === 'vu' ? ws : null);
  }
  webSocketClose(ws) { this.dire({ t: 'gens', gens: this.gens(ws) }, ws); }
  webSocketError(ws) { this.webSocketClose(ws); }
  async alarm() { if (this.ctx.getWebSockets().length) return this.ctx.storage.setAlarm(Date.now() + SALLE.vie); await this.ctx.storage.deleteAll(); this.doc = new Map(); }
}
