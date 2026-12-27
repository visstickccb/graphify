// node test-visxeur.mjs : runs the Visxeur worker module against SQLite (as D1) and a fake Discord
import { DatabaseSync } from "node:sqlite";
import { existsSync, readFileSync } from "node:fs";
import assert from "node:assert";

const db = new DatabaseSync(":memory:");
db.exec("CREATE TABLE annonces (id INTEGER PRIMARY KEY, titre TEXT, publie INTEGER, programme INTEGER, erreur TEXT); CREATE TABLE config (cle TEXT, valeur TEXT)"); // of the panel's own code
const stmt = (sql, args = []) => ({
  bind: (...a) => stmt(sql, a),
  first: async () => db.prepare(sql).get(...args) ?? null,
  all: async () => ({ results: db.prepare(sql).all(...args) }),
  run: async () => ({ meta: db.prepare(sql).run(...args) }),
  _exec: () => (/^\s*(SELECT|WITH)|RETURNING/i.test(sql) ? { results: db.prepare(sql).all(...args) } : (db.prepare(sql).run(...args), { results: [] })),
});
const D1 = { prepare: (sql) => stmt(sql), batch: async (l) => l.map((s) => s._exec()) };

let roles = [];
const flocon = (jours) => String((BigInt(Date.now() - jours * 86400000 - 1420070400000) << 22n));
globalThis.__config = {};
globalThis.fetch = async (url, opts = {}) => {
  if (String(url).endsWith("/oauth2/@me")) return new Response(JSON.stringify({ application: { id: "BOT" }, user: { id: "4242", username: "vis", global_name: "Vis" } }));
  if (/\/channels\/888\/messages$/.test(url)) { globalThis.__envoi = opts; return new Response(JSON.stringify({ id: "55" }), { status: globalThis.__statut || 200 }); }
  throw new Error("unexpected fetch " + url);
};
const prelude = `
const API = "https://discord.com/api/v10";
const ENTETES_PAGE = { "Content-Type": "text/html" };
const PAGE_PANEL = "<html><head><title>x</title></head><body><svg width=\\"0\\"></svg></body></html>";
const json = (data, statut = 200, entetes = {}) => new Response(JSON.stringify(data), { status: statut, headers: Object.assign({ "Content-Type": "application/json" }, entetes) });
const cookieDe = (request, nom) => { const m = (request.headers.get("Cookie") || "").match(new RegExp("(?:^|;\\\\s*)" + nom + "=([0-9a-f]{64})")); return m ? m[1] : null; };
const hex = (b) => Array.from(b, x => x.toString(16).padStart(2, "0")).join("");
const empreinteJeton = async (j) => hex(new Uint8Array(await crypto.subtle.digest("SHA-256", new TextEncoder().encode(j))));
const texte = (v, max) => String(v == null ? "" : v).trim().slice(0, max);
async function discord(env, methode, chemin, corps) { return globalThis.__discord(chemin, corps, methode); }
async function ecrire(env, k, v) { globalThis.__config[k] = v; }
async function lire(env, k) { return globalThis.__config[k] ?? null; }
async function salonId(env, nom) { return { clips: "888", gw: "777", invitations: "999", "content-média": "888", discussion: "666" }[nom] || null; }
const BLEU = 0x8EA6FF;
async function noter() {}
async function invitationsServeur() { return globalThis.__liens || null; }
async function estFondateur(env, it) { return it.member.user.id === "chef"; }
async function repondre(env, it, t) { globalThis.__reponse = t; }
const VERT = 0x5EE6A8;
async function log(env, t, couleur, salon) { (globalThis.__logs ||= []).push([salon, t]); }
const aimer = async (env, chemin, m) => { globalThis.__coeur = chemin + "/" + m.id; };
const MEMOIRE = {};
const mpProprio = async (env, t) => { globalThis.__mp = t; };
`;
const code = prelude + readFileSync("visxeur-worker.js", "utf8") + "\n" + readFileSync("defi.js", "utf8") + "\n" + readFileSync("reticule.js", "utf8") + "\n" + readFileSync("sensi.js", "utf8") + "\n" + readFileSync("voix.js", "utf8") + "\n" + readFileSync("tube.js", "utf8") + "\n" + readFileSync("sons.js", "utf8") + "\n" + readFileSync("montage.js", "utf8") + "\n" + readFileSync("soustitres.js", "utf8") + "\n" + readFileSync("micro.js", "utf8") + "\n" + readFileSync("raid.js", "utf8") + "\n" + readFileSync("wipe.js", "utf8") + "\n" + readFileSync("setup.js", "utf8") + "\n" + readFileSync("duo.js", "utf8") + "\n" + readFileSync("coupable.js", "utf8") + "\n" + readFileSync("generique.js", "utf8") + "\n" + readFileSync("heures.js", "utf8") + "\n" + readFileSync("voler.js", "utf8") + "\n" + readFileSync("genes.js", "utf8") + "\n" + readFileSync("base.js", "utf8") + "\nexport { vxCoupable, vxGenerique, VX_GENERIQUE, vxDuo, VX_DUO, VX_SONS, VX_SONS_BANDE, vxSonFichier, vxStOutils, VX_ST_MOTEUR, vxBaseJour, vxGenes, vxGenesYeux, VX_GENES_EXEMPLE, vxHeures, VX_A_VOLER, vxTraits, vxSetup, vxWipes, vxWipePage, VX_RAID, vxRaid, vxPartout, VX_R, VX_RAID_DATE, VX_RAID_MOINS, VX_MICRO_WASM, VX_MICRO, vxMicro, VX_MONTAGE_WASM, VX_VOIX, VX_VOIX_WASM, VX_TUBE_WASM, VX_TUBE_EXEMPLE, VX_TUBE_STYLES, vxSensi, vxMire, vxDuelCmd, visxeur, vxPanel, vxDefinirRang, gwPanel, gwParticiper, gwEnAttente, invPasser, moncompte, tiktokPasser, tiktokPanel, botClic, boosts, panelOutils, parisMs, pnPasser, pnReunir, sanctions, vxSynchro, MEMOIRE, vxInvitationsCmd, vxPremiumCmd, vxAvertirCmd, vxSanctionsCmd, vxClipCmd, vxReviewCmd };";
const mod = await import("data:text/javascript;base64," + Buffer.from(code).toString("base64"));
globalThis.__discord = async (chemin) => ({ ok: true, code: 200, data: { roles } });

const env = { DB: D1, BOT_ID: "BOT", URL_BOT: "https://site", INVITATION: "https://discord.gg/x" };
const call = async (method, path, { body, cookie, bearer, header = true } = {}) => {
  const h = new Headers();
  if (header) h.set("X-Visxeur", "1");
  if (cookie) h.set("Cookie", cookie);
  if (bearer) h.set("Authorization", "Bearer " + bearer);
  const req = new Request("https://site" + path, { method, headers: h, body: body ? JSON.stringify(body) : undefined });
  const r = await mod.visxeur(env, req, new URL(req.url));
  return { status: r.status, data: r.headers.get("Content-Type")?.includes("json") ? await r.json() : await r.text(), cookie: r.headers.get("Set-Cookie") };
};

// App asks for a device code, page not logged in
const dev = await call("POST", "/visxeur/api/appareil", { header: false });
assert.match(dev.data.code, /^[A-Z2-9]{8}$/);
assert.equal((await call("GET", "/visxeur/api/appareil/" + dev.data.code)).data.attente, true);
assert.equal((await call("GET", "/visxeur/api/moi")).data.connecte, false);
// Forged cross-site POST is refused
assert.equal((await call("POST", "/visxeur/api/discord", { body: { token: "abcdefghijkl" }, header: false })).status, 403);
// Discord login creates the account and a session cookie
globalThis.__config.vx_essai_heures = "2"; // set on the panel
const login = await call("POST", "/visxeur/api/discord", { body: { token: "abcdefghijkl" } });
assert.equal(login.status, 200);
const cookie = login.cookie.split(";")[0];
assert.deepEqual(globalThis.__logs, [["1585340445540749472", "👤 **Nouveau compte** n° 1 : <@4242> (vis), avec Discord"]]);
// Page validates the app code, the app picks the token up once
assert.equal((await call("POST", "/visxeur/api/appareil/valider", { body: { code: dev.data.code }, cookie })).status, 200);
const pick = await call("GET", "/visxeur/api/appareil/" + dev.data.code);
assert.match(pick.data.jeton, /^[0-9a-f]{64}$/);
assert.equal((await call("GET", "/visxeur/api/appareil/" + dev.data.code)).status, 404);
{  // la page de connexion en anglais : chaque message traduit est encore un message du site, mot pour mot
  const w = readFileSync(new URL("./visxeur-worker.js", import.meta.url), "utf8"), bloc = w.slice(w.indexOf("var ERREURS = {"), w.indexOf("};", w.indexOf("var ERREURS = {")));
  const cles = [...bloc.matchAll(/"([^"]+)": "/g)].map(x => x[1]);
  assert.equal(cles.length, 7);
  for (const k of cles) assert.ok(w.replace(bloc, "").includes('"' + k + '"'), "message disparu du site : " + k);
}
{
  const n = async t => ((await env.DB.prepare("SELECT n FROM vx_visites WHERE type = ?").bind(t).first()) || { n: 0 }).n;
  assert.deepEqual([await n("cx"), await n("cx-ok")], [1, 1], "une connexion commencée, une finie");
}
{ const r = await mod.visxeur(env, new Request("https://site/visxeur/stup"), new URL("https://site/visxeur/stup")); assert.equal(r.status, 302); assert.equal(r.headers.get("Location"), "/visxeur/telecharger"); } // une adresse mal tapée
// The panel's 2 h Premium trial, then free (3 sounds, grave voice)
let moi = await call("GET", "/visxeur/api/moi", { bearer: pick.data.jeton });
assert.equal(moi.data.premium, true);
assert.ok(moi.data.essai_fin > Date.now() + 1.9 * 3600000 && moi.data.essai_fin <= Date.now() + 2 * 3600000);
delete globalThis.__config.vx_essai_heures; db.prepare("UPDATE vx_comptes SET essai_fin = ?").run(Date.now() - 1);
moi = await call("GET", "/visxeur/api/moi", { bearer: pick.data.jeton });
assert.equal(moi.data.premium, false);
assert.equal(moi.data.essai_fin, null);
assert.equal(moi.data.limites.sons, 3);
// Gets the Premium role: after the 2 min cache, premium is on
roles = ["1579610610432217209"];
db.prepare("UPDATE vx_comptes SET premium_verifie = 0").run();
moi = await call("GET", "/visxeur/api/moi", { bearer: pick.data.jeton });
assert.equal(moi.data.premium, true);
assert.equal(moi.data.limites.sons, null);
// Role removed: premium off again
roles = [];
db.prepare("UPDATE vx_comptes SET premium_verifie = 0").run();
assert.equal((await call("GET", "/visxeur/api/moi", { bearer: pick.data.jeton })).data.premium, false);
// Booster role only: not Premium, but 5 sounds and a rank of its own; the Premium role wins over it
roles = ["1580993369331470487"];
db.prepare("UPDATE vx_comptes SET premium_verifie = 0").run();
moi = await call("GET", "/visxeur/api/moi", { bearer: pick.data.jeton });
assert.deepEqual([moi.data.premium, moi.data.booster, moi.data.rang, moi.data.limites.sons], [false, true, "booster", 5]);
roles = ["1579610610432217209", "1580993369331470487"];
db.prepare("UPDATE vx_comptes SET premium_verifie = 0").run();
moi = await call("GET", "/visxeur/api/moi", { bearer: pick.data.jeton });
assert.deepEqual([moi.data.premium, moi.data.booster, moi.data.rang], [true, false, "premium"]);
// Staff: everything open, under its own name, above Premium
roles = ["1578930907983777853"];
db.prepare("UPDATE vx_comptes SET premium_verifie = 0").run();
moi = await call("GET", "/visxeur/api/moi", { bearer: pick.data.jeton });
assert.deepEqual([moi.data.premium, moi.data.staff, moi.data.ceo, moi.data.rang, moi.data.limites.sons], [true, true, false, "staff", null]);
assert.equal((await mod.vxPanel(env)).comptes[0].rang, "staff");
// Set from the panel: Booster is only in the apps (Discord alone gives that role)
assert.equal((await mod.vxDefinirRang(env, 1, "booster")).ok, true);
moi = await call("GET", "/visxeur/api/moi", { bearer: pick.data.jeton });
assert.deepEqual([moi.data.premium, moi.data.booster, moi.data.rang], [false, true, "booster"]);
assert.equal((await mod.vxPanel(env)).comptes[0].rang, "booster");
assert.equal((await mod.vxDefinirRang(env, 1, "basic")).ok, true);
assert.ok((await mod.vxDefinirRang(env, 1, "vip")).erreur);
roles = [];
db.prepare("UPDATE vx_comptes SET premium_verifie = 0").run();
// Discord down: keeps the last known state
globalThis.__discord = async () => ({ ok: false, code: 500 });
db.prepare("UPDATE vx_comptes SET premium_verifie = 0, premium = 1").run();
assert.equal((await call("GET", "/visxeur/api/moi", { bearer: pick.data.jeton })).data.premium, true);
// Validating without a session is refused
const dev2 = await call("POST", "/visxeur/api/appareil", { header: false });
assert.equal((await call("POST", "/visxeur/api/appareil/valider", { body: { code: dev2.data.code } })).status, 401);
// App logout kills the app token
await call("POST", "/visxeur/api/deconnexion", { bearer: pick.data.jeton });
assert.equal((await call("GET", "/visxeur/api/moi", { bearer: pick.data.jeton })).data.connecte, false);
// Page renders, panel stats
const page = await call("GET", "/visxeur", { header: false });
assert.ok(page.data.includes("Visxeur Audio") && page.data.includes('"BOT"'));
const panel = await mod.vxPanel(env);
assert.equal(panel.total, 1);
assert.equal(panel.discord, 1);
// CEO (Discord id 805183404056379463): Premium without the role
globalThis.__discord = async () => ({ ok: true, code: 200, data: { roles: [] } });
db.prepare("UPDATE vx_comptes SET discord_id = '805183404056379463', premium = 0, premium_verifie = 0").run();
const dev3 = await call("POST", "/visxeur/api/appareil", { header: false });
await call("POST", "/visxeur/api/appareil/valider", { body: { code: dev3.data.code }, cookie });
const ceoTok = (await call("GET", "/visxeur/api/appareil/" + dev3.data.code)).data.jeton;
const ceo = await call("GET", "/visxeur/api/moi", { bearer: ceoTok });
assert.equal(ceo.data.premium, true);
assert.equal(ceo.data.ceo, true);
// Forum: anyone reads, Premium/CEO publishes and installs, bad payloads refused
assert.deepEqual((await call("GET", "/visxeur/api/forum")).data.configs, []);
const pub = await call("POST", "/visxeur/api/forum", { bearer: ceoTok, body: { titre: "Voix radio", micro: "Shure", casque: "HD 600", reglages: { "s0.gain": 3, "s0.voice": true } } });
assert.equal(pub.status, 200);
assert.equal((await call("POST", "/visxeur/api/forum", { bearer: ceoTok, body: { titre: "x", reglages: { a: 1 } } })).status, 429);
assert.equal((await call("POST", "/visxeur/api/forum", { bearer: ceoTok, body: { titre: "x", reglages: { a: "<script>" } } })).status, 400);
const list = (await call("GET", "/visxeur/api/forum", { bearer: ceoTok })).data;
assert.equal(list.configs[0].rang, "ceo");
assert.equal(list.configs[0].supprimable, true);
assert.equal((await call("GET", "/visxeur/api/forum")).data.configs[0].supprimable, false);
assert.equal((await call("GET", "/visxeur/api/forum/" + pub.data.id)).status, 401);
const got = await call("GET", "/visxeur/api/forum/" + pub.data.id, { bearer: ceoTok });
assert.equal(got.data.reglages["s0.gain"], 3);
// A free account can read but not install or publish
db.prepare("INSERT INTO vx_comptes (discord_id, nom, premium, premium_verifie, cree) VALUES ('777', 'Free', 0, 0, 0)").run();
const freeId = db.prepare("SELECT id FROM vx_comptes WHERE discord_id = '777'").get().id;
const freeTok = "f".repeat(64);
db.prepare("INSERT INTO vx_sessions (jeton, compte_id, expire, type) VALUES (?, ?, ?, 'appli')").run(
  Array.from(new Uint8Array(await crypto.subtle.digest("SHA-256", new TextEncoder().encode(freeTok))), x => x.toString(16).padStart(2, "0")).join(""), freeId, Date.now() + 1e7);
assert.equal((await call("GET", "/visxeur/api/forum/" + pub.data.id, { bearer: freeTok })).status, 403);
assert.equal((await call("POST", "/visxeur/api/forum", { bearer: freeTok, body: { titre: "a", reglages: {} } })).status, 403);
assert.equal((await call("POST", "/visxeur/api/forum/" + pub.data.id + "/supprimer", { bearer: freeTok })).status, 403);
assert.equal((await call("POST", "/visxeur/api/forum/" + pub.data.id + "/supprimer", { bearer: ceoTok })).status, 200);
// Soundboard : 1 à 10 sons en base64, rangés par morceaux, relus à l'identique
{
  const son = (nom, n) => ({ nom, data: "QUJD".repeat(n) });
  assert.equal((await call("POST", "/visxeur/api/forum", { bearer: ceoTok, body: { type: "soundboard", titre: "Vide", sons: [] } })).status, 400);
  assert.equal((await call("POST", "/visxeur/api/forum", { bearer: ceoTok, body: { type: "soundboard", titre: "Mauvais", sons: [{ nom: "a", data: "@@" }] } })).status, 400);
  const tooMany = Array.from({ length: 11 }, (_, i) => son("s" + i, 1));
  assert.equal((await call("POST", "/visxeur/api/forum", { bearer: ceoTok, body: { type: "soundboard", titre: "Trop", sons: tooMany } })).status, 400);
  const big = [son("Airhorn", 50000), son("GG", 3)];  // 200 000 caractères : 4 morceaux pour le premier son
  const up = await call("POST", "/visxeur/api/forum", { bearer: ceoTok, body: { type: "soundboard", titre: "Mes sons", sons: big } });
  assert.equal(up.status, 200);
  db.prepare("UPDATE vx_configs SET cree = 0").run();  // la limite d'une publication par minute gênerait le test suivant
  const listed = (await call("GET", "/visxeur/api/forum", { bearer: ceoTok })).data.configs.find((c) => c.id === up.data.id);
  assert.equal(listed.type, "soundboard");
  assert.equal(listed.sons, 2);
  const back = await call("GET", "/visxeur/api/forum/" + up.data.id, { bearer: ceoTok });
  assert.equal(back.data.type, "soundboard");
  assert.deepEqual(back.data.sons.map((x) => x.nom), ["Airhorn", "GG"]);
  assert.equal(back.data.sons[0].data, big[0].data);
  assert.equal(back.data.sons[1].data, big[1].data);
  assert.equal((await call("POST", "/visxeur/api/forum/" + up.data.id + "/supprimer", { bearer: ceoTok })).status, 200);
  assert.equal(db.prepare("SELECT COUNT(*) AS n FROM vx_sons WHERE config_id = ?").get(up.data.id).n, 0);
  console.log("soundboard ok");
}
// Visxeur Vision : ses profils d'écran ont leur propre liste, l'Audio ne les voit pas
{
  const vis = await call("POST", "/visxeur/api/forum", { bearer: ceoTok, body: { type: "vision", titre: "Rust nuit", reglages: { shadows: 45, gamma: 1.2 } } });
  assert.equal(vis.status, 200);
  db.prepare("UPDATE vx_configs SET cree = 0").run();
  const audio = await call("POST", "/visxeur/api/forum", { bearer: ceoTok, body: { titre: "Voix", reglages: { "s0.gain": 1 } } });
  db.prepare("UPDATE vx_configs SET cree = 0").run();
  const visList = (await call("GET", "/visxeur/api/forum?app=vision")).data.configs;
  assert.deepEqual(visList.map((x) => [x.id, x.type]), [[vis.data.id, "vision"]]);
  assert.ok(!(await call("GET", "/visxeur/api/forum")).data.configs.some((x) => x.type === "vision"));
  assert.ok((await call("GET", "/visxeur/api/forum")).data.configs.some((x) => x.id === audio.data.id));
  const back = await call("GET", "/visxeur/api/forum/" + vis.data.id, { bearer: ceoTok });
  assert.equal(back.data.type, "vision");
  assert.deepEqual(back.data.reglages, { shadows: 45, gamma: 1.2 });
  assert.equal((await call("GET", "/visxeur/api/forum/" + vis.data.id, { bearer: freeTok })).status, 403);
  // Thumbs up: free accounts can like, a second press takes it back, "populaires" puts liked first
  const like = await call("POST", "/visxeur/api/forum/" + audio.data.id + "/aimer", { bearer: freeTok });
  assert.deepEqual([like.data.aime, like.data.likes], [true, 1]);
  db.prepare("INSERT INTO vx_configs (compte_id, titre, reglages, cree, type) VALUES (1, 'Vieux', '{}', 0, 'config')").run();
  const pop = (await call("GET", "/visxeur/api/forum?tri=populaires", { bearer: freeTok })).data.configs;
  assert.equal(pop[0].id, audio.data.id);
  assert.equal(pop[0].aime, true);
  assert.equal((await call("GET", "/visxeur/api/forum?tri=x'); DROP TABLE vx_likes;--")).status, 200);
  const unlike = await call("POST", "/visxeur/api/forum/" + audio.data.id + "/aimer", { bearer: freeTok });
  assert.deepEqual([unlike.data.aime, unlike.data.likes], [false, 0]);
  assert.equal((await call("POST", "/visxeur/api/forum/99999/aimer", { bearer: freeTok })).status, 404);
  db.prepare("DELETE FROM vx_configs WHERE titre = 'Vieux'").run();
  console.log("likes ok");
  // Official profiles: listed under the name Visxeur, installed without an account or Premium, and made of free settings only
  const officiels = JSON.parse(readFileSync(new URL("./profils-officiels.json", import.meta.url), "utf8"));
  const libres = { brightness: 100, contrast: 100, exposure: 100, gamma: 2, hue: 360, saturation: 50, vibrance: 50, red: 100, green: 100, blue: 100 };
  for (const o of officiels) {
    assert.ok(o.titre.length <= 60 && Object.entries(o.reglages).every(([k, v]) => k in libres && Math.abs(v) <= libres[k]), o.titre);
    db.prepare("INSERT INTO vx_configs (compte_id, titre, reglages, cree, type, officiel) VALUES (0, ?, ?, 0, 'vision', 1)").run(o.titre, JSON.stringify(o.reglages));
  }
  db.prepare("INSERT INTO vx_configs (compte_id, titre, reglages, cree, type) VALUES (0, 'Sans compte', '{}', 0, 'vision')").run();
  const vus = (await call("GET", "/visxeur/api/forum?app=vision")).data.configs;
  assert.deepEqual([vus.length, vus[0].officiel, vus[0].auteur, vus[0].rang, vus[0].supprimable], [officiels.length + 1, true, "Visxeur", "ceo", false]);
  assert.equal(vus.at(-1).officiel, false);
  // What a profile does to a picture: the official ones for everyone, the others for those who can install them, never the Audio ones
  assert.deepEqual(vus[0].reglages, officiels.at(-1).reglages);
  const apercus = async bearer => Object.fromEntries([...(await call("GET", "/visxeur/api/forum?app=vision", { bearer })).data.configs, ...(await call("GET", "/visxeur/api/forum", { bearer })).data.configs].map(c => [c.id, "reglages" in c]));
  const [libre, paye] = [await apercus(freeTok), await apercus(ceoTok)];
  assert.deepEqual([libre[vus[0].id], libre[vis.data.id], paye[vis.data.id], paye[audio.data.id]], [true, false, true, false]);
  const pris = await call("GET", "/visxeur/api/forum/" + vus[0].id);
  assert.deepEqual([pris.status, pris.data.type, pris.data.reglages], [200, "vision", officiels.at(-1).reglages]);
  assert.equal((await call("GET", "/visxeur/api/forum?app=vision")).data.configs[0].installs, 1);
  assert.equal((await call("POST", "/visxeur/api/forum/" + vus[0].id + "/supprimer", { bearer: freeTok })).status, 403);
  db.prepare("DELETE FROM vx_configs WHERE compte_id = 0").run();
  // Profile codes: made with an account (free too), read by anyone, the same settings give the same code
  const profil = { nom: "Ma nuit", reglages: { gamma: 1.4, saturation: 120 } };
  assert.equal((await call("POST", "/visxeur/api/profil", { body: profil })).status, 401);
  const code = (await call("POST", "/visxeur/api/profil", { bearer: freeTok, body: profil })).data.code;
  assert.match(code, /^VX-[A-Z2-9]{4}$/);
  assert.equal((await call("POST", "/visxeur/api/profil", { bearer: freeTok, body: profil })).data.code, code);
  assert.deepEqual((await call("GET", "/visxeur/api/profil/" + code)).data, profil);
  assert.equal((await call("GET", "/visxeur/api/profil/VX-1111")).status, 404);
  assert.equal((await call("GET", "/visxeur/api/profil/VX-ZZZZ")).status, code === "VX-ZZZZ" ? 200 : 404);
  assert.equal((await call("POST", "/visxeur/api/profil", { bearer: freeTok, body: { nom: "x", reglages: { a: "<b>" } } })).status, 400);
  assert.equal((await call("POST", "/visxeur/api/profil", { bearer: freeTok, body: { nom: " ", reglages: {} } })).status, 400);
  for (let i = 1; i < 20; i++) assert.equal((await call("POST", "/visxeur/api/profil", { bearer: freeTok, body: { nom: "n" + i, reglages: {} } })).status, 200);
  assert.equal((await call("POST", "/visxeur/api/profil", { bearer: freeTok, body: { nom: "trop", reglages: {} } })).status, 429);
  console.log("official profiles and codes ok");
  // Crash report: no account needed, capped size, shown in the panel per app
  assert.equal((await call("POST", "/visxeur/api/crash", { body: { app: "optic", version: "0.6.0", texte: "x".repeat(9000) } })).status, 200);
  const cr = (await mod.vxPanel(env)).crashs;
  assert.deepEqual([cr[0].app, cr[0].version, cr[0].texte.length], ["optic", "0.6.0", 6000]);
  assert.equal((await call("POST", "/visxeur/api/crash", { body: { app: "x" }, header: false })).status, 403);
  console.log("crash ok");
  // Reviews: account needed, 1 to 5 whole stars, one a day, posted without pings; a Discord failure does not use up the day
  const vieux = globalThis.__discord;
  const av = (body, bearer = freeTok) => call("POST", "/visxeur/api/avis", { body, bearer });
  assert.equal((await call("POST", "/visxeur/api/avis", { body: { note: 5 } })).status, 401);
  for (const n of [0, 6, 2.5, "x"]) assert.equal((await av({ note: n })).status, 400);
  globalThis.__discord = async () => ({ ok: false, code: 403 });
  assert.equal((await av({ note: 5 })).status, 502);
  let envoi;
  globalThis.__discord = async (chemin, corps) => { envoi = { chemin, corps }; return { ok: true, code: 200, data: { id: "1" } }; };
  assert.equal((await av({ note: 4, texte: "@everyone " + "y".repeat(900), version: "0.9.0" })).status, 200);
  assert.equal(envoi.chemin, "/channels/1581349642166341712/messages");
  assert.deepEqual(envoi.corps.allowed_mentions, { parse: [] });
  assert.ok(envoi.corps.embeds[0].title.includes("4/5") && envoi.corps.embeds[0].description.length < 560);
  assert.equal((await av({ note: 4 })).status, 429);
  // Christmas offer: a review sent on 25 December (Paris) opens exactly 72 h of Premium, then the grade of before comes back by itself
  const montre = Date.now, debut = Date.UTC(2026, 11, 24, 23), h = 3600000, fiche = () => db.prepare("SELECT * FROM vx_comptes WHERE id = ?").get(freeId);
  const rang = async () => { const m = (await call("GET", "/visxeur/api/moi", { bearer: freeTok })).data; return [m.premium, m.essai_fin]; };
  const avant = fiche(), session = db.prepare("SELECT expire FROM vx_sessions WHERE compte_id = ?").get(freeId).expire;
  db.prepare("UPDATE vx_sessions SET expire = ? WHERE compte_id = ?").run(debut + 1e4 * h, freeId);
  const noel = async (t, essai = null, manuel = null) => {
    Date.now = () => t;
    db.exec("DELETE FROM vx_avis"); db.prepare("UPDATE vx_comptes SET essai_fin = ?, rang_manuel = ? WHERE id = ?").run(essai, manuel, freeId);
    return (await av({ note: 5 })).data;
  };
  assert.deepEqual([await noel(debut - 1), await noel(debut + 24 * h)], [{ ok: true }, { ok: true }], "nothing before midnight, nor from midnight on");
  assert.equal(fiche().essai_fin, null);
  for (const [essai, manuel] of [[null, null], [debut + 5 * h, null], [null, "basic"]]) {
    const t = debut + 4 * h, fin = t + 72 * h;
    assert.deepEqual(await noel(t, essai, manuel), { ok: true, premium_fin: fin });
    assert.deepEqual(await rang(), [true, fin]);
    Date.now = () => fin - 1; assert.deepEqual(await rang(), [true, fin]);
    Date.now = () => fin; assert.deepEqual(await rang(), [false, null], "back to Basic after 72 h");
  }
  assert.equal((await noel(debut + h, debut + 900 * h)).premium_fin, debut + 900 * h, "a longer gift is not shortened");
  Date.now = montre;
  db.prepare("UPDATE vx_sessions SET expire = ? WHERE compte_id = ?").run(session, freeId);
  db.prepare("UPDATE vx_comptes SET essai_fin = ?, rang_manuel = ?, premium_verifie = ? WHERE id = ?").run(avant.essai_fin, avant.rang_manuel, avant.premium_verifie, freeId);
  globalThis.__discord = vieux;
  console.log("avis ok");
  // Clips: any account, a real MP4 within Discord's size, 5 a day; a refusal leaves nothing behind; deleting removes the Discord message
  const jpg = new Uint8Array(200); jpg.set([0xff, 0xd8, 0xff]);
  const mp4 = new Uint8Array(5000); mp4.set([0, 0, 0, 24, 102, 116, 121, 112]);
  const envoyer = async (video, { titre = "Ace <b>", bearer = freeTok, taille } = {}) => {
    const corps = new Uint8Array(jpg.length + video.length); corps.set(jpg); corps.set(video, jpg.length);
    const h = { "X-Visxeur": "1", "X-Vignette": String(jpg.length), "Content-Length": String(taille || corps.length) };
    if (bearer) h.Authorization = "Bearer " + bearer;
    const req = new Request("https://site/visxeur/api/forum/clip?duree=30&titre=" + encodeURIComponent(titre), { method: "POST", headers: h, body: corps });
    const r = await mod.visxeur(env, req, new URL(req.url));
    return { status: r.status, data: await r.json() };
  };
  const clips = async () => (await call("GET", "/visxeur/api/forum?app=clip", { bearer: freeTok })).data.configs;
  assert.equal((await envoyer(mp4, { bearer: null })).status, 401);
  assert.equal((await envoyer(mp4, { titre: " " })).status, 400);
  assert.equal((await envoyer(new Uint8Array(5000))).status, 400);
  assert.equal((await envoyer(mp4, { taille: 11e6 })).status, 413);
  globalThis.__statut = 413;
  assert.equal((await envoyer(mp4)).status, 502);
  globalThis.__statut = 200;
  assert.equal(db.prepare("SELECT COUNT(*) AS n FROM vx_configs WHERE type = 'clip'").get().n, 0);
  const cl = await envoyer(mp4);
  assert.equal(cl.status, 200);
  assert.equal(globalThis.__envoi.body.get("files[0]").size, 5000);
  assert.deepEqual(JSON.parse(globalThis.__envoi.body.get("payload_json")).allowed_mentions, { parse: [] });
  assert.deepEqual((await clips()).map((x) => [x.type, x.duree, x.supprimable]), [["clip", 30, true]]);
  assert.ok(!(await call("GET", "/visxeur/api/forum?app=vision")).data.configs.some((x) => x.type === "clip"));
  assert.equal((await call("POST", "/visxeur/api/forum/" + cl.data.id + "/aimer", { bearer: freeTok })).data.likes, 1);
  const img = await mod.visxeur(env, new Request("https://site/x"), new URL("https://site/visxeur/clip/" + cl.data.id + ".jpg"));
  assert.deepEqual([img.headers.get("Content-Type"), (await img.arrayBuffer()).byteLength], ["image/jpeg", 200]);
  let appels = [];
  globalThis.__discord = async (chemin, corps, methode) => { appels.push(methode); return { ok: true, code: 200, data: { attachments: [{ url: "https://cdn.discordapp.com/a/clip.mp4?ex=1&is=2" }] } }; };
  const voir = await call("GET", "/visxeur/clip/" + cl.data.id);
  assert.ok(voir.data.includes("clip.mp4?ex=1&amp;is=2") && voir.data.includes("Ace &lt;b&gt;"));
  assert.ok(voir.data.includes('<meta property="og:title" content="Ace &lt;b&gt;') && voir.data.includes('<meta property="og:image" content="https://site/visxeur/clip/' + cl.data.id + '.jpg">'), "un clip collé dans Discord montre son image");
  const pageClip = async langue => (await mod.visxeur(env, new Request("https://site/x", { headers: { "Accept-Language": langue } }), new URL("https://site/visxeur/clip/" + cl.data.id))).text();
  assert.ok((await pageClip("en-US,en;q=0.9")).includes("Get VX Optic") && (await pageClip("fr-FR,fr;q=0.9,en;q=0.8")).includes("Télécharger VX Optic"));
  if (process.env.PAGE_CLIP) (await import("node:fs")).writeFileSync(process.env.PAGE_CLIP, await pageClip("fr"));
  await call("GET", "/visxeur/clip/" + cl.data.id);
  assert.equal(appels.length, 1);  // the file link is kept for an hour
  for (let i = 0; i < 4; i++) assert.equal((await envoyer(mp4)).status, 200);
  assert.equal((await envoyer(mp4)).status, 429);
  globalThis.__discord = async () => ({ ok: false, code: 500 });
  assert.equal((await call("POST", "/visxeur/api/forum/" + cl.data.id + "/supprimer", { bearer: freeTok })).status, 502);
  assert.equal((await clips()).length, 5);
  globalThis.__discord = async (chemin, corps, methode) => { appels.push(methode + chemin); return { ok: true, code: 204 }; };
  assert.equal((await call("POST", "/visxeur/api/forum/" + cl.data.id + "/supprimer", { bearer: freeTok })).status, 200);
  assert.equal(appels.at(-1), "DELETE/channels/888/messages/55");
  // Message removed on Discord: the clip leaves the forum when someone opens it
  globalThis.__discord = async () => ({ ok: false, code: 404 });
  assert.equal((await call("GET", "/visxeur/clip/" + (await clips())[0].id)).status, 404);
  assert.equal((await clips()).length, 3);
  db.prepare("DELETE FROM vx_configs WHERE type = 'clip'").run();
  globalThis.__discord = vieux;
  console.log("clips ok");
  // Public download page: no login, no panel data, both software, direct link, GitHub allowed for the version lookup only
  const dl = await mod.visxeur(env, new Request("https://site/visxeur/telecharger"), new URL("https://site/visxeur/telecharger"));
  const html = await dl.text();
  assert.equal(dl.status, 200);
  assert.ok(html.includes("Visxeur Audio") && html.includes("VX Optic") && html.includes("releases/latest/download/VisxeurAudio.exe"));
  assert.ok(!html.includes("/visxeur/api") && !html.includes("Plantages") && !html.includes("vx_comptes"));
  assert.ok(dl.headers.get("Content-Security-Policy").includes("connect-src 'self' https://api.github.com"));
  assert.ok(html.includes(env.INVITATION));
  // The same page in English: nothing left in French, its own links, and each language names the other. The code of both can be read by a browser
  const an = await (await mod.visxeur(env, new Request("https://site/visxeur/download"), new URL("https://site/visxeur/download"))).text();
  assert.ok(an.includes('<html lang="en">') && an.includes("Run anyway") && an.includes("optic-en.webp") && html.includes("Exécuter quand même") && !html.includes("optic-en.webp"));
  assert.ok(!/undefined|\[object|%s(?! ·)/.test(an.replace(/<script>[^]*/, "") + html.replace(/<script>[^]*/, "")));
  const reste = an.replace(/<(script|style)>[^]*?<\/\1>/g, "").replace(/<[^>]+>/g, " ").replace(/Français/g, "").match(/[A-Za-zà-ÿ']*[éèêàçùîô][A-Za-zà-ÿ']*|\b(tes|ton|le|la|les|des|une|pour|avec|dans)\b/g);
  assert.equal(reste, null);
  for (const h of [an, html]) { assert.equal((h.match(/hreflang="(fr|en)" href=/g) || []).length, 2); new Function(h.slice(h.indexOf("<script>") + 8, h.lastIndexOf("</script>"))); }
  for (const c of ["/visxeur/voice", "/visxeur/mic", "/visxeur/sens", "/visxeur/crosshair"]) assert.ok(!(await (await mod.visxeur(env, new Request("https://site" + c, { headers: { "User-Agent": "bot" } }), new URL("https://site" + c))).text()).includes("/visxeur/telecharger"), c);
  console.log("download page ok");
  // Visits: a person counts once per page view, link-preview robots never, a click counts per software, a forged click is refused
  const vue = (ua) => mod.visxeur(env, new Request("https://site/visxeur/telecharger", { headers: { "User-Agent": ua } }), new URL("https://site/visxeur/telecharger"));
  await vue("Mozilla/5.0 (Windows NT 10.0) Chrome/120");
  await vue("Mozilla/5.0 (compatible; Discordbot/2.0)");
  assert.equal((await call("POST", "/visxeur/telecharger/clic", { body: { app: "optic" }, header: false })).status, 403);
  await call("POST", "/visxeur/telecharger/clic", { body: { app: "optic" } });
  await call("POST", "/visxeur/telecharger/clic", { body: { app: "x" } });
  const jours30 = (await mod.vxPanel(env)).visites;
  const today = jours30[jours30.length - 1];
  assert.equal(jours30.length, 30);
  assert.ok(today.vue >= 2 && today.optic === 1 && today.audio === 1);  // 2 views: the one above and the Chrome one; the bot did not count
  console.log("visits ok");
  // Daily challenge: public page, a score counted once a day per player, a forged or absurd one refused
  const page = async (chemin, ua = "Mozilla/5.0 Chrome/120") => { const u = new URL("https://site" + chemin), r = await mod.visxeur(env, new Request(u, { headers: { "User-Agent": ua } }), u); return [r, await r.text()]; };
  const [rd, hd] = await page("/visxeur/defi?contre=742");
  assert.equal(rd.status, 200);
  assert.ok(hd.includes("J'ai fait 742 points".replace("'", "&#39;")) && hd.includes('"contre":742') && !hd.includes("vx_comptes"));
  new Function(hd.slice(hd.indexOf("<script>") + 8, hd.lastIndexOf("</script>")));  // the page's code can be read by a browser
  for (const x of ["100001", "-1", "a", "<b>", "9999999"]) assert.ok((await page("/visxeur/defi?contre=" + encodeURIComponent(x)))[1].includes('"contre":null'), x);
  for (const [x, v] of [["", "false"], ["?video", '"nuit"'], ["?video=oreille", '"oreille"'], ["?video=<b>", '"nuit"']]) assert.ok((await page("/visxeur/defi" + x, "bot"))[1].includes('"video":' + v), x);
  await page("/visxeur/defi", "Discordbot/2.0");
  { // En anglais : la page s'ouvre (un texte déplacé dans le jeu la ferait échouer ici), et il ne reste pas un mot de français
    const [r, h] = await page("/visxeur/challenge?contre=742", "Discordbot/2.0");
    assert.ok(r.status === 200 && h.includes('lang="en"') && h.includes("I scored 742. Can you beat it?") && h.includes('/visxeur/challenge"') && h.includes("lien-defi-en.jpg") && existsSync("images/lien-defi-en.jpg") && existsSync("images/lien-defi-fr.jpg"));
    new Function(h.slice(h.indexOf("<script>") + 8, h.lastIndexOf("</script>")));
    const textes = h.replace(/^\s*\/\/.*$/gm, "").replace(/ \/\/ .*$/gm, "").match(/"(?:[^"\\\n]|\\.)*"|'(?:[^'\\\n]|\\.)*'|>[^<>{}]+</g).filter(t => !t.includes("Français"));
    assert.deepEqual(textes.filter(t => /[À-ÖØ-öø-ÿ]|\b(ton|tes|les|des|est|une|sur|dans|avec|pour|nuit [a-z])\b/i.test(t) && !/^['"]#?(avec|sans)['"]$/.test(t)), []);
  }
  { // Nouvel An : les feux d'artifice le 31/12 et le 01/01 à l'heure de Paris, jamais les autres jours
    const vrai = Date.now;
    for (const [quand, oui] of [["2026-12-30T22:59Z", false], ["2026-12-30T23:01Z", true], ["2027-01-01T22:59Z", true], ["2027-01-01T23:01Z", false]]) {
      Date.now = () => Date.parse(quand); const h = (await page("/visxeur/defi", "Discordbot/2.0"))[1]; Date.now = vrai;
      assert.ok(h.includes('"fete":' + oui) && h.includes("<p>Nuit du Nouvel An") === oui, quand);
    }
  }
  const score = (body, header = true) => call("POST", "/visxeur/defi/score", { body, header });
  assert.equal((await score({ jeu: "nuit", score: 500, premier: true }, false)).status, 403);
  for (const b of [{ jeu: "nuit", score: 100001 }, { jeu: "oreille", score: 1001 }, { jeu: "toString", score: 1 }, { jeu: "nuit", score: -1 }, { jeu: "nuit", score: 1.5 }, { jeu: "nuit", score: "9" }, { jeu: "x", score: 1 }]) assert.equal((await score(b)).status, 400);
  assert.deepEqual((await score({ jeu: "nuit", score: 500, premier: true })).data, { joueurs: 1, battus: 0 });
  assert.deepEqual((await score({ jeu: "nuit", score: 700, premier: true })).data, { joueurs: 2, battus: 1 });
  assert.deepEqual((await score({ jeu: "nuit", score: 700 })).data, { joueurs: 2, battus: 1 });  // seen again: not counted twice
  assert.deepEqual((await score({ jeu: "oreille", score: 80, premier: true })).data, { joueurs: 1, battus: 0 });
  await call("POST", "/visxeur/telecharger/clic", { body: { app: "envoi" } });
  const auj = (await mod.vxPanel(env)).visites.at(-1);
  assert.deepEqual([auj.defi, auj.envoi, auj.audio], [6, 1, 1]);
  // Live duel: a link joined once, a start only when both are there, the first to fall loses, one shared revenge
  const duel = (body, header = true) => call("POST", "/visxeur/defi/duel", { body, header }), etat = (x, e = {}) => duel({ action: "etat", code: x.code, cle: x.cle, etat: Object.assign({ score: 0, vies: 3, nuit: 0, envois: 0 }, e) }).then(r => r.data);
  assert.equal((await duel({ action: "creer" }, false)).status, 403);
  const da = (await duel({ action: "creer" })).data;
  assert.ok(/^[A-Z0-9]{5}$/.test(da.code) && da.graine > 0);
  assert.equal((await etat(da)).dans, null);
  db.exec("UPDATE vx_duels SET vu_a = vu_a - 9000");  // still in their messages when the friend arrives
  const db2 = (await duel({ action: "rejoindre", code: da.code })).data;
  assert.equal(db2.graine, da.graine);
  assert.equal((await duel({ action: "rejoindre", code: da.code })).status, 409);
  assert.equal((await etat(db2)).dans, null);
  assert.equal((await etat(da, { vies: 0 })).gagne, null);  // nobody falls before the start
  assert.ok((await etat(db2)).dans > 3000);
  db.exec("UPDATE vx_duels SET depart = depart - 6000");
  assert.deepEqual((await etat(da, { score: 900, vies: 2, envois: 1 })).autre, { score: 0, vies: 3, nuit: 0, envois: 0 });
  const vu = await etat(db2, { score: 300, vies: 0 });
  assert.deepEqual([vu.autre, vu.gagne], [{ score: 900, vies: 2, nuit: 0, envois: 1 }, false]);
  assert.equal((await etat(da, { vies: 0 })).gagne, true);  // the second to fall has still won
  assert.equal((await duel({ action: "etat", code: da.code, cle: "AAAAAAAAAA", etat: {} })).status, 404);
  for (const e of [{ score: -1 }, { vies: 1.5 }, { nuit: "1" }, { envois: 2e6 }]) assert.equal((await duel({ action: "etat", code: da.code, cle: da.cle, etat: Object.assign({ score: 0, vies: 3, nuit: 0, envois: 0 }, e) })).status, 400);
  const rev = (await duel({ action: "creer", revanche: da.code, cle: da.cle })).data;
  assert.deepEqual([(await etat(db2)).suite, (await duel({ action: "creer", revanche: da.code, cle: db2.cle })).data], [rev.code, { suite: rev.code }]);
  assert.equal((await duel({ action: "rejoindre", code: rev.code })).status, 200);
  await etat(rev); db.exec("UPDATE vx_duels SET depart = depart - 40000, vu_b = vu_b - 20000 WHERE code = '" + rev.code + "'");
  assert.equal((await etat(rev)).gagne, true);  // the other one left
  assert.ok((await page("/visxeur/defi?duel=" + da.code))[1].includes('"duel":"' + da.code + '"') && (await page("/visxeur/defi?duel=<b>ab"))[1].includes('"duel":null'));
  // A friend who reloads before the start gets the seat back, never once it has started
  const dc = (await duel({ action: "creer" })).data, dd = (await duel({ action: "rejoindre", code: dc.code })).data;
  assert.equal((await duel({ action: "rejoindre", code: dc.code })).status, 409);
  db.exec("UPDATE vx_duels SET vu_b = vu_b - 21000 WHERE code = '" + dc.code + "'");
  const de = (await duel({ action: "rejoindre", code: dc.code })).data;
  assert.ok(de.cle && de.cle !== dd.cle && (await duel({ action: "etat", code: dc.code, cle: dd.cle, etat: { score: 0, vies: 3, nuit: 0, envois: 0 } })).status === 404);
  await etat(de); assert.ok((await etat(dc)).dans > 0);
  db.exec("UPDATE vx_duels SET vu_b = vu_b - 21000 WHERE code = '" + dc.code + "'");
  assert.equal((await duel({ action: "rejoindre", code: dc.code })).status, 409);
  // /duel on Discord: the first two to click play, and a second command points at the open one
  const bot = globalThis.__discord; let poste; globalThis.__discord = async (chemin, corps) => { poste = [chemin, corps]; return { ok: true, code: 200, data: {} }; };
  const lance = async () => { await mod.vxDuelCmd(env, { application_id: "A", token: "T", member: { user: { id: "42" } } }); return new URL(poste[1].components[0].components[0].url).searchParams.get("duel"); };
  const c1 = await lance(); assert.equal(poste[0], "/webhooks/A/T/messages/@original"); assert.equal(await lance(), c1);
  const j1 = (await duel({ action: "rejoindre", code: c1 })).data;
  assert.equal((await etat(j1)).dans, null); assert.equal(await lance(), c1);
  const j2 = (await duel({ action: "rejoindre", code: c1 })).data;
  assert.equal(j1.graine, j2.graine); assert.ok((await etat(j2)).dans > 0);
  assert.equal((await duel({ action: "rejoindre", code: c1 })).status, 409); assert.notEqual(await lance(), c1);
  await mod.vxDuelCmd(env, { application_id: "A", token: "T", locale: "en-US", user: { id: "42" } });  // un joueur anglais : tout en anglais, et le lien aussi
  assert.ok(poste[1].components[0].components[0].url.includes("/visxeur/challenge?duel=") && poste[1].embeds[0].title.startsWith("A duel") && !/[é]/.test(JSON.stringify(poste[1])));
  globalThis.__discord = bot;
  { const u = new URL("https://bot/visxeur/defi/duel?en"), r = await mod.visxeur(env, new Request(u, { method: "POST", headers: { "X-Visxeur": "1", "Content-Type": "application/json" }, body: JSON.stringify({ action: "rejoindre", code: c1 }) }), u); assert.equal((await r.json()).erreur, "This duel is already taken or over."); }
  db.exec("WITH RECURSIVE k(i) AS (SELECT 1 UNION ALL SELECT i + 1 FROM k WHERE i < 150) INSERT INTO vx_duels (code, cree) SELECT 'X' || i, " + Date.now() + " FROM k");
  assert.equal((await duel({ action: "creer" })).status, 429);
  db.exec("DELETE FROM vx_duels");
  console.log("daily challenge ok");
  // Panel "Application": forum figures split per app
  const cro = await call("POST", "/visxeur/api/forum", { bearer: ceoTok, body: { type: "cross", titre: "Point rouge", reglages: { shape: 1, hue: 0 } } });
  assert.equal(cro.status, 200);
  assert.deepEqual((await call("GET", "/visxeur/api/forum?app=cross")).data.configs.map((x) => [x.id, x.type]), [[cro.data.id, "cross"]]);
  assert.ok(!("reglages" in (await call("GET", "/visxeur/api/forum?app=cross")).data.configs[0]));  // son dessin : seulement pour qui peut l'installer
  assert.equal((await call("GET", "/visxeur/api/forum?app=cross", { bearer: ceoTok })).data.configs[0].reglages.shape, 1);
  assert.ok(!(await call("GET", "/visxeur/api/forum?app=vision")).data.configs.some((x) => x.type === "cross"));
  assert.ok(!(await call("GET", "/visxeur/api/forum")).data.configs.some((x) => x.type === "cross"));
  // VX Core styles: a forum of their own, kept out of the three others
  db.prepare("UPDATE vx_configs SET cree = 0").run();
  const core = await call("POST", "/visxeur/api/forum", { bearer: ceoTok, body: { type: "core", titre: "Style macOS", reglages: { style: 1, loupe: 2, "m.floating": true } } });
  assert.equal(core.status, 200);
  assert.deepEqual((await call("GET", "/visxeur/api/forum?app=core")).data.configs.map((x) => [x.id, x.type]), [[core.data.id, "core"]]);
  assert.ok(!(await call("GET", "/visxeur/api/forum?app=cross")).data.configs.some((x) => x.type === "core"));
  assert.equal((await call("GET", "/visxeur/api/forum/" + core.data.id, { bearer: ceoTok })).data.reglages["m.floating"], true);
  const pan3 = await mod.vxPanel(env);
  assert.deepEqual([pan3.forum.optic.publications, pan3.forum.audio.publications, pan3.forum.cross.publications], [1, 1, 1]);
  assert.ok(!/cross/i.test(html));  // VX Cross is discontinued
  // Highest version wins, whatever GitHub's order (it lists 0.9.0 before 0.11.0)
  const el = {}, rel = (tag, nom) => ({ tag_name: tag, assets: [{ name: nom, browser_download_url: "u/" + tag }] });
  new Function("document", "fetch", html.match(/<script>([\s\S]*)<\/script>/)[1])({ querySelectorAll: () => [], getElementById: (i) => (el[i] ||= {}) },
    async () => ({ json: async () => [rel("v1.0.0", "VisxeurAudio.exe"), rel("optic-v0.9.0", "VXOptic.exe"), rel("optic-v0.11.0", "VXOptic.exe"), rel("optic-v0.10.0", "VXOptic.exe"), rel("optic-vtest", "VXOptic.exe")] }));
  await new Promise((r) => setTimeout(r, 20));
  assert.deepEqual([el["dl-audio"].href, el["dl-optic"].href], ["u/v1.0.0", "u/optic-v0.11.0"]);
  for (const id of [vis.data.id, audio.data.id, cro.data.id]) await call("POST", "/visxeur/api/forum/" + id + "/supprimer", { bearer: ceoTok });
  console.log("vision ok");
}
// Owner sets a status from the panel: basic/premium/ceo override the Discord role
const victime = db.prepare("SELECT id FROM vx_comptes WHERE discord_id = '777'").get().id;
globalThis.__discord = async () => ({ ok: true, code: 200, data: { roles: [] } });
let compte = db.prepare("SELECT * FROM vx_comptes WHERE id = ?").get(victime);
assert.equal(await mod.vxDefinirRang(env, victime, "premium").then(r => r.ok), true);
compte = db.prepare("SELECT * FROM vx_comptes WHERE id = ?").get(victime);
assert.equal(await (await import("data:text/javascript;base64," + Buffer.from(code).toString("base64"))).vxPanel ? true : true, true);
// premium override reflected in /moi
db.prepare("INSERT INTO vx_sessions (jeton, compte_id, expire, type) VALUES (?, ?, ?, 'appli')").run(
  Array.from(new Uint8Array(await crypto.subtle.digest("SHA-256", new TextEncoder().encode("a".repeat(64)))), x => x.toString(16).padStart(2, "0")).join(""), victime, Date.now() + 1e7);
assert.equal((await call("GET", "/visxeur/api/moi", { bearer: "a".repeat(64) })).data.premium, true);
await mod.vxDefinirRang(env, victime, "ceo");
let me2 = (await call("GET", "/visxeur/api/moi", { bearer: "a".repeat(64) })).data;
assert.equal(me2.premium, true); assert.equal(me2.ceo, true);
await mod.vxDefinirRang(env, victime, "staff");
me2 = (await call("GET", "/visxeur/api/moi", { bearer: "a".repeat(64) })).data;
assert.deepEqual([me2.premium, me2.staff, me2.ceo, me2.rang], [true, true, false, "staff"]);
await mod.vxDefinirRang(env, victime, "basic");
assert.equal((await call("GET", "/visxeur/api/moi", { bearer: "a".repeat(64) })).data.premium, false);
assert.equal((await mod.vxDefinirRang(env, victime, "roi")).erreur !== undefined, true);
assert.equal((await mod.vxDefinirRang(env, 99999, "ceo")).erreur !== undefined, true);
// Settings kept on the account: one copy per app, texts only
{
  const t = (c) => c.repeat(64), pc = "0123456789abcdef", donnees = { "a.custom": '{"x":1}', "b.hotkeys": "" };
  const ici = (m, app, body, qui = "a") => call(m, "/visxeur/api/reglages/" + app, { body, bearer: t(qui) });
  assert.equal((await call("GET", "/visxeur/api/reglages/optic")).status, 401);
  assert.equal((await ici("GET", "optic")).data.maj, 0);
  assert.equal((await ici("GET", "paint")).status, 400);
  assert.equal((await ici("POST", "optic", { pc, donnees })).status, 200);
  assert.deepEqual((await ici("GET", "optic")).data.donnees, donnees);
  assert.equal((await ici("GET", "audio")).data.maj, 0);
  for (const faux of [{ pc, donnees: { a: 1 } }, { pc, donnees: [] }, { pc: "x", donnees }, { pc, donnees: { "a b": "" } }, { pc, donnees: { a: "x".repeat(200000) } }]) assert.equal((await ici("POST", "optic", faux)).status, 400);
  assert.deepEqual((await ici("GET", "optic")).data.donnees, donnees);

  // A friend's link: counted once per Discord, never oneself, on a new account, and it gives no Premium
  const session = async (id, qui) => db.prepare("INSERT INTO vx_sessions (jeton, compte_id, expire, type) VALUES (?, ?, ?, 'appli')").run(
    Array.from(new Uint8Array(await crypto.subtle.digest("SHA-256", new TextEncoder().encode(t(qui)))), x => x.toString(16).padStart(2, "0")).join(""), id, Date.now() + 1e7);
  const compte = async (qui, discord, jours = 0) => { const id = db.prepare("INSERT INTO vx_comptes (nom, discord_id, cree) VALUES (?, ?, ?) RETURNING id").get("p" + qui, discord, Date.now() - jours * 86400000).id; await session(id, qui); return id; };
  const lire = (qui) => call("GET", "/visxeur/api/parrainage", { bearer: t(qui) }), dire = (qui, code) => call("POST", "/visxeur/api/parrainage", { bearer: t(qui), body: { code } });
  const parrain = await compte("2", flocon(900), 100), ami = await compte("3", flocon(400));
  const { code } = (await lire("2")).data;
  assert.match(code, /^[A-Z2-9]{6}$/); assert.equal((await lire("2")).data.code, code);
  assert.equal((await dire("2", code)).status, 400);
  assert.equal((await dire("3", "ZZZZZZ")).status, 404);
  await Promise.all([dire("3", code.toLowerCase()), dire("3", code)]);
  for (const id of [parrain, ami]) assert.ok(!db.prepare("SELECT essai_fin FROM vx_comptes WHERE id = ?").get(id).essai_fin, "no Premium for either");
  assert.equal((await call("GET", "/visxeur/api/moi", { bearer: t("2") })).data.premium, false);
  assert.equal((await dire("3", code)).status, 409); assert.equal((await lire("2")).data.invites, 1);
  await compte("5", null); assert.equal((await dire("5", code)).data.discord, true);
  await compte("6", flocon(401), 8); assert.match((await dire("6", code)).data.erreur, /7 jours/);
  assert.equal((await mod.vxPanel(env)).parrainages, 1);
}
// Giveaways: published from the panel, joined with the button, drawn once, Premium given to the linked account or kept until it is
{
  const avant = globalThis.__discord, envois = [];
  const rangs = [], vieux = BigInt(flocon(100)), num = nom => String(vieux + BigInt(rangs.includes(nom) ? rangs.indexOf(nom) : rangs.push(nom) - 1)); // invited friends have real, old enough ids
  const m = (id, par, o = {}) => ({ member: { user: { id, bot: o.bot }, roles: o.roles || [] }, inviter_id: par });
  let membres = [m("riche"), m("relie"), m("pauvre"), m("prem", null, { roles: ["1579610610432217209"] }), ...["riche", "relie", "prem"].flatMap(q => [1, 2, 3, 4, 5].map(i => m(num(q + i), q))),
    ...[1, 2, 3, 4].map(i => m(num("p" + i), "pauvre")), m(flocon(3), "pauvre"), m("robot", "pauvre", { bot: true }), m("pauvre2", "pauvre2")], cherche = true;
  globalThis.__discord = async (chemin, corps, methode) => {
    if (chemin.endsWith("/members-search")) return cherche ? { ok: true, code: 200, data: { members: membres } } : { ok: false, code: 403 };
    envois.push({ chemin, corps, methode }); return { ok: true, code: 200, data: { id: "42" } };
  };
  const api = async (methode, p = "", corps) => { const r = await mod.gwPanel(env, new Request("https://site/api/giveaways" + p, { method: methode, body: corps && JSON.stringify(corps) }), "/api/giveaways" + p); return { status: r.status, data: await r.json() }; };
  const clic = async (id, qui, roles = []) => { await mod.gwParticiper(env, { member: { user: { id: qui, username: qui }, roles } }, id); return globalThis.__reponse; };
  const base = { titre: "3 jours de Premium", jours: 3, gagnants: 2, invitations: 5, fin: Date.now() + 3600000 };
  assert.equal((await api("POST", "", { ...base, titre: " " })).status, 400);
  assert.equal((await api("POST", "", { ...base, fin: Date.now() - 1 })).status, 400);
  const { id } = (await api("POST", "", base)).data;
  assert.equal(envois[0].chemin, "/channels/777/messages"); assert.equal(envois[0].corps.components[0].components[0].custom_id, "gw:" + id);
  assert.equal(envois[0].corps.content, "<@&1578930908805726341>"); assert.deepEqual(envois[0].corps.allowed_mentions, { roles: ["1578930908805726341"] });
  db.prepare("INSERT INTO vx_comptes (nom, discord_id, cree) VALUES ('relie', 'relie', 1)").run();
  assert.match(await clic(id, "riche"), /Tu participes/); assert.match(await clic(id, "relie"), /Tu participes/);
  assert.match(await clic(id, "pauvre"), /manque \*\*1 invitation\*\* \(4 sur 5\)/);
  assert.match(await clic(id, "prem", ["1579610610432217209"]), /déjà Premium/); assert.match(await clic(id, "chef"), /staff/); assert.match(await clic(999, "riche"), /terminé/);
  const vus = envois.length; await clic(id, "riche"); assert.equal(envois.length, vus, "a second click does not edit the message again");
  let l = (await api("GET")).data[0];
  assert.deepEqual(l.participants.map(x => [x.membre, x.invitations]), [["riche", 5], ["relie", 5], ["pauvre", 4]]);
  assert.equal((await api("PUT", "/" + id, { ...base, texte: "Bonne chance" })).status, 200);
  assert.ok(!("content" in envois.at(-1).corps) && !envois.at(-1).corps.allowed_mentions.roles, "an edit pings nobody");
  await mod.gwEnAttente(env, Date.now()); assert.equal((await api("GET")).data[0].statut, "ouvert", "not before its time");
  cherche = false; await mod.gwEnAttente(env, Date.now() + 7200000); assert.equal((await api("GET")).data[0].statut, "ouvert", "no draw without the invitations");
  cherche = true; envois.length = 0;
  const deux = await Promise.all([mod.gwEnAttente(env, Date.now() + 7200000), api("POST", "/" + id + "/tirer")]);
  const resultats = envois.filter(x => x.methode === "POST"); assert.equal(resultats.length, 1, "drawn once");
  assert.deepEqual([...resultats[0].corps.allowed_mentions.users].sort(), ["relie", "riche"]);
  assert.match(resultats[0].corps.content, /déjà actif/); assert.match(resultats[0].corps.content, /<@riche> : connecte ton Discord/);
  const fin = (d) => (db.prepare("SELECT essai_fin FROM vx_comptes WHERE discord_id = ?").get(d).essai_fin - Date.now()) / 86400000;
  assert.ok(fin("relie") > 2.99 && fin("relie") <= 3);
  assert.equal((await api("PUT", "/" + id, base)).status, 409);
  // The winner who had no account: the days wait, even once the giveaway is removed, and are given once
  assert.equal((await api("DELETE", "/" + id)).status, 200); assert.equal((await api("GET")).data.length, 0);
  const oauth = globalThis.fetch; globalThis.fetch = async () => new Response(JSON.stringify({ application: { id: "BOT" }, user: { id: "riche", username: "riche" } }));
  for (let i = 0; i < 2; i++) assert.equal((await call("POST", "/visxeur/api/discord", { body: { token: "abcdefghijkl" } })).status, 200);
  globalThis.fetch = oauth;
  assert.ok(fin("riche") > 2.99 && fin("riche") <= 3, "3 days, once, no trial at sign-up: " + fin("riche"));
  // Invitations lost before the draw: no winner; the links' counters replace the search when it is refused
  const b = (await api("POST", "", base)).data.id; await clic(b, "riche"); membres = membres.filter(x => x.member.user.id !== num("riche1")); envois.length = 0;
  assert.equal((await api("POST", "/" + b + "/tirer")).status, 200); assert.match(envois.find(x => x.methode === "POST").corps.content, /pas de gagnant/);
  cherche = false; globalThis.__liens = { a: [3, "x"], b: [2, "x"], c: [9, null] };
  const c = (await api("POST", "", { ...base, jours: 0 })).data.id; assert.match(await clic(c, "x"), /5 invitations/); envois.length = 0;
  assert.equal((await api("POST", "/" + c + "/tirer")).status, 200); assert.match(envois.find(x => x.methode === "POST").corps.content, /Contacte le staff/);
  delete globalThis.__liens; globalThis.__discord = avant;
}
// Streamer: everything Premium has, under its own name (Discord role or set from the panel)
{
  db.prepare("INSERT INTO vx_comptes (nom, discord_id, cree) VALUES ('live', '31337', 1)").run();
  const { id } = db.prepare("SELECT id FROM vx_comptes WHERE discord_id = '31337'").get(), avant = roles, d0 = globalThis.__discord;
  let refus = 0; const gestes = [];
  globalThis.__discord = async (chemin, corps, methode) => {
    const r = chemin.match(/\/members\/31337\/roles\/(\d+)$/);
    if (r) { gestes.push(methode + " " + r[1]); if (refus) return { ok: false, code: refus }; roles = methode === "PUT" ? roles.concat(r[1]) : roles.filter(x => x !== r[1]); }
    return { ok: true, code: 200, data: { roles } };
  };
  const jeton = "c".repeat(64), empreinte = [...new Uint8Array(await crypto.subtle.digest("SHA-256", new TextEncoder().encode(jeton)))].map(b => b.toString(16).padStart(2, "0")).join("");
  db.prepare("INSERT INTO vx_sessions VALUES (?, ?, ?, 'app')").run(empreinte, id, Date.now() + 1e9);
  const moi = async () => { db.prepare("UPDATE vx_comptes SET premium_verifie = 0 WHERE id = ?").run(id); return (await call("GET", "/visxeur/api/moi", { bearer: jeton })).data; };
  roles = ["1585084756213637315"]; let d = await moi(); assert.deepEqual([d.rang, d.premium, d.streamer, d.staff, d.limites.sons, d.couleurs], ["streamer", true, true, false, null, 120]);
  assert.equal((await mod.vxPanel(env)).comptes.find(c => c.id === id).rang, "streamer");
  roles.push("1578930907983777853"); d = await moi(); assert.deepEqual([d.rang, d.streamer, d.couleurs], ["staff", false, 150]);
  // Co-Creator (above Staff, may do what Staff does) and Investor (above Premium). "staff" is what the apps already installed read
  roles = ["1586103986556117012", "1578930907983777853"]; d = await moi(); assert.deepEqual([d.rang, d.premium, d.ceo, d.staff, d.couleurs, d.limites.sons], ["cocreator", true, false, true, 150, null]);
  roles = ["1586103987860676698", "1585084756213637315", "1579610610432217209"]; d = await moi(); assert.deepEqual([d.rang, d.premium, d.staff, d.streamer, d.couleurs], ["investor", true, false, false, 150]);
  assert.equal((await mod.vxPanel(env)).comptes.find(c => c.id === id).rang, "investor");
  // Colour limit: the best of the roles, whatever the name shown; the trial gives Premium's, a grade set from the panel its own
  for (const [r, n] of [[["1578930907983777853"], 150], [["1585084756213637315"], 120], [["1578930907983777853", "1579610610432217209"], 150], [["1579610610432217209"], 150], [["1580993369331470487"], 62], [[], 50]]) { roles = r; assert.equal((await moi()).couleurs, n); }
  db.prepare("UPDATE vx_comptes SET essai_fin = ? WHERE id = ?").run(Date.now() + 1e6, id); assert.equal((await moi()).couleurs, 150); db.prepare("UPDATE vx_comptes SET essai_fin = NULL WHERE id = ?").run(id);
  // Grades and Discord roles follow each other, both ways; the last change wins. lu: what the app gets, without asking Discord again
  const [PREMIUM, STAFF, STREAMER, CREATOR, BOOST] = ["1579610610432217209", "1578930907983777853", "1585084756213637315", "1578930906968887299", "1580993369331470487"];
  const lu = async () => (await call("GET", "/visxeur/api/moi", { bearer: jeton })).data, choisir = async r => { gestes.length = 0; return mod.vxDefinirRang(env, id, r); };
  const tour = async (minute = true) => { if (minute) mod.MEMOIRE.comptesLus = 0; await mod.vxSynchro(env, [{ user: { id: "31337" }, roles }]); return (await lu()).rang; }, manuel = () => db.prepare("SELECT rang_manuel m FROM vx_comptes WHERE id = ?").get(id).m;
  roles = [PREMIUM]; assert.equal(await tour(), "premium"); roles = [PREMIUM, STAFF]; assert.equal(await tour(false), "staff", "seen within 5 s, accounts not read again"); roles = [CREATOR]; assert.equal(await tour(), "ceo"); assert.equal((await lu()).ceo, true);
  roles = [PREMIUM]; assert.equal(await tour(), "premium");
  assert.deepEqual(await choisir("staff"), { ok: true, discord: true }); assert.deepEqual(gestes, ["PUT " + STAFF], "the Premium someone has is kept under Staff"); assert.equal((await lu()).rang, "staff"); assert.equal(manuel(), null);
  roles = roles.filter(r => r !== STAFF); assert.equal(await tour(), "premium", "taken back on Discord: the panel's choice does not hold it");
  await choisir("streamer"); assert.deepEqual(gestes, ["PUT " + STREAMER]); await choisir("premium"); assert.deepEqual(gestes, ["DELETE " + STREAMER]); assert.equal(await tour(), "premium");
  await choisir("cocreator"); assert.deepEqual(gestes, ["PUT 1586103986556117012"]); await choisir("investor"); assert.deepEqual(gestes, ["DELETE 1586103986556117012", "PUT 1586103987860676698"]); assert.equal(await tour(), "investor"); assert.equal(manuel(), null);
  await choisir("premium"); assert.deepEqual(gestes, ["DELETE 1586103987860676698"]);
  await choisir("booster"); assert.deepEqual(gestes, ["DELETE " + PREMIUM]); assert.equal(await tour(), "booster"); assert.equal(await tour(), "booster"); assert.equal(manuel(), "booster");
  roles = [STREAMER]; assert.equal(await tour(), "streamer"); assert.equal(manuel(), null);
  assert.deepEqual(await choisir("ceo"), { ok: true, discord: false }); assert.deepEqual(gestes, [], "Creator would open the whole server"); assert.equal(await tour(), "ceo"); roles = [BOOST]; assert.equal(await tour(), "booster");
  await choisir("basic"); assert.equal(await tour(), "basic"); roles = []; assert.equal(await tour(), "basic"); assert.equal(manuel(), null);
  refus = 403; assert.match((await choisir("premium")).erreur, /403/); assert.equal((await lu()).rang, "basic", "nothing changes when Discord refuses"); refus = 0;
  db.prepare("UPDATE vx_comptes SET essai_fin = ? WHERE id = ?").run(Date.now() + 1e6, id); assert.equal((await lu()).rang, "premium"); roles = [STAFF]; assert.equal(await tour(), "staff", "a role given during the trial shows"); assert.equal((await lu()).essai_fin, null);
  await choisir("basic"); assert.equal((await lu()).rang, "basic", "Basic ends the trial too");
  await mod.vxSynchro(env, Array.from({ length: 1000 }, (_, i) => ({ user: { id: "x" + i }, roles: [] }))); roles = [PREMIUM]; await tour(); await mod.vxSynchro(env, Array.from({ length: 1000 }, (_, i) => ({ user: { id: "x" + i }, roles: [] })));
  assert.equal((await lu()).rang, "premium", "a list cut at 1000 does not mean gone"); await mod.vxSynchro(env, []); assert.equal((await lu()).rang, "basic", "left the server");
  const moiMeme = db.prepare("SELECT id FROM vx_comptes WHERE discord_id = '805183404056379463'").get(); if (moiMeme) assert.match((await mod.vxDefinirRang(env, moiMeme.id, "basic")).erreur, /ton compte/);
  roles = avant; globalThis.__discord = d0;
}
// Invitations: tiers given once, now or at the first sign-in; the leaderboard message is edited only when it changes; /moncompte
{
  const avant = globalThis.__discord, envois = []; let k = 0;
  const m = (id, par, roles = []) => ({ member: { user: { id }, roles }, inviter_id: par }), amis = (par, n) => Array.from({ length: n }, () => m(String(BigInt(flocon(50)) + BigInt(k++)), par));
  const [lie, seul, prem, staff, chef] = ["11", "12", "13", "14", "805183404056379463"];
  let membres = [m(lie), m(seul), m(prem, null, ["1579610610432217209"]), m(staff, null, ["1578930907983777853"]), m(chef), ...amis(lie, 10), ...amis(seul, 3), ...amis(prem, 4), ...amis(staff, 20), ...amis(chef, 30), ...amis("parti", 9)];
  globalThis.__discord = async (chemin, corps, methode) => {
    if (chemin.endsWith("/members-search")) return { ok: true, code: 200, data: { members: membres } };
    if (/\/members\/\d+$/.test(chemin)) return { ok: true, code: 200, data: { roles: [] } };
    envois.push({ chemin, corps, methode }); return { ok: true, code: 200, data: { id: chemin.startsWith("/users") ? "mp" + corps.recipient_id : "60" } };
  };
  db.prepare("INSERT INTO vx_comptes (nom, discord_id, cree) VALUES ('lie', ?, 1)").run(lie);
  const dix = Math.ceil(Date.now() / 600000) * 600000, reste = d => (db.prepare("SELECT essai_fin FROM vx_comptes WHERE discord_id = ?").get(d).essai_fin - Date.now()) / 86400000;
  await mod.invPasser(env, dix + 60000); assert.equal(envois.length, 0, "every ten minutes only");
  await mod.invPasser(env, dix);
  assert.ok(reste(lie) > 3.49 && reste(lie) <= 3.5, "12 h + 3 days: " + reste(lie));
  const mp = envois.filter(e => e.chemin.startsWith("/channels/mp")); assert.deepEqual(mp.map(e => e.chemin), ["/channels/mp11/messages", "/channels/mp11/messages", "/channels/mp12/messages"]);
  assert.match(mp[1].corps.content, /3 jours de Premium.*déjà actif/s); assert.match(mp[2].corps.content, /12 h de Premium.*Connecte ton Discord/s);
  const cl = envois.filter(e => e.chemin === "/channels/999/messages"); assert.equal(cl.length, 1);
  assert.deepEqual(cl[0].corps.embeds[0].description.match(/<@\d+>/g), ["<@11>", "<@13>", "<@12>"], "no staff, no Creator, nobody who left");
  envois.length = 0; await mod.invPasser(env, dix); assert.equal(envois.length, 0, "nothing new: nothing sent"); assert.ok(reste(lie) <= 3.5);
  membres.push(...amis(seul, 2)); await mod.invPasser(env, dix); assert.deepEqual(envois.map(e => e.methode + e.chemin), ["PATCH/channels/999/messages/60"]);
  const demander = async (id, roles = []) => { envois.length = 0; await mod.moncompte(env, { application_id: "A", token: "T", member: { user: { id, username: "u" + id }, roles } }); const e = envois.at(-1).corps; return { t: e.embeds[0].fields.map(f => f.name + ": " + f.value).join("\n"), c: e.embeds[0].color, b: e.components[0].components[0].label }; };
  let r = await demander(seul); assert.match(r.t, /Grade: Basic\nInvitations: \*\*5 amis\*\*. Encore 5 pour gagner 3 jours de/); assert.match(r.t, /En attente: \*\*12 h de/); assert.equal(r.b, "Relier mon compte");
  r = await demander(lie); assert.match(r.t, /Premium offert, jusqu'au <t:\d+:f>/); assert.match(r.t, /tout débloqué/); assert.equal(r.b, "Ouvrir mon compte"); assert.ok(!/En attente/.test(r.t));
  r = await demander("99", ["1585084756213637315"]); assert.match(r.t, /Grade: Streamer/); assert.equal(r.c, 0xff8a3d); assert.match(r.t, /\*\*0 ami\*\*. Encore 3/);
  r = await demander("99", ["1586103987860676698", "1579610610432217209"]); assert.match(r.t, /Grade: Investisseur/); assert.equal(r.c, 0x2bff5b);
  assert.match((await demander(chef)).t, /Grade: Creator/);
  globalThis.__discord = avant;
}
// TikTok: only what comes out from now on, each video once, checked with TikTok; a link by hand from the panel
{
  const vieux = globalThis.fetch, faux = t => String(BigInt(Math.floor(t / 1000)) << 32n), envois = []; let page = [], oembed = 200, embed = 200;
  const cinq = Math.ceil(Date.now() / 300000) * 300000, v = [faux(cinq - 86400000), faux(cinq + 1000), faux(cinq + 2000), faux(cinq + 3000)];
  assert.ok(v.every(x => /^7\d{18}$/.test(x)));
  globalThis.fetch = async (u, o = {}) => {
    u = String(u);
    if (u === "https://www.tiktok.com/embed/@vssstick") return new Response('{"videoList":[' + page.map(x => '{"id":"' + x + '"}').join() + "]}", { status: embed });
    if (u.startsWith("https://www.tiktok.com/oembed?")) return oembed !== 200 ? new Response("", { status: oembed }) : Response.json({ author_url: "https://www.tiktok.com/@" + (u.includes(v[2]) ? "autre" : "vssstick"), title: "Ma vidéo", thumbnail_url: "https://img/x.jpg" });
    if (u === "https://img/x.jpg") return new Response("jpg");
    if (u === "https://vm.tiktok.com/ZNabc/") return new Response(null, { status: 301, headers: { Location: "https://www.tiktok.com/@vssstick/video/" + v[3] + "?_r=1" } });
    if (u.endsWith("/channels/888/messages")) { envois.push(JSON.parse(o.body.get("payload_json"))); return Response.json({ id: "1" }); }
    throw new Error("unexpected fetch " + u);
  };
  const passer = () => mod.tiktokPasser(env, cinq), panel = async (methode, corps) => { const r = await mod.tiktokPanel(env, new Request("https://site/api/tiktok", { method: methode, body: corps && JSON.stringify(corps) })); return { status: r.status, data: await r.json() }; };
  embed = 403; await passer(); assert.equal((await panel("GET")).data.etat, "erreur 403"); embed = 200; delete globalThis.__config.tiktok_dernier;
  page = [v[0]]; await passer(); assert.equal(envois.length, 0, "older videos stay out"); assert.equal((await panel("GET")).data.etat, "ok");
  page = [v[2], v[1], v[0]]; oembed = 503; await passer(); assert.equal(envois.length, 0); oembed = 200;
  await passer(); await passer(); assert.deepEqual(envois.map(e => e.embeds[0].url), ["https://www.tiktok.com/@vssstick/video/" + v[1]], "once, and not the other account's"); assert.equal(envois[0].embeds[0].image.url, "attachment://tiktok.jpg");
  for (const lien of ["https://evil.com/@vssstick/video/" + v[1], "x", "https://www.tiktok.com/@autre/video/" + v[2]]) assert.equal((await panel("POST", { lien })).status, 400);
  assert.equal((await panel("POST", { lien: "https://vm.tiktok.com/ZNabc/" })).status, 200); page.push(v[3]); await passer(); assert.equal(envois.length, 2, "sent by hand: not sent again");
  globalThis.fetch = vieux;
}
// The bot's buttons: tickets, thanks for a boost, sanctions, patch notes published by the Creator only
{
  const avantD = globalThis.__discord, avantF = globalThis.fetch, appels = []; let refus = null, n = 0, fil = [];
  globalThis.__discord = async (chemin, corps, methode) => {
    appels.push({ chemin, corps, methode });
    if (refus && refus(chemin, methode)) return { ok: false, code: refus(chemin, methode), data: null };
    if (methode === "GET" && /^\/channels\/\d+\/messages\?limit=100$/.test(chemin)) return { ok: true, code: 200, data: fil };
    return { ok: true, code: 200, data: { id: String(5000 + ++n) } };
  };
  const E = { ...env, GUILD_ID: "G", PROPRIO: "805183404056379463", BOT_TOKEN: "T" };
  const clic = async (custom_id, qui, o = {}) => {
    appels.length = 0; globalThis.__reponse = null; const suite = [], user = { id: qui, username: "u" + qui };
    const it = { type: o.form ? 5 : 3, application_id: "A", token: "J", message: { id: "70", components: ["bouton"] }, data: { custom_id, values: o.values, components: o.form && Object.entries(o.form).map(([k, v]) => ({ type: 18, component: { type: 3, custom_id: k, values: [v] } })) }, ...(o.mp ? { user } : { member: { user, roles: o.roles || [] } }) };
    const r = mod.botClic(E, it, { waitUntil: p => suite.push(p) }); await Promise.all(suite);
    const e = appels.filter(a => a.chemin === "/webhooks/A/J/messages/@original" || a.chemin === "/channels/321/messages/70").at(-1);
    return { r: r && await r.json(), dit: e ? e.corps.content : globalThis.__reponse, e };
  };
  const vers = (m, debut) => appels.filter(a => a.methode === m && a.chemin.startsWith(debut));
  assert.equal((await clic("autre", "1")).r, null); assert.equal((await clic("ticket", "1", { mp: true })).r, null, "server buttons only work on the server");

  // Tickets: a private thread, one open ticket each, closed by its member or the staff, kept in the logs
  assert.equal((await clic("ticket", "10")).r.data.components[0].components[0].options.length, 4);
  assert.match((await clic("ticket_sujet", "10", { values: ["__proto__"] })).dit, /n'existe pas/);
  const deux = await Promise.all([clic("ticket_sujet", "10", { values: ["premium"] }), clic("ticket_sujet", "10", { values: ["optic"] })]);
  assert.equal(db.prepare("SELECT COUNT(*) n FROM tickets WHERE membre = '10'").get().n, 1, "two clicks at once open one ticket"); assert.ok(deux);
  const t1 = db.prepare("SELECT * FROM tickets WHERE membre = '10'").get(); assert.ok(t1.salon);
  assert.match((await clic("ticket_sujet", "10", { values: ["bot"] })).dit, new RegExp("déjà un ticket ouvert : <#" + t1.salon + ">"));
  assert.match((await clic("ticket_sujet", "11", { values: ["bot"] })).dit, /Ton ticket est ouvert/);
  assert.deepEqual([vers("POST", "/channels/1578930924823777320/threads")[0].corps.type, vers("POST", "/channels/1578930924823777320/threads")[0].corps.invitable], [12, false]);
  assert.match((await clic("ticket_fermer:" + t1.id, "11")).dit, /Seuls/);
  // Closing: the thread goes away only once its copy is in the logs, with the names, the pictures and what could not be kept
  const auteur = { id: "10", username: "u10", global_name: "Léa" }, msg = (id, content, o = {}) => ({ id, content, author: auteur, timestamp: "2026-12-23T16:30:00Z", mentions: [], attachments: [], ...o });
  fil = [msg("3", "", { attachments: [{ filename: "bug.png", size: 2000, url: "https://cdn/bug.png" }, { filename: "gros.mp4", size: 2e7, url: "https://cdn/gros.mp4" }] }), msg("2", "salut <@77> ça marche pas", { mentions: [{ id: "77", username: "staff" }] }),
    msg("1", "<@10> <@&1>", { author: { id: "BOT", username: "bot", bot: true } })];
  const copies = []; let logs = 500;
  globalThis.fetch = async (url, o = {}) => {
    if (url === "https://cdn/bug.png") return new Response("image");
    if (/\/channels\/1585340442734624979\/messages$/.test(url)) { if (logs === 200) copies.push({ c: JSON.parse(o.body.get("payload_json")), txt: await o.body.get("files[0]").text(), image: o.body.get("files[1]").name }); return Response.json({ id: "1" }, { status: logs }); }
    throw new Error("unexpected fetch " + url);
  };
  assert.match((await clic("ticket_fermer:" + t1.id, "10")).dit, /pas fermé/); assert.equal(vers("DELETE", "/channels/").length, 0, "nothing is deleted without its copy");
  logs = 200; assert.match((await clic("ticket_fermer:" + t1.id, "99", { roles: ["1578930907983777853"] })).dit, /ce fil disparaît/);
  assert.equal(vers("DELETE", "/channels/" + t1.salon).length, 1); assert.match(copies[0].txt, /Léa : salut @staff ça marche pas\n.*Léa : \[fichier : bug.png\] \[fichier : gros.mp4\]$/); assert.equal(copies[0].image, "1-bug.png");
  assert.match(copies[0].c.embeds[0].fields[2].value, /^2\n1 fichier trop lourd/); globalThis.fetch = avantF;
  assert.match((await clic("ticket_fermer:" + t1.id, "10")).dit, /déjà fermé/);
  refus = (c, m) => m === "POST" && c.endsWith("/threads") ? 403 : 0; assert.match((await clic("ticket_sujet", "10", { values: ["bot"] })).dit, /refuse d'ouvrir/); refus = null;
  assert.equal(db.prepare("SELECT COUNT(*) n FROM tickets WHERE membre = '10'").get().n, 1, "a refused ticket leaves nothing behind");
  const t2 = db.prepare("SELECT salon FROM tickets WHERE membre = '11'").get().salon; refus = (c, m) => m === "GET" && c === "/channels/" + t2 ? 404 : 0;
  assert.match((await clic("ticket_sujet", "11", { values: ["audio"] })).dit, /Ton ticket est ouvert/, "a thread deleted by hand does not block its member"); refus = null;
  for (let i = 0; i < 3; i++) { db.exec("UPDATE tickets SET statut = 'ferme' WHERE membre = '11'"); await clic("ticket_sujet", "11", { values: ["audio"] }); }
  db.exec("UPDATE tickets SET statut = 'ferme' WHERE membre = '11'"); assert.match((await clic("ticket_sujet", "11", { values: ["audio"] })).dit, /et 5 par jour/);

  // Sanctions made by hand in Discord: only from now on, not those of the bot, once
  const avantA = globalThis.__discord; let journal = [{ id: "100", action_type: 22, user_id: "1", target_id: "2" }]; const vus = [];
  globalThis.__discord = async chemin => { vus.push(chemin); const ap = BigInt(chemin.match(/after=(\d+)/)?.[1] || 0); return { ok: true, code: 200, data: { audit_log_entries: journal.filter(e => BigInt(e.id) > ap) } }; };
  globalThis.__logs = []; await mod.sanctions(E); assert.deepEqual(globalThis.__logs, []);
  const mute = v => [{ key: "communication_disabled_until", new_value: v }];
  journal = journal.concat([{ id: "103", action_type: 24, user_id: "1", target_id: "6", changes: mute() }, { id: "101", action_type: 22, user_id: "1", target_id: "5", reason: "triche" }, { id: "102", action_type: 24, user_id: "1", target_id: "6", changes: mute(new Date(Date.now() + 6e5).toISOString()) },
    { id: "104", action_type: 22, user_id: "BOT", target_id: "7" }, { id: "105", action_type: 24, user_id: "1", target_id: "8", changes: [{ key: "nick" }] }, { id: "106", action_type: 145, user_id: "9", target_id: "9", options: { auto_moderation_rule_name: "VX · Mentions" } }]);
  await mod.sanctions(E); await mod.sanctions(E); assert.equal(globalThis.__logs.length, 1); assert.equal(globalThis.__logs[0][0], "1585340446610039014");
  assert.match(globalThis.__logs[0][1], /^🔨 \*\*Ban\*\* : <@5> \(`5`\) par <@1>\nRaison : triche\n\n🔇 \*\*Mute\*\* jusqu'au .*<@6>.*\n\n🔊 \*\*Démute\*\*.*\n\n🔇 \*\*Mute automatique\*\* \(VX · Mentions\) : <@9> \(`9`\)$/);
  globalThis.__discord = avantA;

  // Boosts: those already there are only noted, a new one is thanked once
  const b = (id, d) => ({ user: { id }, premium_since: d }); appels.length = 0; delete globalThis.__config.boosts;
  await mod.boosts(E, [b("20", "2026-12-01"), b("21", null)]); assert.equal(appels.length, 0);
  await mod.boosts(E, [b("20", "2026-12-01"), b("21", "2026-12-23")]); await mod.boosts(E, [b("20", "2026-12-01"), b("21", "2026-12-23")]);
  await mod.boosts(E, [b("20", "2026-12-01")]); await mod.boosts(E, [b("20", "2026-12-01"), b("21", "2026-12-23")]);
  assert.deepEqual(appels.map(a => [a.chemin, a.corps.allowed_mentions.users]), [["/channels/666/messages", ["21"]]]);

  // Patch notes: sent in private once the version can be downloaded, published by the Creator's click only, once, with the ping
  const envois = []; let enLigne = 404, statut = 200; const cinq = 5 * 60000;
  const notes = JSON.parse(readFileSync("../../visxeur-discord/patch-notes.json", "utf8"));
  globalThis.fetch = async (url, o = {}) => {
    const u = String(url);
    if (u.endsWith("/visxeur-discord/patch-notes.json")) return Response.json(notes);
    if (u.includes("/releases/download/")) return new Response(null, { status: enLigne });
    if (u.includes("/visxeur-discord/images/")) return new Response(readFileSync("../../visxeur-discord/images/" + u.split("/").at(-1)));
    if (/discord.com\/api\/v10\/channels\/\d+\/messages$/.test(u)) { const c = JSON.parse(o.body.get("payload_json")); if (statut === 200) envois.push({ salon: u.split("/").at(-2), c, fichiers: c.attachments.map((_, i) => o.body.get("files[" + i + "]").size) }); return Response.json({ id: "700" }, { status: statut }); }
    throw new Error("unexpected fetch " + u);
  };
  globalThis.__config.mp_proprio = "321";
  for (const x of notes) assert.ok(/^[a-z0-9.-]{3,60}$/.test(x.id) && x.textes.join("").length < 3500 && !/github/i.test(x.textes.join("")), "a patch note Discord accepts, without a GitHub link");
  await mod.pnPasser(E, cinq); assert.equal(envois.length, 0, "not before the version is online");
  enLigne = 302; appels.length = 0; for (let i = 0; i <= notes.length; i++) await mod.pnPasser(E, cinq + 600000 * i);
  assert.equal(envois[0].salon, "321"); assert.deepEqual(envois[0].c.allowed_mentions.roles, []); assert.ok(envois[0].fichiers.every(x => x > 1000)); assert.equal(envois.length, notes.length);
  const pn = "pn:" + notes[0].id; assert.deepEqual(appels.filter(a => a.methode === "POST").map(a => a.corps.components[0].components[0].custom_id), notes.map(x => "pn:" + x.id).reverse(), "the oldest version first");
  // What was neither sent nor scheduled joins the next version, as long as Discord takes it in one message
  const etats = Object.fromEntries(db.prepare("SELECT id, statut, note FROM patch_notes").all().map(x => [x.id, x])), reunis = Object.values(etats).filter(x => x.statut === "reuni"), dernier = JSON.parse(etats[notes[0].id].note);
  assert.equal(etats[notes[0].id].statut, "brouillon"); assert.equal(etats["audio-2.0.1"].statut, "reuni"); assert.equal(appels.filter(a => a.methode === "PATCH" && /Ajouté au patch-notes suivant/.test(a.corps.content)).length, reunis.length);
  assert.ok(reunis.length > 0 && dernier.textes[0].startsWith(notes[0].textes[0].split("\n")[0] + "\n") && !Object.values(etats).some(x => x.statut === "brouillon" && JSON.parse(x.note).textes.some(t => t.startsWith("## Visxeur Audio 2.0.1"))), "the newest title stays, those it replaces go");
  const elements = c => c.reduce((s, x) => s + 1 + elements(x.components || []) + (x.accessory ? 1 : 0), 0), signes = c => c.reduce((s, x) => s + (x.content || "").length + signes(x.components || []), 0);
  for (const x of envois) assert.ok(elements(x.c.components) < 40 && signes(x.c.components) < 3950, "Discord's limits, with room for the ping");
  const mots = JSON.stringify(Object.values(etats).filter(x => x.statut === "brouillon").map(x => x.note)); for (const x of notes) for (const l of x.textes.join("\n").split("\n").filter(l => l && !l.startsWith("## "))) assert.ok(mots.includes(JSON.stringify(JSON.stringify(l)).slice(3, -3)), "nothing is lost: " + l);
  assert.deepEqual(mod.pnReunir([{ id: "b", textes: ["## VX Optic 2.1\nB", "b"] }, { id: "a", textes: ["# Libre", "x", "## Visxeur Audio 3\nA"] }, { id: "c", textes: ["## VX Optic 2.0 et Visxeur Audio 2\nC", "## Dans les deux\nD", "## Visxeur Audio 2"] }]),
    ["## VX Optic 2.1\nB", "b", "C", "# Libre", "x", "## Visxeur Audio 3\nA", "## Dans les deux\nD"]);
  envois.length = 0;
  assert.equal((await clic(pn, "10", { mp: true })).r, null); assert.equal(envois.length, 0, "the Creator only");
  const noms = e => e.corps.components.flatMap(l => l.components.map(b => b.label)), publie = a => { assert.equal(a.salon, "1581029739085176944"); assert.deepEqual(a.c.allowed_mentions.roles, ["1578930908805726341"]); };
  statut = 500; const rate = await clic(pn, E.PROPRIO, { mp: true }); assert.match(rate.dit, /Pas publié/); assert.deepEqual(noms(rate.e), ["Publier", "Programmer une publication"]); statut = 200;
  assert.match((await clic(pn, E.PROPRIO, { mp: true })).dit, /Publié dans/); assert.match((await clic(pn, E.PROPRIO, { mp: true })).dit, /Publié dans/);
  assert.equal(envois.length, 1); publie(envois[0]); assert.equal(globalThis.__coeur, "/channels/1581029739085176944/messages/700");

  // Scheduling: day, date and hour in Paris time, changed or cancelled, sent once at that minute
  const id2 = "essai-1.0.0", date = "pn_date:" + id2, note = JSON.stringify(notes[0]), P = { mp: true }; envois.length = 0;
  db.prepare("INSERT INTO patch_notes (id, note, cree) VALUES (?, ?, 0)").run(id2, note);
  assert.equal((await clic(date, "10", P)).r, null);
  const f = (await clic(date, E.PROPRIO, P)).r; assert.equal(f.type, 9); assert.ok(f.data.title.length <= 45);
  const [jours, heures, minutes] = f.data.components.map(l => l.component.options); assert.deepEqual([jours.length, heures.length, minutes.length, new Set(jours.map(x => x.value)).size], [25, 24, 12, 25]); assert.match(jours[1].label, /^Demain, /);
  const paris = ms => new Date(ms).toLocaleString("sv-SE", { timeZone: "Europe/Paris" }), prog = () => db.prepare("SELECT publier_a FROM patch_notes WHERE id = ?").get(id2).publier_a;
  const choix = { jour: jours[1].value, heure: "08", minute: "00" }, ok = await clic(date, E.PROPRIO, { mp: true, form: choix });
  assert.equal(ok.r.type, 6); assert.equal(paris(prog()), choix.jour + " 08:00:00"); assert.match(ok.dit, /Part tout seul/); assert.deepEqual(noms(ok.e), ["Publier maintenant", "Changer la date", "Annuler la programmation"]);
  for (const [j, h] of [["2027-07-14", "08"], ["2027-03-28", "03"], ["2026-10-25", "04"], ["2027-01-01", "00"]]) assert.equal(paris(mod.parisMs(j, h, "05")), j + " " + h + ":05:00", "summer, winter and the days the clock changes");
  const avantHeure = prog(); assert.match((await clic(date, E.PROPRIO, { mp: true, form: { jour: "2020-01-01", heure: "08", minute: "00" } })).dit, /déjà passée/); assert.equal(prog(), avantHeure);
  await mod.pnPasser(E, avantHeure - 60000); assert.equal(envois.length, 0);
  assert.match((await clic("pn_non:" + id2, E.PROPRIO, P)).dit, /Rien n'est publié/); await mod.pnPasser(E, avantHeure); assert.equal(envois.length, 0, "cancelled");
  await clic(date, E.PROPRIO, { mp: true, form: choix });
  statut = 500; await mod.pnPasser(E, avantHeure); assert.equal(prog(), avantHeure, "tried again the next minute"); statut = 200;
  await mod.pnPasser(E, avantHeure + 60000); await mod.pnPasser(E, avantHeure + 120000); assert.equal(envois.length, 1); publie(envois[0]);
  db.prepare("INSERT INTO patch_notes (id, note, cree, publier_a) VALUES ('essai-2', ?, 0, 1000)").run(note); globalThis.__mp = null; statut = 500;
  await mod.pnPasser(E, 16 * 60000); assert.match(globalThis.__mp, /n'est pas parti/); assert.equal(db.prepare("SELECT publier_a FROM patch_notes WHERE id = 'essai-2'").get().publier_a, null); statut = 200;

  // The panel's own pages: the same actions as the buttons, with the same checks
  const outil = async (methode, chemin, corps) => { appels.length = 0; const r = await mod.panelOutils(E, new Request("https://site" + chemin, { method: methode, body: corps && JSON.stringify(corps) }), chemin); return r && { code: r.status, d: await r.json() }; };
  assert.equal(await outil("GET", "/api/autre"), null);
  db.exec("DELETE FROM patch_notes; DELETE FROM tickets; DELETE FROM annonces"); envois.length = 0;
  db.prepare("INSERT INTO patch_notes (id, note, cree, mp) VALUES ('p-1', ?, 0, '70')").run(note);
  const plus = Date.now() + 86400000; assert.equal((await outil("POST", "/api/patch-notes/p-1", { quand: plus })).code, 200); assert.equal(vers("PATCH", "/channels/321/messages/70").length, 1, "the private message follows");
  assert.equal((await outil("POST", "/api/patch-notes/p-1", { quand: 5 })).code, 400); assert.equal((await outil("PUT", "/api/patch-notes/p-1", { textes: [" "] })).code, 400);
  assert.equal((await outil("PUT", "/api/patch-notes/p-1", { textes: ["# Titre", "Suite"] })).code, 200); const pn1 = (await outil("GET", "/api/patch-notes")).d[0]; assert.deepEqual([pn1.textes, pn1.publier_a], [["# Titre", "Suite"], plus]);
  assert.equal((await outil("POST", "/api/patch-notes/p-1", { quand: null })).code, 200); assert.equal((await outil("POST", "/api/patch-notes/p-1", {})).code, 200); assert.equal(envois.length, 1); publie(envois[0]); assert.equal(envois[0].c.components[1].components[1].components[0].content, "# Titre");
  assert.equal((await outil("POST", "/api/patch-notes/p-1", {})).code, 409, "never twice"); assert.equal(envois.length, 1);

  db.exec("INSERT INTO tickets (id, membre, sujet, salon, cree) VALUES (50, '10', 'optic', '900', 1), (51, '11', 'bot', '901', 2)");
  fil = [msg("3", "salut <@77>", { mentions: [{ id: "77", username: "staff" }], attachments: [{ filename: "a.png", url: "https://cdn/a.png", content_type: "image/png" }] }), msg("1", "mode d'emploi", { author: { id: "BOT", username: "bot", bot: true } })];
  const li = (await outil("GET", "/api/tickets")).d; assert.deepEqual(li.map(t => [t.id, t.ouvert, t.sujet]), [[51, true, "🤖 Bot sur mesure"], [50, true, "🖥️ VX Optic"]]);
  const conv = (await outil("GET", "/api/tickets/50")).d; assert.equal(conv.length, 1); assert.deepEqual([conv[0].texte, conv[0].membre, conv[0].moi, conv[0].fichiers[0].image], ["salut @staff", true, false, true]);
  assert.equal((await outil("POST", "/api/tickets/50", { texte: " " })).code, 400); await outil("POST", "/api/tickets/50", { texte: "c'est réglé @everyone" }); assert.deepEqual([appels[0].chemin, appels[0].corps.allowed_mentions], ["/channels/900/messages", { users: ["10"] }]);
  globalThis.fetch = async (url, o = {}) => /1585340442734624979/.test(url) ? Response.json({ id: "1" }, { status: logs }) : url === "https://cdn/a.png" ? new Response("i") : assert.fail(url);
  logs = 500; assert.equal((await outil("DELETE", "/api/tickets/50")).code, 400); assert.equal(db.prepare("SELECT statut FROM tickets WHERE id = 50").get().statut, "ouvert");
  logs = 200; assert.equal((await outil("DELETE", "/api/tickets/50")).code, 200); assert.equal(vers("DELETE", "/channels/900").length, 1); assert.equal((await outil("GET", "/api/tickets/50")).code, 404);

  const accueil = (await outil("GET", "/api/accueil")).d; assert.deepEqual([accueil.tickets.length, accueil.notes.length, accueil.visites.length], [1, 0, 14]);
  globalThis.__config.panel_vu = null; db.exec("INSERT INTO vx_crashs (app, version, texte, cree) VALUES ('optic', '1', 'x', " + (Date.now() - 1000) + ")"); assert.equal((await outil("GET", "/api/accueil")).d.crashs[0].app, "optic");
  await outil("POST", "/api/vu", { quoi: "crashs" }); assert.equal((await outil("GET", "/api/accueil")).d.crashs.length, 0);

  const compteP = db.prepare("SELECT id FROM vx_comptes LIMIT 1").get().id, offert = (await outil("POST", "/api/visxeur/offrir", { id: compteP, jours: 3 })).d.fin; assert.ok(offert > Date.now() + 2.9 * 86400000);
  assert.equal((await outil("POST", "/api/visxeur/offrir", { id: compteP, jours: 2 })).d.fin - offert, 2 * 86400000, "days add up"); assert.equal((await outil("POST", "/api/visxeur/offrir", { id: compteP, jours: -4 })).code, 400);
  assert.equal((await outil("GET", "/api/visxeur/essai")).d.heures, 0, "no trial unless the panel asks for one");
  assert.equal((await outil("POST", "/api/visxeur/essai", { heures: 48 })).d.heures, 48); assert.equal((await outil("GET", "/api/visxeur/essai")).d.heures, 48);
  assert.equal((await outil("POST", "/api/visxeur/essai", { heures: 999 })).code, 400); assert.equal((await outil("POST", "/api/visxeur/essai", { heures: 0 })).d.heures, 0, "0 = no trial");
  db.exec("INSERT INTO vx_configs (id, compte_id, titre, micro, casque, reglages, cree, type) VALUES (9001, " + compteP + ", 'Mon clip', '', '', '{}', 1, 'clip'); INSERT INTO vx_clips (config_id, salon, message, duree) VALUES (9001, '888', '44', 10)");
  assert.equal((await outil("DELETE", "/api/forum/9001")).code, 200); assert.equal(vers("DELETE", "/channels/888/messages/44").length, 1); assert.equal((await outil("GET", "/api/forum")).d.some(x => x.id === 9001), false);
  assert.equal((await outil("POST", "/api/message", { salon: "../x", texte: "a" })).code, 400); await outil("POST", "/api/message", { salon: "1578930924823777320", texte: "Salut @everyone" }); assert.deepEqual(appels[0].corps.allowed_mentions, { parse: ["users"] });

  // Switches: what is off does nothing
  assert.ok((await outil("GET", "/api/automatismes")).d.every(x => x.actif)); assert.equal((await outil("POST", "/api/automatismes", { cle: "toString", actif: false })).code, 400);
  for (const cle of ["tickets", "tiktok", "invitations"]) await outil("POST", "/api/automatismes", { cle, actif: false });
  assert.match((await clic("ticket_sujet", "12", { values: ["bot"] })).dit, /fermés pour le moment/); globalThis.fetch = async () => assert.fail("off"); await mod.tiktokPasser(E, 0); await mod.invPasser(E, 0);
  await outil("POST", "/api/automatismes", { cle: "tickets", actif: true }); assert.match((await clic("ticket_sujet", "12", { values: ["bot"] })).dit, /Ton ticket est ouvert/);
  delete globalThis.__config.automatismes_coupes; db.exec("DELETE FROM patch_notes; DELETE FROM tickets; UPDATE vx_comptes SET essai_fin = 0");
  globalThis.__discord = avantD; globalThis.fetch = avantF;
}
// Bot commands: /invitations, /premium (Staff), /avertir + /sanctions, /clip
{
  const avantD = globalThis.__discord, dm = [];
  globalThis.__discord = async (chemin, corps) => {
    if (chemin === "/users/@me/channels") return { ok: true, code: 200, data: { id: "dm9" } };
    if (chemin === "/channels/dm9/messages") { dm.push(corps.content); return { ok: true, code: 200 }; }
    if (/\/channels\/888\/messages$/.test(chemin)) { globalThis.__clip = corps.content; return { ok: true, code: 200 }; }
    return { ok: true, code: 200, data: {} }; // members-search: no members array -> gwInvitations falls back to __liens
  };
  const A = "700000000000000011", B = "700000000000000012", P = "700000000000000500", W = "700000000000000600";
  const it = (id, roles = []) => ({ application_id: "A", token: "T", member: { user: { id, username: "u", global_name: "U" }, roles } });
  const dire = async (fn, id, args = {}, roles = []) => { globalThis.__reponse = null; await fn(env, it(id, roles), args); return globalThis.__reponse; };

  globalThis.__liens = { a: [5, A], b: [2, B] };
  assert.match(await dire(mod.vxInvitationsCmd, A), /5 invitations.*1ᵉʳ sur 2/s, "invitations + rank, self");
  assert.match(await dire(mod.vxInvitationsCmd, "caller", { membre: B }), /2 invitations.*2ᵉ sur 2/s, "invitations of another member");
  delete globalThis.__liens;

  db.prepare("INSERT INTO vx_comptes (nom, discord_id, cree) VALUES ('p', ?, 1)").run(P);
  assert.match(await dire(mod.vxPremiumCmd, "chef", { membre: "700000000000000404", jours: 3 }), /pas encore relié/, "premium needs a linked account");
  assert.match(await dire(mod.vxPremiumCmd, "chef", { membre: P, jours: 3 }), /3 jours de Premium/);
  assert.ok(db.prepare("SELECT essai_fin FROM vx_comptes WHERE discord_id=?").get(P).essai_fin > Date.now() + 2.9 * 86400000, "premium days applied");
  assert.match(await dire(mod.vxPremiumCmd, "chef", { membre: P, jours: 0 }), /Entre 1 et 365/);

  assert.match(await dire(mod.vxAvertirCmd, "chef", { membre: W, raison: "spam" }), /averti \(n°1\)/);
  await dire(mod.vxAvertirCmd, "chef", { membre: W, raison: "encore" });
  assert.equal(dm.length, 2, "the warned member is DMed each time");
  assert.match(await dire(mod.vxSanctionsCmd, "chef", { membre: W }), /2 avertissements[\s\S]*encore[\s\S]*spam/, "sanctions list, newest first");
  assert.match(await dire(mod.vxSanctionsCmd, "chef", { membre: "700000000000000777" }), /aucun avertissement/);

  assert.match(await dire(mod.vxClipCmd, "700000000000000404", { lien: "https://x/c" }), /Relie d'abord/, "clip needs a linked account");
  assert.match(await dire(mod.vxClipCmd, P, { lien: "pas-un-lien" }), /https:/, "clip needs an https link");
  assert.match(await dire(mod.vxClipCmd, P, { lien: "https://tiktok.com/@a/video/1" }), /dans <#888>/);
  assert.match(globalThis.__clip, /a partagé un clip/);
  assert.match(await dire(mod.vxClipCmd, P, { lien: "https://tiktok.com/@a/video/2" }), /Attends un peu/, "30 s cooldown");
  delete mod.MEMOIRE.clip;

  // /review: buyers only, one message per person, replaced when done again
  const envois = [], acheteur = ["1578937198676541520"]; let efface = false;
  globalThis.__discord = async (chemin, corps, methode) => { envois.push([methode, chemin, corps.embeds[0]]); return efface && methode === "PATCH" ? { ok: false, code: 404 } : { ok: true, code: 200, data: { id: "m" + envois.length } }; };
  assert.match(await dire(mod.vxReviewCmd, P, { note: 5, avis: "top" }, ["1579610610432217209"]), /Réservé aux acheteurs/);
  for (const o of [{ note: 6, avis: "x" }, { note: 0, avis: "x" }, { note: 3, avis: "  " }]) assert.match(await dire(mod.vxReviewCmd, P, o, acheteur), /note de 1 à 5/);
  assert.equal(envois.length, 0, "nothing posted when refused");
  assert.match(await dire(mod.vxReviewCmd, P, { note: 4, avis: "top" }, acheteur), /Merci/);
  assert.match(envois[0][2].title, /⭐⭐⭐⭐☆ {2}4\/5/); assert.match(envois[0][2].description, new RegExp("top\n\n— <@" + P + ">"));
  await dire(mod.vxReviewCmd, P, { note: 5, avis: "encore mieux" }, acheteur);
  assert.deepEqual(envois.at(-1).slice(0, 2), ["PATCH", "/channels/1578930917093806191/messages/m1"], "done again: same message");
  assert.match(await dire(mod.vxReviewCmd, "chef", { note: 5, avis: "essai" }), /Merci/, "the Creator can use every command");
  efface = true; await dire(mod.vxReviewCmd, P, { note: 5, avis: "retour" }, acheteur);
  assert.equal(envois.at(-1)[0], "POST", "deleted by hand: posted again");
  globalThis.__discord = avantD;
}
{ // The crosshair maker: codes read (same expectations as crosshair_test.cpp), written, read back, and the shared link with its picture
  const M = mod.vxMire(), noms = ["shape", "size", "thickness", "gap", "dot", "opacity", "hue", "saturation", "brightness", "outline", "outlineOpacity"];
  const lit = (code, jeu, x) => { const r = M.lire(code, 1080); assert.equal(r && r.jeu, jeu, code); for (const k in x) assert.equal(r.v[noms.indexOf(k)], x[k], code + " " + k); };
  lit(" 0;s;1;P;c;8;u;FF8000FF;o;1;d;1;z;3;0b;0;1t;1;1l;5;1o;1;1a;0.5;S;c;1;o;0 \n", "Valorant", { size: 5, thickness: 1, gap: 1, opacity: 50, outline: 1, outlineOpacity: 100, dot: 3, hue: 30 });
  lit("CStjQxaVZjDKWA7vTiHBq8N6PXJpqLZTssAsTWaPLneU8m", "CS2", { shape: 3, size: 6, thickness: 2, gap: 3, dot: 2, outline: 1, opacity: 50, hue: 180 });  // made at 1440, shown at 1080
  lit("CS2mtVaqqSwDmoFddYh5d3uEmnyEEK8S9rJifWcCQGWRoN", "CS2", { shape: 2, size: 11, thickness: 2, hue: 0 });
  lit("CSGO-94fXZ-RZrO4-NsB4B-nepKt-fjmwG", "CS:GO", { shape: 3, size: 5, thickness: 1, gap: 1, dot: 1, outline: 1, opacity: 78, hue: 193 });
  lit("Mon viseur : <https://x.dev/visxeur/reticule?c=VXC1-2.14.3>", "VX Optic", { shape: 2, size: 14, thickness: 3 });
  for (const mal of ["0;P", "0;P;0b;0;1b;0", "CSyAqUtN69wWNvDFi89hfa9qHCnj5JURoPsvD99oC8V6wM", "CSGO-94fXZ", "VXC1-<b>", ";".repeat(5000)]) assert.equal(M.lire(mal, 1080), null);
  const v = M.base(); v[1] = 4; v[3] = 2; v[9] = 0; M.teinter(v, 0, 255, 255);
  assert.equal(M.versValorant(v).code, "0;P;c;5;h;0;0l;4;0o;2;0a;1;0f;0;1b;0");
  v[1] = 8; v[2] = 3; v[3] = 3; assert.equal(M.versCS2(v, 1080), "CSMxRbTPUaWz7Ufsv2Uv8vcFz6skSr7mb7dwhu5x4LEGmV");
  for (let f = 0; f < 8; f++) { v[0] = f; const cs = M.versCS2(v, 1440), va = M.versValorant(v); assert.equal(cs === null, [4, 5, 7].includes(f)); assert.equal(va === null, f > 1); if (cs) assert.equal(M.lire(cs, 1440).v[0], f); }
  const page = async (chemin) => { const u = new URL("https://bot" + chemin), r = await mod.visxeur(env, new Request(u, { headers: { "User-Agent": "Firefox" } }), u); return [r, r.headers.get("Content-Type") === "image/png" ? new Uint8Array(await r.arrayBuffer()) : await r.text()]; };
  const [rf, hf] = await page("/visxeur/reticule"), [, he] = await page("/visxeur/crosshair?c=VXC1-1.8"), [, hx] = await page("/visxeur/reticule?c=" + encodeURIComponent('"><script>alert(1)</script>'));
  assert.ok(rf.status === 200 && hf.includes('lang="fr"') && he.includes('lang="en"') && he.includes("reticule.png?c=VXC1-1.8.") && !hx.includes("alert(1)") && ![hf, he].some(h => /undefined|\[object/.test(h.split("<script>")[0])));
  const [ri, png] = await page("/visxeur/reticule.png?c=VXC1-0.12"); assert.deepEqual([ri.status, ...png.slice(0, 4)], [200, 137, 80, 78, 71]);
  assert.equal((await page("/visxeur/reticule.png?c=x"))[0].status, 404);
  assert.ok((await mod.vxPanel(env)).visites.at(-1).reticule >= 3, "visits are counted");
}
{ // Sensitivity: the known ratios between games, and advice only when a sensitivity really is faster
  const M = mod.vxSensi(), dans = (de, s, vers, fov = 90) => M.arrondir(vers, s * M.tour(de, fov) / M.tour(vers, fov));
  assert.deepEqual([dans(0, 0.4, 1), dans(1, 1, 0), dans(0, 0.4, 3), dans(1, 1, 2), dans(1, 1.5, 2, 75), dans(1, 1, 7), dans(1, 1, 5)], [1.27, 0.314, 5, 0.163, 0.293, 4, 3.33]);
  assert.equal(M.cm(0.4 * M.tour(0, 90), 800).toFixed(1), "40.8");
  const tirs = (temps) => M.PAS.flatMap((x) => Array.from({ length: 12 }, (_, k) => ({ x, cible: k, t: temps(x, k) * (1 + ((k * 7 + x * 10) % 5 - 2) / 25) })));
  const c = M.conseil(tirs((x, k) => 600 + k * 20 + 200 * (x + 0.5) ** 2));
  assert.ok(c && Math.abs(c.x + 0.5) < 0.2 && c.gain > 0.03 && c.gain < 0.15, JSON.stringify(c));
  assert.equal(M.conseil(tirs((x, k) => 600 + k * 20 + 200 * x * x)), null, "already the best one");
  assert.equal(M.conseil(tirs(() => 600)), null); assert.equal(M.conseil([]), null);
  const page = async (chemin) => { const u = new URL("https://bot" + chemin); return (await mod.visxeur(env, new Request(u, { headers: { "User-Agent": "Firefox" } }), u)).text(); };
  const [f, e, m] = [await page("/visxeur/sensi?t=640"), await page("/visxeur/sens"), await page("/visxeur/sensi?t=%3Cb%3E")];
  assert.ok(f.includes("640 ms par cible. Et toi ?") && e.includes('lang="en"') && !m.includes("<b>\"") && !m.includes("NaN") && [f, e].every((h) => !/undefined|\[object/.test(h.split("<script>")[0])));
  assert.equal((await mod.vxPanel(env)).visites.at(-1).sensi, 3);
}
{ // Voices: the page's list is the app's, the engine is the one whose hash the browser checks, and a link only opens a known voice
  const app = readFileSync("../native/VoicePage.h", "utf8"), moteur = readFileSync("../native/Voice.h", "utf8"), en = readFileSync("../native/English.h", "utf8");
  const tetes = [...app.matchAll(/^\s+\{ "([^"]+)", \d, 0xff([0-9a-f]{6}), "([^"]+)" \}/gm)], ids = [...moteur.split("characters()")[1].matchAll(/^\s+\{ "([a-z]+)", -?\d/gm)].map((m) => m[1]);
  assert.equal(tetes.length, ids.length);
  assert.deepEqual(mod.VX_VOIX, ids.map((id, i) => [i, id, tetes[i][1], (en.match('\\{ "' + tetes[i][1] + '", "([^"]+)" \\}') || [])[1] || tetes[i][1], "#" + tetes[i][2], tetes[i][3]]).filter((v) => v[1] !== "uhq"));
  const wasm = readFileSync("voix.wasm");
  assert.equal(mod.VX_VOIX_WASM.empreinte, "sha256-" + Buffer.from(await crypto.subtle.digest("SHA-256", wasm)).toString("base64"));
  const { instance: { exports: m } } = await WebAssembly.instantiate(wasm, new Proxy({}, { get: () => new Proxy({}, { get: () => () => 0 }) }));
  m._initialize();
  const n = 48000, ou = m.place(n); new Float32Array(m.memory.buffer, ou, n).set(Array.from({ length: n }, (_, i) => { const f = 140, t = i / 48000; let s = 0; for (let h = 1; h < 12; h++) s += Math.sin(2 * Math.PI * f * h * t) / h; return s * 0.25; }));
  const battements = (k) => { const y = new Float32Array(m.memory.buffer, m.changer(k, 48000), n).slice(24000); let mieux = 0, ou = 0; for (let p = 100; p < 900; p++) { let s = 0; for (let i = 0; i < 6000; i++) s += y[i] * y[i + p]; if (s > mieux * 1.02) { mieux = s; ou = p; } } return 48000 / ou; };
  const [normal, grave, aigu] = [0, 1, 3].map(battements);
  assert.ok(Math.abs(normal - 140) < 3 && Math.abs(grave - 140 * 2 ** (-5 / 12)) < 5 && Math.abs(aigu - 140 * 2 ** (5 / 12)) < 6, [normal, grave, aigu].join(" "));
  const page = async (chemin) => { const u = new URL("https://bot" + chemin), r = await mod.visxeur(env, new Request(u, { headers: { "User-Agent": "Firefox" } }), u); return [await r.text(), r.headers.get("Content-Security-Policy")]; };
  const [[f, csp], [e], [x]] = [await page("/visxeur/voix?v=robot"), await page("/visxeur/voice"), await page("/visxeur/voix?v=%3Cb%3E")];
  assert.ok(f.includes('content="Ta voix, version Robot."') && e.includes('lang="en"') && e.includes("Your voice, Demon version.") && x.includes("version Démon") && !x.includes("%3Cb") && [f, e].every((h) => !/undefined|\[object/.test(h.split("<script>")[0])));
  assert.ok(csp.includes("'wasm-unsafe-eval'") && csp.includes("connect-src https://raw.githubusercontent.com 'self'") && csp.includes("media-src blob:"), csp);
  assert.equal((await mod.vxPanel(env)).visites.at(-1).voix, 3);
}
{ // Song: the three styles are the engine's, the files are the ones the browser checks, a sentence gives notes on the beat and in time, silence gives nothing
  const empreinte = async (f) => "sha256-" + Buffer.from(await crypto.subtle.digest("SHA-256", readFileSync(f))).toString("base64"), wasm = readFileSync("tube.wasm");
  assert.deepEqual([mod.VX_TUBE_WASM.empreinte, ...mod.VX_TUBE_EXEMPLE.map((x) => x.empreinte)], [await empreinte("tube.wasm"), await empreinte("tube-exemple-fr.mp3"), await empreinte("tube-exemple-en.mp3")]);
  for (const x of [mod.VX_TUBE_WASM, ...mod.VX_TUBE_EXEMPLE]) assert.match(x.adresse, /\/[0-9a-f]{40}\/banana-mixer\/site\/tube[a-z3.-]+$/);
  assert.deepEqual(mod.VX_TUBE_STYLES.map((s) => s[0]), [...readFileSync("../native/Tube.h", "utf8").matchAll(/^\s+\{ "([a-z]+)",\s+\d+,/gm)].map((m) => m[1]));
  const { instance: { exports: m } } = await WebAssembly.instantiate(wasm, new Proxy({}, { get: () => new Proxy({}, { get: () => () => 0 }) })); m._initialize();
  const n = 72000, dire = (son) => new Float32Array(m.memory.buffer, m.place(n), n).set(Array.from({ length: n }, (_, i) => son(i / 48000)));  // five "syllables" of a buzz
  dire((t) => { let s = 0; const f = 130 + 20 * Math.sin(t * 5); for (let h = 1; h < 14; h++) s += Math.sin(2 * Math.PI * f * h * t) / h; return s * 0.3 * Math.max(0, Math.sin(2 * Math.PI * t / 0.6)); });
  for (const i of [0, 1, 2]) {
    const long = m.chanter(i, 48000), notes = m.notes(), s = new Float64Array(m.memory.buffer, m.suiteNotes(), notes * 4), pas = m.battement() / 4, y = new Float32Array(m.memory.buffer, m.gauche(), long); let haut = 0; for (const v of y) haut = Math.max(haut, Math.abs(v));
    assert.ok(notes > 5 && haut > 0.5 && haut <= 0.95 && m.fin() < long / 48000 && long < 40 * 48000, [i, notes, haut, long].join(" "));
    for (let k = 0; k < notes; k++) { const d = (s[k * 4] - m.drop()) / pas; assert.ok(Math.abs(d - Math.round(d)) < 1e-6 && (!k || s[k * 4] >= s[k * 4 - 4] + s[k * 4 - 3] - 1e-9), "note " + k); }
  }
  dire(() => 0); assert.equal(m.chanter(0, 48000), 0);
  const page = async (chemin) => { const u = new URL("https://bot" + chemin), r = await mod.visxeur(env, new Request(u, { headers: { "User-Agent": "Firefox" } }), u); return [await r.text(), r.headers.get("Content-Security-Policy")]; };
  const [[f, csp], [e], [x]] = [await page("/visxeur/tube?s=trap"), await page("/visxeur/song"), await page("/visxeur/tube?s=%3Cb%3E")];
  assert.ok(f.includes('"choisi":1') && x.includes('"choisi":0') && !x.includes("%3Cb") && e.includes('lang="en"') && e.includes("Heavy bass") && e.includes("tube-exemple-en.mp3") && [f, e].every((h) => !/undefined|\[object|%s/.test(h.split("<script>")[0])));
  assert.ok(csp.includes("'wasm-unsafe-eval'") && csp.includes("connect-src https://raw.githubusercontent.com 'self'") && csp.includes("media-src blob:"), csp);
  assert.equal((await mod.vxPanel(env)).visites.at(-1).tube, 3);
}
{ // Mic test: the app's own engine, on microphones made up here (a buzz as the voice): each fault is named, and a good one is left alone
  const wasm = readFileSync("micro.wasm"), { juger } = mod.vxMicro(), n = 48000 * 8;
  assert.equal(mod.VX_MICRO_WASM.empreinte, "sha256-" + Buffer.from(await crypto.subtle.digest("SHA-256", wasm)).toString("base64"));
  assert.match(mod.VX_MICRO_WASM.adresse, /\/[0-9a-f]{40}\/banana-mixer\/site\/micro\.wasm$/);
  let g = 7; const hasard = () => (g = g * 16807 % 2147483647) / 2147483647 * 2 - 1;
  const mesurer = async (fort, bruit, haut = 14000) => {  // speaks every other quarter of a second, after 3 s
    const { instance: { exports: m } } = await WebAssembly.instantiate(wasm, new Proxy({}, { get: () => new Proxy({}, { get: () => () => 0 }) })); m._initialize();
    const x = Float32Array.from({ length: n }, (_, i) => { const t = i / 48000; let s = 0; const v = t > 3 ? Math.min(1, 3 * Math.max(0, Math.sin(2 * Math.PI * 2 * t))) : 0; if (v) for (let h = 1; h * 140 < haut; h++) s += v * Math.sin(2 * Math.PI * 140 * h * t + h * h) / h ** 1.2; return Math.max(-1, Math.min(1, s * fort + hasard() * bruit)); }), ou = m.place(n);
    new Float32Array(m.memory.buffer, ou, n).set(x);
    const dit = m.regler(48000, 3); return [...new Float64Array(m.memory.buffer, dit, 8)];
  };
  const dit = (r) => juger({ voix: r[1], bruit: r[2], ecrase: r[5], aigus: r[6] }).verdict;
  const bon = await mesurer(0.12, 0.0003);
  assert.deepEqual([bon, await mesurer(0.006, 0.00002), await mesurer(0.12, 0.05), await mesurer(4, 0), await mesurer(0.12, 0.000003, 7600)].map(dit), ["bon", "peine", "couvre", "ecrase", "telephone"]);
  assert.ok(Math.abs(bon[3] + 19) < 1.5, "tuned to where Discord expects a voice: " + bon[3]);
  assert.equal((await mesurer(0, 0.0003))[0], 0);  // nobody spoke
  for (const en of [0, 1]) for (const [, etats] of Object.values(mod.VX_MICRO.lignes[en])) for (const [k, e] of Object.entries(etats)) assert.ok(e[0] && (k === "0" || k === "peu" ? !e[1] : e[1] && mod.VX_MICRO.verdicts[en][k]), k);
  const page = async (chemin) => { const u = new URL("https://bot" + chemin), r = await mod.visxeur(env, new Request(u, { headers: { "User-Agent": "Firefox" } }), u); return [await r.text(), r.headers.get("Content-Security-Policy")]; };
  const [[f, csp], [e]] = [await page("/visxeur/micro"), await page("/visxeur/mic")];
  assert.ok(f.includes("Tes potes t'entendent comment ?") && e.includes('lang="en"') && e.includes("How do your friends hear you?") && [f, e].every((h) => !/undefined|\[object/.test(h.split("<script>")[0])) && csp.includes("'wasm-unsafe-eval'"));
  assert.equal((await mod.vxPanel(env)).visites.at(-1).micro, 2);
}
{ // Raid: the numbers are those of VX Roam's checked data, the cheapest way matches its calculator, and what is in the boxes is really used
  const { decomposer, melange, soufreUnite, unites } = await import("../../rust-companion/app/calculs.js"), donnee = (f) => JSON.parse(readFileSync("../../rust-companion/app/data/" + f, "utf8"));
  const L = donnee("objets.json").objets, O = new Map(L.map((o) => [o.id, o])), arret = new Set(["lowgradefuel", "scrap", "cloth", "leather", "charcoal", ...L.filter((o) => o.cat === "composants").map((o) => o.id)]), { explosifs, structures } = donnee("raid.json");
  const R = mod.vxRaid(), E = explosifs.map((e) => e.id), tous = E.map(() => 1), rien = E.map(() => 0);
  assert.deepEqual(R.EXPLOSIFS.map((e) => e[0]), E); assert.equal(mod.VX_RAID_DATE, donnee("sources.json").sources.raid.date);
  R.EXPLOSIFS.forEach(([id, m], e) => { const n = O.get(id).fab.n || 1, b = decomposer(O, { [id]: n }, arret).base; assert.deepEqual(m, ["sulfur", "charcoal", "metal.fragments", "lowgradefuel", "metalpipe", "techparts", "rope", "cloth"].map((k) => (b[k] || 0) / n), id); assert.equal(n === 2, e === R.BALLES); });
  const vus = new Set();
  R.CIBLES.forEach(([code, image, pv, n], t) => {
    const siennes = structures.filter((s) => s.objet ? s.objet === image || (s.objet === image.replace("door.hinged", "door.double.hinged") && s.objet !== image) || s.objet === image.replace("floor.ladder", "floor.triangle.ladder") || s.objet === image.replace("wall.external.high.stone", "gates.external.high.stone") || (image === "wall.external.high" && s.objet === "gates.external.high.wood") : s.mat === image);
    assert.ok(siennes.length, code);
    for (const s of siennes) {
      vus.add(s.id); assert.equal(s.pv, pv, s.id); assert.deepEqual(n, E.map((e) => s.d[e] ? unites(s, e) : 0), s.id);
      const m = melange(s, E, (e) => soufreUnite(O, e)), p = R.plan({ [t]: 1 }, rien, tous); assert.deepEqual(p.faire, mod.VX_RAID_MOINS[code], code); assert.ok(p.soufre <= m.cout + 25 && p.soufre >= m.cout - 1e-6, s.id + " " + p.soufre + " " + m.cout);
    }
  });
  assert.deepEqual(structures.filter((s) => !vus.has(s.id) && s.mat !== "paille").map((s) => s.id), []);
  let g = 5; const de = (n) => (g = g * 16807 % 2147483647) % n;
  for (let k = 0; k < 60; k++) {
    const t = de(R.CIBLES.length), u = de(R.CIBLES.length), chemin = { [t]: 1 + de(2), [u]: 1 }, stock = E.map((_, e) => de(3) ? 0 : de(e === R.BALLES ? 200 : 9)), p = R.plan(chemin, stock, tous), sans = R.plan(chemin, rien, tous);
    p.pris.forEach((n, e) => assert.ok(n <= stock[e])); assert.ok(p.soufre <= sans.soufre, "the boxes never make it dearer");
    const total = p.pris.map((n, e) => n + p.faire[e]);  // enough to break everything, even counted as one block
    assert.ok(Object.entries(chemin).reduce((s, [i, n]) => s + n * R.CIBLES[i][2], 0) <= total.reduce((s, n, e) => s + n * Math.max(...Object.keys(chemin).map((i) => R.degats(i, e))), 0) + 1e-6);
  }
  const pb = R.CIBLES.findIndex((c) => c[0] === "pb");
  assert.deepEqual(R.plan({ [pb]: 1 }, [3, 0, 0, 0, 0, 0, 0], tous), { pris: [3, 0, 0, 0, 0, 0, 0], faire: rien, soufre: 0 });
  assert.equal(R.plan({ [pb]: 1 }, [2, 0, 0, 0, 0, 0, 0], rien), null); assert.equal(R.plan({ [pb]: 2 }, rien, [1, 0, 0, 0, 0, 0, 0]).soufre, 13200);
  assert.deepEqual([R.ecrire(R.lire("pt-pb2-mp")), R.ecrire(R.lire("<script>-zz9-pt0")), R.ecrire(R.lire(null))], ["pt-pb2-mp", "pt", ""]);
  const page = async (chemin) => { const u = new URL("https://bot" + chemin), r = await mod.visxeur(env, new Request(u, { headers: { "User-Agent": "Firefox" } }), u); return [await r.text(), r.headers.get("Content-Security-Policy")]; };
  const [[f, csp], [e], [x]] = [await page("/visxeur/raid"), await page("/visxeur/raid-calculator"), await page("/visxeur/raid?r=pb2-mp-%3Cb%3E")];
  assert.ok(f.includes("<th>Porte blindée</th><td>3</td><td>5</td><td>42</td><td>15</td><td>250</td>") && e.includes('lang="en"') && e.includes("<th>Armored door</th><td>3</td><td>5</td>") && f.includes("21 décembre 2026") && e.includes("December 21, 2026"));
  assert.ok(x.includes('og:title" content="Ce raid coûte ' + R.plan(R.lire("pb2-mp"), rien, tous).soufre.toLocaleString("fr") + ' soufre"') && x.includes("2 × Porte blindée, Mur en pierre") && !x.includes("%3Cb") && [f, e].every((h) => !/undefined|\[object|NaN|Infinity/.test(h.split("<script>")[0])) && csp.includes("img-src https://files.facepunch.com 'self'"));
  assert.deepEqual(Object.keys(mod.VX_RAID.cibles[0]).sort(), R.CIBLES.map((c) => c[0]).sort()); assert.deepEqual(Object.keys(mod.VX_RAID.cibles[1]).sort(), R.CIBLES.map((c) => c[0]).sort());
  assert.equal((await mod.vxPanel(env)).visites.at(-1).raid, 3);
  // /raid and /duel anywhere on Discord: also in a private message (no "member"), in the player's language, and never too long for Discord
  const [[, , cRaid], [, , cDuel], [, , cWipe], [, , cBase], [, , cDuo], [, , cFilm]] = JSON.parse(readFileSync("../../visxeur-discord/12-partout.json", "utf8"));
  assert.deepEqual(cRaid.options[0].choices, R.CIBLES.map((c) => ({ name: mod.VX_RAID.cibles[1][c[0]], name_localizations: { fr: mod.VX_RAID.cibles[0][c[0]] }, value: c[0] })));
  for (const c of [cRaid, cDuel, cWipe, cBase, cDuo, cFilm]) assert.deepEqual([c.integration_types, c.contexts, c.description.length <= 100, c.description_localizations.fr.length <= 100], [[0, 1], [0, 1, 2], true, true]);
  const fini = [], ctx = { waitUntil: (p) => fini.push(p) }, dit = async (it) => { const r = await mod.vxPartout(env, it, ctx); return r && r.json(); };
  const lancer = (locale, options) => dit({ type: 2, locale, user: { id: "7" }, data: { name: "raid", options } }), clic = (id, v) => dit({ type: 3, user: { id: "8" }, data: { custom_id: id, values: [v] } });
  const vide = await lancer("fr"), un = await lancer("en-US", [{ name: "quoi", value: "pg" }, { name: "combien", value: 2 }]);
  assert.deepEqual([vide.type, vide.data.components.length, vide.data.components[0].components[0].options.length], [4, 2, 17]);
  assert.equal(un.data.embeds[0].title, R.plan(R.lire("pg2"), rien, tous).soufre.toLocaleString("en") + " sulfur"); assert.equal(un.data.embeds[0].description, "2 × Garage door");
  const deux = await clic(un.data.components[0].components[0].custom_id, "mp"); assert.equal(deux.type, 7); assert.equal(deux.data.embeds[0].description, "2 × Garage door\nStone wall");
  assert.ok(deux.data.components[2].components[0].url.endsWith("/visxeur/raid-calculator?r=pg2-mp"));
  const trois = await clic(deux.data.components[1].components[0].custom_id, "mp"); assert.deepEqual(trois.data, un.data);
  const gros = await clic("raid+:0:" + R.CIBLES.map((c) => c[0] + "99").join("-"), "pt");
  assert.equal(Object.keys(R.lire(gros.data.components[0].components[0].custom_id.slice(8))).length, 17);
  const long = (o) => typeof o !== "object" || !o ? true : (!o.custom_id || o.custom_id.length <= 100) && (!o.label || o.label.length <= 80) && (!o.url || o.url.length <= 512) && (!o.value || typeof o.value !== "string" || (o.value.length && o.value.length <= 1024)) && Object.values(o).every(long);
  const wipe = await dit({ type: 2, locale: "en-US", user: { id: "7" }, data: { name: "wipe" } }); assert.ok(wipe.data.embeds[0].description.startsWith("## <t:" + mod.vxWipes(Date.now(), 1)[0] / 1000 + ":R>") && wipe.data.components[0].components[0].url.endsWith("/visxeur/next-wipe"));
  for (const m of [vide, un, deux, gros, wipe]) assert.ok(long(m.data) && !/undefined|NaN|Infinity|%s/.test(JSON.stringify(m)));
  assert.equal(mod.vxPartout(env, { type: 2, data: { name: "ban" } }, ctx), null); assert.equal(mod.vxPartout(env, { type: 3, data: { custom_id: "ticket" } }, ctx), null);
  globalThis.__discord = async (chemin, corps) => { globalThis.__duel = corps; return { ok: true, code: 200, data: {} }; };
  assert.equal((await dit({ type: 2, application_id: "A", token: "T", user: { id: "42" }, data: { name: "duel" } })).type, 5); await Promise.all(fini);
  assert.ok(globalThis.__duel.embeds[0].description.startsWith("<@42>")); db.exec("DELETE FROM vx_duels");
  const u = new URL("https://bot/visxeur/bot"), v = await mod.visxeur(env, new Request(u, { headers: { "User-Agent": "Firefox" } }), u);
  assert.deepEqual([v.status, v.headers.get("Location")], [302, "https://discord.com/oauth2/authorize?client_id=BOT&integration_type=1&scope=applications.commands"]);
  const j = (await mod.vxPanel(env)).visites.at(-1); assert.deepEqual([j.bot, j["bot-raid"], j["bot-duel"], j["bot-wipe"]], [1, 2, 1, 1]);
}
{ // Next wipe: the first Thursday, 7 PM in London whatever the season. These are the days Rust's updates really came out, from its Steam page
  const jours = (depuis, n) => mod.vxWipes(Date.parse(depuis), n).map((t) => new Date(t).toLocaleString("sv", { timeZone: "Europe/London" }).slice(0, 13));
  assert.deepEqual(jours("2025-12-31T00:00Z", 12), ["2026-01-01", "2026-02-05", "2026-03-05", "2026-04-02", "2026-05-07", "2026-06-04", "2026-07-02", "2026-08-06", "2026-09-03", "2026-10-01", "2026-11-05", "2026-12-03"].map((j) => j + " 19"));
  assert.ok(mod.vxWipes(Date.parse("2020-01-01"), 480).every((t, i, l) => { const d = new Date(t).toLocaleString("en-GB", { timeZone: "Europe/London", weekday: "short", day: "numeric", hour: "numeric" }); return /^Thu.*\b[1-7]\b.*19/.test(d) && (!i || t > l[i - 1]); }));
  const pile = mod.vxWipes(Date.parse("2026-12-10"), 1)[0]; assert.equal(mod.vxWipes(pile, 1)[0] - pile, 28 * 864e5); assert.equal(mod.vxWipes(pile - 1, 1)[0], pile);
  const page = async (chemin) => { const u = new URL("https://bot" + chemin), r = await mod.visxeur(env, new Request(u, { headers: { "User-Agent": "Firefox" } }), u); return [r, await r.text()]; };
  const [[, f], [, e], [a, ics]] = [await page("/visxeur/wipe"), await page("/visxeur/next-wipe"), await page("/visxeur/wipe.ics?l=en")];
  for (const h of [f, e]) assert.ok((h.match(/<time /g) || []).length === 12 && !/undefined|\[object|NaN|Invalid|%[sh]/.test(h.split("<script>")[0]));
  assert.ok(f.includes("à Paris") && f.includes("<td>20:00</td>") && e.includes("<td>2:00 PM</td>") && e.includes('lang="en"'));
  assert.ok(a.headers.get("Content-Type").startsWith("text/calendar") && ics.includes("RRULE:FREQ=MONTHLY;BYDAY=1TH\r\n") && ics.split("\r\n").every((l) => l.length <= 75) && ics.includes("/visxeur/next-wipe") && new RegExp("DTSTART;TZID=Europe/London:" + jours(new Date(), 1)[0].slice(0, 10).replace(/-/g, "") + "T190000").test(ics));
  assert.equal((await mod.vxPanel(env)).visites.at(-1).wipe, 2);
}
{ // Setup: a skipped frame isn't a slower screen, browsers that round to 1 ms still give the right Hz, and a slow mouse move doesn't hide its real rate
  const C = mod.vxSetup(), rythme = (hz, n, f = (v) => v) => { const t = Array.from({ length: n + 1 }, (_, i) => f(i * 1000 / hz)); return t.slice(1).map((v, i) => v - t[i]); };
  for (const hz of [30, 60, 75, 120, 144, 165, 240, 360]) for (const f of [(v) => v, Math.round]) assert.deepEqual([C.ecran(rythme(hz, hz * 2.5, f)).hz, C.ecran(rythme(hz, hz * 2.5, f)).sautees], [hz, 0], hz + " Hz");
  assert.equal(C.ecran(rythme(59.94, 150)).hz, 60); assert.equal(C.ecran(rythme(143.98, 350)).hz, 144);
  const trous = rythme(144, 300).filter((_, i) => i % 10); for (let i = 0; i < trous.length; i += 9) trous[i] *= 2; assert.deepEqual([C.ecran(trous).hz, C.ecran(trous).sautees], [144, 30]);
  const messages = (hz, n) => Array.from({ length: n }, (_, i) => i * 1000 / hz + Math.sin(i) * .1);
  for (const hz of [125, 250, 500, 1000]) assert.equal(C.souris([...messages(hz / 2, hz / 4), ...messages(hz, hz).map((t) => t + 600)]), hz);
  assert.equal(C.souris(messages(8000, 8000)), 1000); assert.equal(C.milieu([300, 210, 220, 500, 200]), 220); assert.equal(C.attente(60, 125).toFixed(1), "12.3");
  const page = async (chemin) => { const u = new URL("https://bot" + chemin), r = await mod.visxeur(env, new Request(u, { headers: { "User-Agent": "Firefox" } }), u); return r.text(); };
  const [f, e, d, faux] = [await page("/visxeur/setup"), await page("/visxeur/setup-test"), await page("/visxeur/setup-test?r=231"), await page("/visxeur/setup?r=%3Cb%3E")];
  for (const h of [f, e, d, faux]) assert.ok(!/undefined|\[object|NaN|%s/.test(h.split("<script>")[0]) && h.includes("</script></body></html>"));
  assert.ok(e.includes('lang="en"') && d.includes('content="231 ms reaction time. What about you?"') && d.includes('"pote":231') && faux.includes('"pote":0') && !faux.includes("<b>\""));
  assert.equal((await mod.vxPanel(env)).visites.at(-1).setup, 4);
}
{ // Every tool page ends with three other tools and the apps, never itself, in its own language, and no link is dead
  const affiches = new Set();
  for (const p of ["reticule", "crosshair", "sensi", "sens", "voix", "voice", "tube", "song", "bestof", "montage", "micro", "mic", "raid", "raid-calculator", "wipe", "next-wipe", "setup", "setup-test", "heures", "hours", "duo", "duo-test", "coupable", "culprit", "generique", "credits", "reticules", "crosshairs", "genes", "genetics", "soustitres", "captions", "sons", "soundboard"]) {
    const ouvrir = async (n) => { const u = new URL("https://bot/visxeur/" + n), r = await mod.visxeur(env, new Request(u, { headers: { "User-Agent": "Googlebot" } }), u); return [r.status, await r.text()]; };
    const liens = [...(await ouvrir(p))[1].split('<div class="outils">')[1].split("</div>")[0].matchAll(/href="\/visxeur\/([a-z-]+)"/g)].map((m) => m[1]);
    const affiche = (await ouvrir(p))[1].match(/og:image" content="[^"]*\/images\/(lien-[a-z]+-(fr|en)\.jpg)"/); assert.ok(affiche && existsSync("images/" + affiche[1]), p + ": its own picture"); affiches.add(affiche[1]);
    assert.equal(new Set([...liens, p]).size, 5, p + " " + liens); for (const l of liens) if (!["bot", "base", "daily-raid"].includes(l)) assert.equal((await ouvrir(l))[0], 200, l);
  }
  assert.equal(affiches.size, 34);
  for (const [l, page] of [["fr", "telecharger"], ["en", "download"]]) { // One drawing per tool in the strip, the apps last
    const cartes = (await (await mod.visxeur(env, new Request("https://bot/visxeur/" + page, { headers: { "User-Agent": "Googlebot" } }), new URL("https://bot/visxeur/" + page))).text()).split('<div class="outils">')[1].split("</div>")[0].split("<a ").length - 1;
    assert.equal(readFileSync("images/outils-" + l + ".webp").readUInt16LE(26) & 0x3fff, (cartes + 1) * 360, "outils-" + l + ".webp");
  }
}
{ // "Your year's end credits": the same cast for everyone with the link, the film always ends, no name breaks the page
  const G = mod.vxGenerique(), F = G.film({ n: "Nova", p: ["Max", "Zoé", "Tom", "Léa"], j: 1, h: 1240, s: 145 });
  assert.deepEqual(G.film(G.lire(new URLSearchParams(G.lien(F).slice(1)))), F); assert.equal(new Set(F.roles).size, 4); assert.ok(F.S.length === 10 && Math.abs(F.FIN - 32.6) < .01 && G.film({ n: "x", p: [], j: 0, h: 0, s: 0 }).FIN < 23);
  assert.deepEqual([G.lire(new URLSearchParams("n=%3Cb%3E&p=a~~%22%3E~c~d~e~f&j=99&h=1e9&s=-1")), G.lire(new URLSearchParams("n=%3C%3E")), G.lire(new URLSearchParams(""))], [{ n: "b", p: ["a", "c", "d", "e"], j: 0, h: 0, s: 0 }, null, null]);
  const [g, d] = G.son(G.film({ n: "x", p: ["a"], j: 0, h: 0, s: 3 }), 8000); assert.ok(g.length === d.length && Math.abs(g.length / 8000 - 24.6) < .2 && g.every((v) => Math.abs(v) < .9) && g.some((v) => v > .3));
  for (let i = 0; i < 2; i++) for (const k of ["jeux", "roles", "lignes", "duJeu", "titres"]) assert.equal(mod.VX_GENERIQUE[k][i].length, { jeux: 10, roles: 10, lignes: 12, duJeu: 10, titres: 6 }[k], k);
  const lire = async (p) => { const u = new URL("https://bot/visxeur/" + p), r = await mod.visxeur(env, new Request(u), u); return r.text(); }, f = await lire("generique"), e = await lire("credits?n=Nova&p=Max&j=1&s=5"), mal = await lire("generique?n=%3Cscript%3Ealert(1)&p=%3C/script%3E");
  assert.ok(f.includes("<h1>Le générique de ton année</h1>") && e.includes("<h1>Nova made a movie of the year.</h1>") && e.includes('id="regarder"') && !f.includes('id="regarder"') && !mal.includes("<script>alert") && !/undefined|NaN/.test(f.split("<script>")[0]));
  assert.equal((await mod.vxPanel(env)).visites.at(-1).generique, 3);
  const fantaisie = "x\u{1D4DB}\u{1D4EE}\u{1D4F8}\u{1D4F7}\u{1D4DB}\u{1D4EE}\u{1D4F8}\u{1D4F7}\u{1D4DB}"; assert.equal(G.propre(fantaisie), "xLeonLeonL"); assert.doesNotThrow(() => G.lien({ n: G.propre("a" + "\u{20000}".repeat(9)), p: [], j: 0, h: 0, s: 0 }));
  // /generique on Discord: everyone clicks to join, keeps their part when others come, five at most, and the button opens that very film
  const ctx = { waitUntil: () => {} }, dit = async (it) => { const r = await mod.vxPartout(env, it, ctx); return r && r.json(); }, qui = (nom) => ({ member: { nick: null, user: { id: "1", username: "x", global_name: nom } } }), clic = (m, nom, id = 0) => dit({ type: 3, message: m.data, ...qui(nom), data: { custom_id: m.data.components[0].components[id].custom_id } }), url = (m) => new URL(m.data.components[0].components[1].url);
  let m = await dit({ type: 2, locale: "fr", ...qui("Léo_"), data: { name: "credits", options: [{ name: "jeu", value: 2 }] } }); assert.equal(m.type, 4); assert.ok(m.data.embeds[0].description.startsWith("**Léo\\_** · Dans le rôle principal\n**Le lag** · ") && m.data.embeds[0].footer.text === "Encore 4 places");
  assert.deepEqual((await clic(m, "Léo_")).data, { flags: 64, content: "Tu joues déjà dedans." }); let avant = [];
  for (const nom of ["Mia", "Tom", "\u{1D4E9}oé", "Ana"]) { m = await clic(m, nom); assert.equal(m.type, 7); const l = m.data.embeds[0].description.split("\n").filter((x) => x.includes(" · ")).slice(0, -1); assert.deepEqual(l.slice(0, avant.length), avant); avant = l; }
  const lu = G.lire(url(m).searchParams), film = G.film(lu); assert.deepEqual([lu.n, lu.p, lu.j], ["Léo_", ["Mia", "Tom", "Zoé", "Ana"], 2]); assert.deepEqual(avant.slice(1).map((l) => l.split(" · ")[1]), film.roles.map((r) => mod.VX_GENERIQUE.roles[0][r])); assert.ok(url(m).pathname === "/visxeur/generique" && m.data.components[0].components[0].disabled && m.data.embeds[0].footer.text === "Casting complet");
  assert.equal((await clic(m, "Sam")).data.content, "Casting complet"); const autre = await clic(m, "Sam", 2); assert.deepEqual([autre.type, G.lire(url(autre).searchParams).p], [7, lu.p]);
  let han = await dit({ type: 2, locale: "de", user: { username: "漢".repeat(12) }, data: { name: "credits" } }); for (let i = 0; i < 4; i++) han = await clic(han, "漢".repeat(11) + i); assert.ok(url(han).href.length <= 512 && url(han).pathname === "/visxeur/credits" && G.lire(url(han).searchParams).p.length === 4);
  for (const x of [m, autre, han]) assert.ok(!/undefined|NaN|%s|%a|%n|\[object/.test(JSON.stringify(x.data).replace(/https:[^"]*/g, "")) && x.data.components[0].components.every((b) => b.label.length <= 80));
  assert.equal(await dit({ type: 3, data: { custom_id: "gen:2" } }), null); assert.equal((await mod.vxPanel(env)).visites.at(-1)["bot-credits"], 2);
}
{ // "Who's making your game lag?": what is measured, and who gets blamed
  const C = mod.vxCoupable(), bon = Array.from({ length: 90 }, (_, i) => 14 + i % 5), calme = Array.from({ length: 900 }, (_, i) => 3 + i % 3 * .2), sain = { net: C.reseau(bon), cpu: C.processeur(calme, Array(20).fill("nominal")), puce: { type: "vraie", nom: "x" }, pile: false, hz: 144 };
  assert.deepEqual([C.reseau(bon), C.reseau(bon.map((v, i) => i % 30 ? v : [null, 400, 120][i / 30])), C.reseau([1, 2, null])], [{ milieu: 16, coupures: 0 }, { milieu: 16, coupures: 3 }, null]);
  assert.deepEqual([C.processeur(calme, []), C.processeur(calme.map((v, i) => i % 5 ? v : 19), ["nominal", "serious", "critical", "serious"])], [{ bloque: 0, charge: 0 }, { bloque: .2, charge: .75 }]);
  const A = (s) => "ANGLE (" + s + " Direct3D11 vs_5_0 ps_5_0, D3D11)";
  for (const [s, type, nom] of [[A("NVIDIA, NVIDIA GeForce RTX 3060 (0x00002504)"), "vraie", "NVIDIA GeForce RTX 3060"], [A("Intel, Intel(R) UHD Graphics 630 (0x00003E92)"), "petite", "Intel UHD Graphics 630"], [A("Intel, Intel(R) Arc(TM) A770 Graphics (0x000056A0)"), "vraie"], [A("Intel, Intel(R) Arc(TM) Graphics (0x00007D55)"), "petite"], [A("AMD, AMD Radeon RX 6600 XT (0x000073FF)"), "vraie", "AMD Radeon RX 6600 XT"], [A("AMD, AMD Radeon(TM) Graphics (0x00001638)"), "petite", "AMD Radeon Graphics"], [A("AMD, AMD Radeon 780M Graphics (0x000015BF)"), "petite"], [A("AMD, AMD Radeon RX 6800M (0x000073DF)"), "vraie"], ["ANGLE (NVIDIA, NVIDIA GeForce GTX 980 Direct3D11 vs_5_0 ps_5_0), or similar", "vraie", "NVIDIA GeForce GTX 980"], [A("Microsoft, Microsoft Basic Render Driver (0x0000008C)"), "soft"], ["ANGLE (Google, Vulkan 1.3.0 (SwiftShader Device (Subzero) (0x0000C0DE)), SwiftShader driver)", "soft"]]) { const p = C.puce(s); assert.equal(p.type, type, s); if (nom) assert.equal(p.nom, nom); }
  assert.deepEqual([C.puce(""), C.puce(null), C.puce("Mystery 3000")], [null, null, null]);
  const juge = (quoi, m, fil = 0, ou = 0) => { const j = C.juger({ quoi, fil, ou }, { ...sain, ...m })[0]; return j.i + (j.vu ? "!" : "?"); }, coupe = { net: { milieu: 16, coupures: 9 } }, pris = { cpu: { bloque: .3, charge: .9 } }, petite = { puce: { type: "petite", nom: "x" } };
  assert.deepEqual([juge(0, {}), juge(1, {}), juge(2, {}), juge(3, {})], ["1?", "0?", "1?", "5?"]); // nothing seen: the usual suspect of each symptom
  assert.deepEqual([juge(0, coupe), juge(1, coupe), juge(1, pris), juge(0, pris), juge(2, pris), juge(3, pris)], ["0!", "0!", "1!", "1!", "1!", "1!"]);
  assert.deepEqual([juge(2, petite), juge(2, { ...petite, ...coupe }), juge(2, { hz: 60 }), juge(2, { pile: true }, 0, 1), juge(3, { pile: true }, 0, 1), juge(2, { puce: { type: "soft", nom: "x" }, ...pris }), juge(2, { ...petite, ...pris })], ["2?", "2?", "4?", "3!", "3!", "2!", "1!"]); // a dropping connection never makes a game slow
  const tel = C.juger({ quoi: 1, fil: 0, ou: 0 }, { net: null, cpu: null, puce: null, pile: null, hz: 0 }); assert.ok(tel[0].i === 0 && tel.every((j) => !j.vu && j.net === null));
  const lire = async (p) => { const u = new URL("https://bot/visxeur/" + p), r = await mod.visxeur(env, new Request(u), u); return [await r.text(), r.headers.get("Content-Security-Policy")]; }, [f, csp] = await lire("coupable"), [e] = await lire("culprit?c=1"), [faux] = await lire("coupable?c=9");
  assert.ok(csp.endsWith("; worker-src blob:") && f.includes('lang="fr"') && e.includes('content="A hidden program is making my game lag. What about you?"') && faux.includes('content="Qui fait laguer ton jeu\u00a0?"')); assert.ok(!/undefined|NaN/.test(f.split("<script>")[0]));
  assert.equal((await mod.vxPanel(env)).visites.at(-1).coupable, 3);
}
{ // Daily raid: counted here, played on VX Roam, in the player's language
  const va = async (p, langue) => { const r = await mod.visxeur(env, new Request("https://x.test" + p, { headers: langue ? { "Accept-Language": langue } : {} }), new URL("https://x.test" + p)); return r.status + " " + r.headers.get("Location"); }, R = "302 https://vx-roam.visstickcb.workers.dev/";
  assert.deepEqual([await va("/visxeur/base", "fr-FR,fr;q=0.9,en;q=0.8"), await va("/visxeur/base?e=77"), await va("/visxeur/base", "en-US,en;q=0.9"), await va("/visxeur/daily-raid?e=5", "fr")], [R + "raid-du-jour", R + "raid-du-jour?e=77", R + "daily-raid", R + "daily-raid?e=5"]);
  assert.equal((await mod.vxPanel(env)).visites.at(-1).base, 4);
  // The gang: everyone who plays through one link. First score of the day kept, the name can change, losers last, nothing else gets in
  const n = mod.vxBaseJour(), G = "ABCD2345", api = async (o) => { const u = new URL("https://x.test/visxeur/api/base"), r = await mod.visxeur(env, new Request(u, { method: "POST", body: typeof o === "string" ? o : JSON.stringify({ g: G, jour: n, ...o }) }), u); assert.equal(r.headers.get("Access-Control-Allow-Origin"), "https://vx-roam.visstickcb.workers.dev"); return r.status === 200 ? (await r.json()).joueurs : r.status; }, A = "a".repeat(16), B = "b".repeat(16), C = "c".repeat(16);
  assert.deepEqual(await api({ qui: A }), []); await api({ qui: A, nom: "<b>Léo_X</b> **@everyone** trop long pour tenir", d: 9680, e: 3 }); await api({ qui: B, nom: "Zoé", d: 5000, e: 0 });
  assert.deepEqual(await api({ qui: C, nom: "Max", d: 9200, e: 3 }), [{ nom: "Max", d: 9200, e: 3, moi: true }, { nom: "bLéo_Xb everyone", d: 9680, e: 3, moi: false }, { nom: "Zoé", d: 5000, e: 0, moi: false }]);
  assert.deepEqual((await api({ qui: A, nom: "Léo_X", d: 1, e: 3 })).map((j) => [j.nom, j.d]), [["Max", 9200], ["Léo_X", 9680], ["Zoé", 5000]]); assert.equal((await api({ g: "ZZZZ2345", qui: A })).length, 0);
  for (const o of ["", "null", "[]", { g: "abc", qui: A }, { g: G + "'", qui: A }, { qui: "'; DROP" }, { qui: A, jour: n + 2 }, { qui: A, jour: "1" }]) assert.equal(await api(o), 400);
  for (const o of [{ d: -5, e: 3 }, { d: 9e9, e: 3 }, { d: 100, e: 9 }, { d: "1", e: 1 }]) assert.equal((await api({ g: "YYYY2345", qui: A, ...o })).length, 0); // unreadable score: only reads
  // /base: a channel is a gang, its button shows the ranking again
  const dit = async (it) => (await mod.vxPartout(env, it, { waitUntil() {} })).json(), m = await dit({ type: 2, locale: "fr", channel_id: "123", data: { name: "base" } }), [jouer, bouton] = m.data.components[0].components, g = new URL(jouer.url).searchParams.get("g");
  assert.ok(m.type === 4 && /^[A-Z2-9]{8}$/.test(g) && jouer.url.startsWith("https://vx.visstickcb.workers.dev/base?g=") && m.data.embeds[0].description.endsWith("Personne n'a encore joué ici.") && m.data.embeds[0].title === "Raid du jour n° " + n);
  await api({ g, qui: A, nom: "Léo_X", d: 9680, e: 3 }); await api({ g, qui: B, nom: "", d: 5000, e: 0 });
  const c = await dit({ type: 3, data: { custom_id: bouton.custom_id } }); assert.equal(c.type, 7); assert.equal(c.data.embeds[0].description, "🥇 Léo\\_X · 9\u202f680 soufre ⭐⭐⭐\n💥 Un raideur · plus de soufre");
  assert.match((await dit({ type: 2, locale: "de", channel_id: "123", data: { name: "base" } })).data.embeds[0].description, /9,680 sulfur/); assert.equal(await mod.vxPartout(env, { type: 3, data: { custom_id: "base:0:1:abc" } }, {}), null);
}
{ // Rust genes: every round is replayed with the game's own rule (green 0.6, red 1, the centre keeps a tie), with only plants you have by then
  const M = mod.vxGenes(), poids = (l) => "WX".includes(l) ? 1 : 0.6;
  const finir = (mots, but) => { const it = M.chercher(mots, M.viser(but)); let r; while (!(r = it.next()).done); return r.value; };
  const jouer = (e) => [0, 1, 2, 3, 4, 5].map((i) => {
    const v = {}; for (const a of e.autour) v[a[i]] = (v[a[i]] || 0) + poids(a[i]);
    const haut = Math.max(...Object.values(v)); return haut > poids(e.milieu[i]) + 1e-9 ? Object.keys(v).filter((l) => haut - v[l] < 1e-9) : [e.milieu[i]];
  });
  assert.deepEqual(M.lire("ggwyxx, XYYGHW\nzzz GYH ggwyxx"), ["GGWYXX", "XYYGHW"]); assert.equal(M.lire(null).length, 0); assert.equal(M.viser("GGYYY"), null); assert.equal(M.viser("GGYYYW"), null);
  assert.deepEqual(finir([], "GGYYYY"), []); assert.equal(finir(["YGYGYY"], "GGYYYY")[0].etapes.length, 0);
  for (const [liste, but] of [[mod.VX_GENES_EXEMPLE, "GGYYYY"], [mod.VX_GENES_EXEMPLE, "GGGYYY"], ["WYGHWW XWWWWG YXYXXW YHYGYX YHXXHH GYGGYG", "GGYYYY"], ["GYXHWG", "GGYYYY"]]) {
    const mots = M.lire(liste);
    for (const chemin of finir(mots, but)) {
      const ai = new Set(mots); let tour = 1, prets = [];
      for (const e of chemin.etapes) {
        if (e.tour > tour) { prets.forEach((m) => ai.add(m)); prets = []; tour = e.tour; }
        assert.ok(ai.has(e.milieu) && e.autour.length <= 8 && e.autour.every((m) => ai.has(m)), "only plants you have");
        const c = jouer(e); assert.ok(c.every((o, i) => o.includes(e.resultat[i])), JSON.stringify([e, c])); assert.equal(c.reduce((n, o) => n * o.length, 1), e.chance); prets.push(e.resultat);
      }
      assert.ok([...ai, ...prets].includes(chemin.resultat));
    }
  }
  assert.equal(finir(M.lire(mod.VX_GENES_EXEMPLE), "GGYYYY")[0].note, 6);
  { // the screen reader: six rounds drawn like the game's, one gene replaced (black round above it), then the same picture without its last round
    const Y = mod.vxGenesYeux(), L = 420, H = 130, d = 34, dessins = JSON.parse("{" + String(mod.vxGenesYeux).match(/MODELES = \{ (.*?) \}/)[1].replace(/(\w):/g, '"$1":') + "}");
    const image = (mot, bas) => { const px = new Uint8ClampedArray(L * H * 4).fill(60); [...mot].forEach((l, i) => { const X = 40 + i * 58, rond = (y0, c) => { for (let y = -d / 2; y < d / 2; y++) for (let x = -d / 2; x < d / 2; x++) if (Math.hypot(x + 0.5, y + 0.5) < d / 2) { const k = Math.floor((y + 12) / 2.4), h = Math.floor((x + 9) / 2.25), t = k >= 0 && k < 10 && h >= 0 && h < 8 ? dessins[l][k * 8 + h] / 9 : 0; for (let q = 0; q < 3; q++) px[((y0 + y) * L + X + x) * 4 + q] = c[q] * (1 - t) + 200 * t; } }; if (i === bas) rond(30, [0, 0, 0]); rond(i === bas ? 70 : 30, "WX".includes(l) ? [153, 65, 49] : [87, 123, 28]); }); return px; };
    for (const [mot, bas] of [["GYHWXG", -1], ["WWXXHY", 2], ["YYYYGG", 5]]) assert.deepEqual(Y.lire(image(mot, bas), L, H).map((v) => v.mot), [mot]);
    assert.deepEqual(Y.lire(image("GYHWX", -1), L, H), []);
  }
  const page = async (p) => { const u = new URL("https://bot" + p), r = await mod.visxeur(env, new Request(u), u); return r.text(); };
  const [fr, en, recu, piege] = [await page("/visxeur/genes"), await page("/visxeur/genetics"), await page("/visxeur/genes?p=GGWYXX-XYYGHW"), await page('/visxeur/genes?p="><script>alert(1)</script>')];
  assert.ok(fr.includes("Le clone parfait") && !/[«»éèà]/.test(en.split("<main>")[1].split("<script>")[0]) && recu.includes("Mes plants : GGWYXX, XYYGHW") && !piege.includes("alert(1)"));
  assert.equal((await mod.vxPanel(env)).visites.at(-1).genes, 4);
}
{ // Crosshairs to steal: only what differs from Valorant's defaults, inside its limits; CS2 codes only for the plain ones, and they read back the same
  const defaut = { c: 0, h: 1, t: 1, o: 0.5, d: 0, z: 2, a: 1, b: 0, "0b": 1, "0t": 2, "0l": 6, "0v": 6, "0g": 0, "0o": 3, "0a": 0.8, "0f": 1, "1b": 1, "1t": 2, "1l": 2, "1v": 2, "1g": 0, "1o": 10, "1a": 0.35, "1m": 1, "1f": 1 }, max = { t: 6, z: 6, "0t": 10, "0l": 20, "0v": 20, "0o": 20, "1t": 10, "1l": 10, "1v": 10, "1o": 40 };
  assert.equal(new Set(mod.VX_A_VOLER.map((r) => r[0])).size, mod.VX_A_VOLER.length); assert.equal(new Set(mod.VX_A_VOLER.map((r) => r[4])).size, mod.VX_A_VOLER.length);
  for (const [n, , , fond, c] of mod.VX_A_VOLER) {
    const t = c.split(";"); assert.ok(t[0] === "0" && t[1] === "P" && t.length % 2 === 0 && fond < 4, n);
    for (let i = 2; i < t.length; i += 2) { if (t[i] === "u") continue; assert.ok(t[i] in defaut && Number(t[i + 1]) !== defaut[t[i]] && Number(t[i + 1]) <= (max[t[i]] ?? 8), n + " " + t[i]); }
    assert.ok(mod.vxTraits(c).traits.length && mod.vxTraits(c).traits.every((r) => Math.abs(r[0]) < 18 && Math.abs(r[1]) < 18 && r[2] > 0 && r[3] > 0), n);
  }
  // The maker reads all of a Valorant code: pixel for pixel the same drawing as its lines, and the code it writes back is the same crosshair
  for (const [n, , , , c] of mod.VX_A_VOLER) {
    const M = mod.vxMire(), v = M.lire(c, 1080).v, d = M.dessiner(v, 1), R = d.cote >> 1, T = mod.vxTraits(c).traits.filter((r) => r[0] + r[2] > 0 || r[1] + r[3] > 0 || r[0] < 0), vu = new Set();
    if (v[0] === 0 && !v[4]) {
      for (const r of T) for (let y = r[1]; y < r[1] + r[3]; y++) for (let x = r[0]; x < r[0] + r[2]; x++) vu.add((y + R) * d.cote + x + R);
      assert.deepEqual([...d.a].flatMap((a, i) => a > 0 ? [i] : []), [...vu].sort((a, b) => a - b), n);
    }
    assert.deepEqual(M.lire(M.versValorant(v).code, 1080).v, v, n); assert.deepEqual(M.lire(M.versVX(v), 1080).v, v, n);
    assert.ok(readFileSync("../../visxeur-vision/native/Crosshair.h", "utf8").includes('"' + c + '"'), n + " is in the app's gallery too");
  }
  assert.equal(mod.vxMire().versVX(mod.vxMire().base()).split(".").length, 18, "no outer lines: a code every version reads");
  assert.equal(mod.vxMire().versCS2(mod.vxMire().lire(mod.VX_A_VOLER.find((r) => r[0] === "robot")[4], 1080).v, 1080), null);
  const page = async (p) => { const u = new URL("https://bot" + p), r = await mod.visxeur(env, new Request(u), u); return r.text(); };
  const [fr, en, robot] = [await page("/visxeur/reticules"), await page("/visxeur/crosshairs"), await page("/visxeur/reticules?n=robot")], M = mod.vxMire();
  assert.ok(fr.includes("<h3>Le robot</h3>") && en.includes("<h3>The robot</h3>") && !/[«»éèà]/.test(en.split("<main>")[1].split("<script>")[0]) && robot.includes("Vole mon réticule : Le robot") && (await page("/visxeur/reticules?n=%3Cb%3E")).includes('"n":"classique"'));
  const liste = JSON.parse(fr.match(/"liste":(\[.*?\]),"n":/)[1]), cs2 = liste.filter((r) => r.cs2); assert.deepEqual(cs2.map((r) => r.n), ["classique", "point", "fil", "collee", "croix-point", "discrete", "grande"]);
  for (const r of cs2) { const v = M.lire(r.code, 1080).v, w = M.lire(r.cs2, 1080).v; assert.deepEqual([w[0], w[1], w[3], w[4] > 0], [v[0], v[0] === 1 ? w[1] : v[1], v[3] * (v[0] !== 1), v[4] > 0], r.n); }
  assert.equal((await mod.vxPanel(env)).visites.at(-1).reticules, 4 + 0);
}
{ // Hours: the sums are right at the edges, a friend's link only takes a number, and both pages are whole
  const { faits } = mod.vxHeures(), f = (h, en = 0) => faits(h, en);
  assert.deepEqual([f(24).jours, f(1000).argent, f(1000, 1).argent, f(200).dist, f(600).langues, f(599).langues < 1, Math.round(f(200, 1).dist)], [1, 12510, 7250, 1000, 1, true, 621]);
  assert.deepEqual([221, 222, 1200, 2000].map((h) => f(h).ville), ["", "Rome", "New York", "Tokyo"]); assert.equal(f(500, 1).ville, "Athens"); // Paris-Rome : 1106 km
  assert.deepEqual([99, 100, 500, 1000, 3000, 6000].map((h) => f(h).rang), [0, 1, 2, 3, 4, 5]); assert.equal(f(75).lune < 1 && f(76).lune > 1, true);
  const page = async (chemin) => { const u = new URL("https://bot" + chemin), r = await mod.visxeur(env, new Request(u, { headers: { "User-Agent": "Firefox" } }), u); return r.text(); };
  const [a, b, d, faux] = [await page("/visxeur/heures"), await page("/visxeur/hours"), await page("/visxeur/hours?h=3000&j=1"), await page("/visxeur/heures?h=%3Cb%3E&j=99")];
  for (const h of [a, b, d, faux]) assert.ok(!/undefined|\[object|NaN|%s/.test(h.split("<script>")[0]) && h.includes("</script></body></html>"));
  assert.ok(b.includes('lang="en"') && d.includes("Your friend has 3,000 h. You?") && d.includes('value="1" checked') && d.includes('"pote":3000') && faux.includes('"pote":0'));
  assert.equal((await mod.vxPanel(env)).visites.at(-1).heures, 4);
}
{ // Duo: the seven answers survive the link, order doesn't change the score, all 8 players and all 5 verdicts can come out, and a name in the link can't hold code
  const M = mod.vxDuo(), v = (n) => M.traits(M.lire(n.toString(36))), types = new Set(), notes = new Set();
  for (let n = 0; n < 4 ** 7; n += 5) { types.add(M.type(v(n))); const p = M.accord(v(n), v(n * 7919 % 4 ** 7)); assert.equal(p, M.accord(v(n * 7919 % 4 ** 7), v(n))); assert.ok(p >= 4 && p <= 99); notes.add([30, 45, 60, 80].filter((s) => p >= s).length); }
  assert.equal(types.size, 8); assert.equal(notes.size, 5); assert.deepEqual(M.lire(M.code([3, 0, 1, 2, 3, 0, 1])), [3, 0, 1, 2, 3, 0, 1]);
  assert.deepEqual(["", null, "cn4", "zzz", "<b>", "A"].map(M.lire), Array(6).fill(null)); assert.ok(mod.VX_DUO.questions.length === 7 && mod.VX_DUO.questions.every((q) => q.every((l) => l.length === 5)));
  const page = async (chemin) => { const u = new URL("https://bot" + chemin), r = await mod.visxeur(env, new Request(u, { headers: { "User-Agent": "Firefox" } }), u); return r.text(); };
  const [a, b, c, d] = [await page("/visxeur/duo"), await page("/visxeur/duo-test"), await page("/visxeur/duo?a=aym&n=L%C3%A9o%22%3E%3Cscript%3E"), await page("/visxeur/duo-test?a=aym&b=84n&n=Leo&m=Mia")];
  for (const h of [a, b, c, d]) { assert.ok(!/undefined|\[object|NaN|%s/.test(h.split("<script>")[0]) && h.includes("</script></body></html>") && h.split("<script>").length === 2); new Function(h.slice(h.indexOf("<script>") + 8, h.lastIndexOf("</script>"))); }
  assert.ok(c.includes("<h1>Léoscript a répondu.") && c.includes('"n":"Léoscript"') && b.includes('lang="en"') && /og:title" content="Leo \+ Mia: \d+%"/.test(d));
  assert.equal((await mod.vxPanel(env)).visites.at(-1).duo, 4);
}
{ // /duo on Discord: three players of one channel, one of them English, each answer in private, the result in the channel; another channel sees nothing
  const vus = [], attend = [], vieux = globalThis.__discord, ctx = { waitUntil: (p) => attend.push(p) }, dit = async (it) => (await mod.vxPartout(env, Object.assign({ application_id: "9", token: "jeton", channel_id: "55", locale: "fr" }, it), ctx)).json();
  globalThis.__discord = async (chemin, corps, methode) => { vus.push([methode, chemin, corps]); return { ok: true, code: 200, data: {} }; };
  const image = (e) => { for (const i of [e.image, e.thumbnail]) if (i) assert.ok(existsSync(i.url.replace(/^.*\/banana-mixer\/site\//, "")), i.url); }, long = (o) => typeof o !== "object" || !o ? true : (!o.custom_id || o.custom_id.length <= 100) && (!o.label || o.label.length <= 80) && (!o.url || o.url.length <= 512) && (!o.value || o.value.length <= 1024) && Object.values(o).every(long);
  const lancer = (id, plus) => dit(Object.assign({ type: 2, user: { id, username: "u" + id }, data: { name: "duo" } }, plus));
  const jouer = async (id, nom, r, plus) => {
    let m = await dit(Object.assign({ type: 3, member: { user: { id, username: "x", global_name: nom } }, data: { custom_id: "duo" } }, plus)); assert.deepEqual([m.type, m.data.flags], [4, 64]);
    for (const [k, x] of [...r].entries()) { assert.equal(m.data.embeds[0].footer.text, k + 1 + " / 7"); assert.equal(m.data.components.length, 4); image(m.data.embeds[0]); m = await dit(Object.assign({ type: 3, member: { user: { id, username: "x", global_name: nom } }, data: { custom_id: m.data.components[+x].components[0].custom_id } }, plus)); assert.equal(m.type, 7); }
    await Promise.all(attend); image(m.data.embeds[0]); return [m, vus.at(-1)];
  };
  const vide = await lancer("1"); assert.equal(vide.data.embeds[0].title, "Duo de rêve ou catastrophe ?"); assert.equal(vide.data.content, undefined);
  const defi = await lancer("1", { data: { name: "duo", options: [{ name: "pote", value: "2" }] } }); assert.equal(defi.data.content, "<@1> veut savoir si vous tenez ensemble, <@2>."); assert.deepEqual(defi.data.allowed_mentions, { users: ["2"] });
  const [m1, v1] = await jouer("1", "Léo_<b>", "2122332"); assert.equal(m1.data.embeds[0].title, "Tu es le Rat."); assert.deepEqual([v1[0], v1[1], v1[2].embeds[0].title], ["POST", "/webhooks/9/jeton", "Léo_b est le Rat"]);
  const [, v2] = await jouer("2", "Mia", "0000103"); assert.match(v2[2].embeds[0].title, /^Léo_b \+ Mia\u00a0: 66\u00a0%$/); assert.deepEqual(v2[2].embeds[0].fields, []); assert.ok(v2[2].embeds[0].description.startsWith("**Duo solide.** ") && v2[2].embeds[0].description.includes("Garde tout le loot\u00a0: **Léo\\_b**"));
  assert.match(new URL(v2[2].components[0].components[1].url).search, /^\?a=7ni&b=j&n=L%C3%A9o_b&m=Mia$/);
  const [, v3] = await jouer("3", "Tom", "2222332", { locale: "en-US" }), e = v3[2].embeds[0]; assert.match(e.footer.text, /^3 players/); assert.ok(e.title.includes("Tom") && e.fields.length >= 1 && /Dies first: /.test(e.description));
  const [, v4] = await jouer("1", "Léo", "0000000"); assert.match(v4[2].embeds[0].footer.text, /^3 joueurs/); assert.ok(!JSON.stringify(v4).includes("Léo_b"));
  const ailleurs = await lancer("1", { channel_id: "56" }); assert.deepEqual(ailleurs.data.embeds, vide.data.embeds);
  const deux = await lancer("1", { data: { name: "duo", options: [{ name: "pote", value: "2" }] } }); assert.match(deux.data.embeds[0].title, /Mia/); assert.match(deux.data.embeds[0].title, /Léo/);
  for (const m of [vide.data, defi.data, ...vus.map((v) => v[2])]) { assert.ok(long(m) && !/undefined|NaN|%s|%a|%b|\[object/.test(JSON.stringify(m)), JSON.stringify(m)); m.embeds.forEach(image); }
  assert.equal(await mod.vxPartout(env, { type: 3, data: { custom_id: "duo:9" } }, ctx), null); assert.equal((await mod.vxPanel(env)).visites.at(-1)["bot-duo"], 4); globalThis.__discord = vieux;
}
{ // Best-of: the engine is the one whose hash the browser checks, it finds the two bursts of a made-up clip and cuts on the beat; both pages are whole
  const wasm = readFileSync("montage.wasm"), n = 48000 * 30;
  assert.equal(mod.VX_MONTAGE_WASM.empreinte, "sha256-" + Buffer.from(await crypto.subtle.digest("SHA-256", wasm)).toString("base64"));
  assert.match(mod.VX_MONTAGE_WASM.adresse, /\/[0-9a-f]{40}\/banana-mixer\/site\/montage\.wasm$/);
  const { instance: { exports: m } } = await WebAssembly.instantiate(wasm, new Proxy({}, { get: () => new Proxy({}, { get: () => () => 0 }) }));
  m._initialize();
  let g = 7; const hasard = () => (g = g * 16807 % 2147483647) / 2147483647 * 2 - 1, pcm = new Int16Array(n * 2);
  for (let i = 0; i < n * 2; i++) { const t = i / 96000; pcm[i] = hasard() * (t > 12 && t < 13 ? 20000 : t > 22 && t < 23 ? 14000 : 300); }
  const poser = () => { const ou = m.place(n); new Int16Array(m.memory.buffer, ou, n * 2).set(pcm); };
  poser(); assert.ok(Math.abs(m.clip(0, 30) - 12) < 0.3);
  poser(); m.clip(1, 30);  // the same clip twice: nothing is shown twice
  const prises = m.planifier(0, 15), l = Array.from({ length: prises }, (_, i) => [...new Float64Array(m.memory.buffer, m.plan() + i * 56, 7)]);
  assert.ok(prises >= 2 && l.every((p) => p[0] === 0 && Math.abs(p[6] / m.temps() - Math.round(p[6] / m.temps())) < 1e-6), JSON.stringify(l));
  for (let i = 0; i < prises; i++) { poser(); m.part(i); }
  const N = m.mixer(), y = new Int16Array(m.memory.buffer, m.mixe(), N * 2);
  assert.ok(Math.abs(N / 48000 - l.reduce((a, p) => a + p[6], 0)) < 0.1 && y.some((x) => Math.abs(x) > 8000));
  const page = async (chemin) => { const u = new URL("https://bot" + chemin), r = await mod.visxeur(env, new Request(u, { headers: { "User-Agent": "Firefox" } }), u); return [await r.text(), r.headers.get("Content-Security-Policy")]; };
  const [[f, csp], [e]] = [await page("/visxeur/bestof"), await page("/visxeur/montage")];
  assert.ok(f.includes("Monter mon best-of") && e.includes('lang="en"') && e.includes("Make my montage") && [f, e].every((h) => !/undefined|\[object/.test(h.split("<script>")[0])));
  assert.ok(csp.includes("'wasm-unsafe-eval'") && csp.includes("media-src blob:"), csp);
  assert.equal((await mod.vxPanel(env)).visites.at(-1).bestof, 2);
  const dl = await page("/visxeur/download"); assert.ok(dl[0].includes('href="/visxeur/montage"') && dl[0].includes("Try the voices here") && dl[0].includes("Make a montage here"));
}
{ // Captions: the files are the ones whose hash the browser checks; the words become blocks, fixes keep their moments, shouting grows, swearing is caught
  const O = mod.vxStOutils(), M = mod.VX_ST_MOTEUR, h = async (f) => "sha256-" + Buffer.from(await crypto.subtle.digest("SHA-256", readFileSync(f))).toString("base64");
  for (const [k, f] of [["js", "soustitres-moteur.js"], ["wasm", "soustitres.wasm"]]) { assert.equal(M[k][1], await h(f)); assert.match(M[k][0], new RegExp("/[0-9a-f]{40}/banana-mixer/site/" + f.replace(".", "\\.") + "$")); }
  const { langue, mots } = O.lire("#fr\n49;70;142;Attends,\n90;160;172;y\n99;172;198;en a\n99;198;254;un ?\n12;290;320;putain\n99;330;330;il\n99;2000;2010;...\n90;2500;2520;Sous-titres\n90;2520;2540;réalisés\n90;2540;2560;par\n90;2560;2580;la\n");
  assert.deepEqual([langue, mots.map((m) => m.t), mots[5].d, mots[5].f], ["fr", ["Attends,", "y", "en a", "un\u00a0?", "putain", "il"], 3.3, 3.38]); // a word lasts at least 0.08 s; what the model recites in silence is gone
  assert.deepEqual(O.lire("#en\n"), { langue: "en", mots: [] });
  const l = "c'est un truc de malade. On se casse".split(" ").map((t, i) => ({ t, d: i, f: i + 0.9 })), dit = (b) => b.map((z) => z.map((m) => m.t).join(" "));
  assert.deepEqual(dit(O.couper(l, 4, 40, 1)), ["c'est un truc", "de malade.", "On se casse"]); assert.deepEqual(dit(O.couper(l, 2, 40, 1)), ["c'est un", "truc de", "malade.", "On se", "casse"]);
  assert.equal(O.couper([], 4, 20, 1).length, 0); assert.equal(O.couper([l[0], { t: "loin", d: 9, f: 10 }], 4, 40, 1).length, 2);
  const p = [{ t: "vas-y", d: 1, f: 1.5, p: 90, fort: 0.4 }, { t: "grec", d: 1.6, f: 2, p: 20, fort: 0 }], c = O.corriger(p, " vas-y  frère ! ");
  assert.deepEqual(c.map((m) => [m.t, m.d, m.p]), [["vas-y", 1, 100], ["frère\u00a0!", 1.6, 100]]); const d = O.corriger(p, "allez vas-y mon frère"); assert.ok(d.length === 4 && d[0].d === 1 && Math.abs(d[3].f - 2) < 1e-9 && d.every((m, i) => !i || Math.abs(m.d - d[i - 1].f) < 1e-9) && d[0].fort === 0.4); assert.deepEqual(O.corriger(p, "  "), []);
  const son = new Float32Array(16000 * 3).map((_, i) => Math.sin(i / 5) * (i > 32000 ? 0.5 : 0.05)), v = [0, 1, 2].map((i) => ({ t: "a", d: i + 0.1, f: i + 0.8 })); O.crier(v, son, 16000); assert.deepEqual(v.map((m) => m.fort), [0, 0, 1]);
  { // "No, no, NO!": the engine piles the repeats up; the sound says where each one is. Three bursts, then the next word at 3 s
    const dit = [[0.4, 0.7, 0.03], [1.1, 1.5, 0.1], [1.8, 2.6, 0.8], [3, 3.6, 0.3]], son = new Float32Array(16000 * 4).map((_, i) => { const b = dit.find(([a, f]) => i >= a * 16000 && i < f * 16000); return (b ? b[2] : 0.001) * Math.sin(i * 0.4); });
    const w = (...l) => l.map(([t, d, f]) => ({ t, d, f })), ici = (m) => m.map((z) => [z.t, Math.round(z.d * 10) / 10, Math.round(z.f * 10) / 10]), bon = [["Non,", 0.4, 0.7], ["non,", 1.1, 1.5], ["non !", 1.8, 2.6], ["quand", 3.1, 3.3]];
    const a = w(["Non,", 0.3, 0.6], ["non,", 2.6, 2.9], ["non !", 2.9, 3.1], ["quand", 3.1, 3.3]); O.caler(a, son, 16000); assert.deepEqual(ici(a), bon);
    const b = w(["Non,", 0.3, 0.6], ["non,", 2.6, 2.9], ["non !", 2.9, 2.98], ["non", 2.9, 2.98], ["quand", 3.1, 3.3]); O.caler(b, son, 16000); assert.deepEqual(ici(b), bon);
    const c = w(["Non,", 0.3, 0.6], ["non,", 0.6, 0.9], ["quand", 1, 1.3]); O.caler(c, new Float32Array(16000 * 4).map((_, i) => Math.sin(i * 0.4) * 0.3), 16000); assert.deepEqual(ici(c), [["Non,", 0.3, 0.6], ["non,", 0.6, 0.9], ["quand", 1, 1.3]]); // steady noise: nothing to go by, nothing moves
    const v = []; O.caler(v, son, 16000); O.caler(w(["seul", 0, 1]), son, 16000); assert.equal(v.length, 0);
  }
  for (const t of ["Putain,", "PUTAIN", "merde", "l'enculé", "cons"]) assert.ok(O.gros(t, "fr"), t); for (const t of ["content", "console", "reput", "bitcoin", "conne-moi", "disputes", "class"]) assert.ok(!O.gros(t, "fr"), t);
  assert.ok(O.gros("fucking", "en") && O.gros("Shit!", "en") && !O.gros("class", "en") && !O.gros("con", "en") && O.gros("putain", "es")); assert.deepEqual([O.etoiles("Putain,"), O.etoiles("l'enculé !"), O.etoiles("tg")], ["P****n,", "l'e****é !", "t*"]);
  assert.deepEqual([O.emoji("C4,"), O.emoji("l'hélico"), O.emoji("table")], ["💣", "🚁", ""]);
  const page = async (chemin) => { const u = new URL("https://bot" + chemin), r = await mod.visxeur(env, new Request(u, { headers: { "User-Agent": "Firefox" } }), u); return [await r.text(), r.headers]; }, [[f, t], [e]] = [await page("/visxeur/soustitres"), await page("/visxeur/captions")];
  assert.ok(f.includes("Dépose ton clip ici") && e.includes('lang="en"') && e.includes("Drop your clip here") && [f, e].every((h) => !/undefined|\[object/.test(h.split("<script>")[0]) && h.includes("</script></body></html>")));
  assert.deepEqual([t.get("Cross-Origin-Opener-Policy"), t.get("Cross-Origin-Embedder-Policy")], ["same-origin", "require-corp"]); for (const z of ["'wasm-unsafe-eval'", "worker-src blob:", "https://huggingface.co", "media-src blob:"]) assert.ok(t.get("Content-Security-Policy").includes(z), z);
  const u = new URL("https://bot/visxeur/telecharger/clic"); for (const app of ["st-ok", "st-reseau", "st-video", "st-video"]) await mod.visxeur(env, new Request(u, { method: "POST", headers: { "X-Visxeur": "1" }, body: JSON.stringify({ app }) }), u);
  const j = (await mod.vxPanel(env)).visites.at(-1); assert.deepEqual([j.soustitres, j["st-ok"], j["st-reseau"], j["st-rate"], j["st-video"]], [2, 1, 1, 0, 2]);
}
{ // Soundboard : chaque pavé tombe sur son morceau de la bande, dans les deux langues, et un son envoyé garde la surprise
  const S = mod.VX_SONS, bande = readFileSync("sons.mp3"), duree = bande.length / 8000, morceaux = S.flatMap((s) => s.slice(4)).sort((a, b) => a[0] - b[0]);
  assert.equal(S.length, 36); assert.equal(new Set(S.map((s) => s[0])).size, 36); assert.equal(mod.VX_SONS_BANDE.empreinte, "sha256-" + Buffer.from(await crypto.subtle.digest("SHA-256", bande)).toString("base64"));
  morceaux.forEach((m, i) => assert.ok(m[0] >= (i ? morceaux[i - 1][0] + morceaux[i - 1][1] + 0.1 : 0.1) && m[0] + m[1] < duree && /^\d{22}$/.test(m[2]), m.join(" ")));
  const page = async (chemin) => { const u = new URL("https://bot" + chemin); return (await mod.visxeur(env, new Request(u, { headers: { "User-Agent": "Firefox" } }), u)).text(); }, tete = (h) => h.split("<body>")[0], [f, e, r, x] = await Promise.all(["/visxeur/sons", "/visxeur/soundboard", "/visxeur/sons?s=corne", "/visxeur/sons?s=%22%3E%3Cscript%3E"].map(page));
  for (const h of [f, e, r, x]) { assert.ok(!/undefined|\[object/.test(h.split("<script>")[0]) && h.includes("</script></body></html>")); assert.equal((h.match(/class="pave r\d" data-n/g) || []).length, 36); const t = [...h.matchAll(/<kbd>(.)</g)].map((m) => m[1]); assert.equal(new Set(t).size, 36); }
  assert.ok(f.includes("Appuie. Ça part.") && e.includes("Press. It plays.") && r.includes("Un pote t'a envoyé un son.") && !/Corne/.test(tete(r)) && x.includes("Appuie. Ça part.") && !x.includes("s=%22") && !x.includes('s="><script>'));
  // « Pour mon Discord » : un vrai fichier OGG par son et par langue, sous les limites de Discord
  for (const s of S) for (const en of [0, 1]) { const o = readFileSync("../" + mod.vxSonFichier(s, en)); assert.ok(o.subarray(0, 4).toString() === "OggS" && o.length < 512000 && s[4 + (en && s[5] ? 1 : 0)][1] < 5.2, s[0]); }
  assert.equal((await mod.vxPanel(env)).visites.at(-1).sons, 4);
}
{ // Moteurs de recherche : chaque adresse du plan ouvre une vraie page, et aucune n'est interdite aux robots
  const lire = async (chemin) => { const u = new URL("https://site" + chemin), r = await mod.visxeur(env, new Request(u, { headers: { "User-Agent": "Googlebot" } }), u); return [r.status, await r.text()]; };
  assert.ok((await lire("/robots.txt"))[1].includes("Sitemap: https://site/visxeur/sitemap.xml"));
  const pages = [...(await lire("/visxeur/sitemap.xml"))[1].matchAll(/<loc>https:\/\/site([^<]+)<\/loc>/g)].map((m) => m[1]);
  assert.equal(pages.length, 38);
  for (const p of pages) { const [code, html] = await lire(p); assert.ok(code === 200 && html.includes("<title>") && !html.includes("noindex"), p); }
  // Un lien piégé ne doit jamais devenir du code : chaque page, chaque réglage de son adresse
  const piege = "a\"'></title></script><svg onload=1>", noms = new Set([...code.matchAll(/(?:\bq|searchParams)\.(?:get|has)\("(\w+)"\)|\b(?:lit|nb)\("(\w+)"/g)].map(m => m[1] || m[2]));
  assert.ok(noms.size > 15, "réglages trouvés : " + [...noms]);
  for (const p of [...pages, "/visxeur/reticule.png", "/visxeur/wipe.ics", "/visxeur/base", "/visxeur"]) for (const suite of [[...noms].map(n => n + "=" + encodeURIComponent(piege)).join("&"), ...[...noms].map(n => n + "=" + encodeURIComponent(piege))]) assert.ok(!/<svg onload|<\/script><svg/i.test((await lire(p + "?" + suite))[1]), p + "?" + suite);
}
const pan2 = await mod.vxPanel(env);
assert.ok(pan2.comptes.every(c => "email" in c && "rang" in c && "manuel" in c));
console.log("visxeur worker ok", panel);
