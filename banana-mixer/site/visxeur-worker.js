// =====================================================================
//  Visxeur Audio et Visxeur Vision : un seul compte (Google ou Discord), Premium = rôle Discord, connexion des applis Windows
//  Pages : /visxeur (compte). API : /visxeur/api/... ; l'onglet « Visxeur » du panel lit /api/visxeur.
//  Google : variables GOOGLE_CLIENT_ID et secret GOOGLE_CLIENT_SECRET (sans elles, seul Discord est proposé).
//  S'insère dans le worker visstick-communaute (réutilise json, cookieDe, empreinteJeton, hex, discord, API, PAGE_PANEL).
// =====================================================================
const VX_SERVEUR = "1578928497005568204", VX_ROLE_PREMIUM = "1579610610432217209", VX_CEO = "805183404056379463";
const VX_SESSION_JOURS = 365, VX_CODE_MIN = 10, VX_SONS_GRATUITS = 3, VX_SONS_BOOSTER = 5, VX_ESSAI_MS = 2 * 3600000;
const VX_ROLE_BOOSTER = "1580993369331470487";  // Booster : un cran au-dessus de Basic (5 sons, voix UHQ, compresseur, couleurs jusqu'à 62)
const VX_LETTRES = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
let vxTablesPretes = false;

async function vxTables(env) {
  if (vxTablesPretes) return;
  await env.DB.batch([
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_comptes (id INTEGER PRIMARY KEY AUTOINCREMENT, google_id TEXT UNIQUE, email TEXT, nom TEXT, discord_id TEXT UNIQUE, discord_nom TEXT, premium INTEGER DEFAULT 0, premium_verifie INTEGER DEFAULT 0, rang_manuel TEXT, cree INTEGER, vu INTEGER)"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_sessions (jeton TEXT PRIMARY KEY, compte_id INTEGER, expire INTEGER, type TEXT)"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_appareils (code TEXT PRIMARY KEY, compte_id INTEGER, jeton TEXT, expire INTEGER)"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_configs (id INTEGER PRIMARY KEY AUTOINCREMENT, compte_id INTEGER, titre TEXT, micro TEXT, casque TEXT, reglages TEXT, cree INTEGER, installs INTEGER DEFAULT 0)"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_visites (jour TEXT, type TEXT, n INTEGER DEFAULT 0, PRIMARY KEY (jour, type))"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_crashs (id INTEGER PRIMARY KEY AUTOINCREMENT, app TEXT, version TEXT, texte TEXT, cree INTEGER)"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_likes (config_id INTEGER, compte_id INTEGER, PRIMARY KEY (config_id, compte_id))"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_sons (config_id INTEGER, ordre INTEGER, morceau INTEGER, nom TEXT, data TEXT, PRIMARY KEY (config_id, ordre, morceau))"),
  ]);
  await env.DB.prepare("ALTER TABLE vx_comptes ADD COLUMN rang_manuel TEXT").run().catch(() => {}); // anciennes bases
  await env.DB.prepare("ALTER TABLE vx_configs ADD COLUMN type TEXT DEFAULT 'config'").run().catch(() => {});
  await env.DB.prepare("ALTER TABLE vx_comptes ADD COLUMN essai_fin INTEGER").run().catch(() => {});
  await env.DB.prepare("ALTER TABLE vx_comptes ADD COLUMN booster INTEGER DEFAULT 0").run().catch(() => {});
  vxTablesPretes = true;
}

const vxCookie = (nom, valeur, secondes, chemin = "/visxeur") => nom + "=" + valeur + "; Path=" + chemin + "; HttpOnly; Secure; SameSite=Lax; Max-Age=" + secondes;

// Compte de la requête : cookie du site ou jeton de l'appli (Authorization: Bearer)
async function vxCompteDe(env, request) {
  const m = (request.headers.get("Authorization") || "").match(/^Bearer ([0-9a-f]{64})$/);
  const j = m ? m[1] : cookieDe(request, "vx_session");
  if (!j) return null;
  const c = await env.DB.prepare("SELECT c.* FROM vx_sessions s JOIN vx_comptes c ON c.id = s.compte_id WHERE s.jeton = ? AND s.expire > ?").bind(await empreinteJeton(j), Date.now()).first();
  if (c && (!c.vu || Date.now() - c.vu > 600000)) await env.DB.prepare("UPDATE vx_comptes SET vu = ? WHERE id = ?").bind(Date.now(), c.id).run();
  return c || null;
}

async function vxNouvelleSession(env, compteId, type) {
  const jeton = hex(crypto.getRandomValues(new Uint8Array(32)));
  await env.DB.batch([
    env.DB.prepare("DELETE FROM vx_sessions WHERE expire < ?").bind(Date.now()),
    env.DB.prepare("INSERT INTO vx_sessions (jeton, compte_id, expire, type) VALUES (?, ?, ?, ?)").bind(await empreinteJeton(jeton), compteId, Date.now() + VX_SESSION_JOURS * 86400000, type),
  ]);
  return jeton;
}

// Premium = le compte Discord lié a le rôle sur le serveur. Revérifié au plus toutes les 2 minutes.
async function vxPremium(env, c) {
  if (c.rang_manuel === "ceo" || c.rang_manuel === "premium") return true;   // statut fixé depuis le panel
  if (c.rang_manuel === "basic" || c.rang_manuel === "booster") return false;
  if ((c.essai_fin || 0) > Date.now()) return true;  // essai Premium de 2 h à la création du compte
  if (!c.discord_id) return false;
  if (c.discord_id === VX_CEO || c.discord_id === env.PROPRIO) { // CEO : accès complet sans rôle
    if (!c.premium) await env.DB.prepare("UPDATE vx_comptes SET premium = 1, premium_verifie = ? WHERE id = ?").bind(Date.now(), c.id).run();
    return true;
  }
  if (Date.now() - (c.premium_verifie || 0) < 120000) return !!c.premium;
  const r = await discord(env, "GET", "/guilds/" + VX_SERVEUR + "/members/" + c.discord_id);
  if (!r.ok && r.code !== 404) return !!c.premium; // Discord indisponible : on garde le dernier état connu
  const roles = r.ok && Array.isArray(r.data && r.data.roles) ? r.data.roles : [];
  const p = roles.includes(VX_ROLE_PREMIUM), b = roles.includes(VX_ROLE_BOOSTER);
  await env.DB.prepare("UPDATE vx_comptes SET premium = ?, booster = ?, premium_verifie = ? WHERE id = ?").bind(p ? 1 : 0, b ? 1 : 0, Date.now(), c.id).run();
  c.premium = p ? 1 : 0; c.booster = b ? 1 : 0;
  return p;
}

// Booster : rôle Discord Booster (ou fixé à la main depuis le panel). Appelée après vxPremium, qui relit les rôles.
const vxBooster = c => !!c && (c.rang_manuel ? c.rang_manuel === "booster" : !!c.booster && !!c.discord_id);

async function vxMoi(env, c) {
  const premium = await vxPremium(env, c);
  const booster = !premium && vxBooster(c);
  return {
    connecte: true, nom: c.nom || c.email || c.discord_nom || "Mon compte", email: c.email || null,
    discord: c.discord_nom || null, google: !!c.google_id, premium, ceo: vxEstCeo(env, c),
    essai_fin: (c.essai_fin || 0) > Date.now() && !c.rang_manuel ? c.essai_fin : null,
    booster, rang: vxEstCeo(env, c) ? "ceo" : premium ? "premium" : booster ? "booster" : "basic",
    limites: { sons: premium ? null : booster ? VX_SONS_BOOSTER : VX_SONS_GRATUITS, voix: premium ? "toutes" : booster ? "grave et UHQ" : "grave" },
    invitation: env.INVITATION, compte: env.URL_BOT + "/visxeur",
  };
}

// Connexion ou liaison d'un compte Google / Discord. Si on est déjà connecté, l'identité est ajoutée au compte courant
// (un compte qui n'avait que cette identité est fusionné dedans).
async function vxIdentite(env, request, cle, valeur, infos) {
  const autreCle = cle === "google_id" ? "discord_id" : "google_id";
  const actuel = await vxCompteDe(env, request);
  const existant = await env.DB.prepare("SELECT * FROM vx_comptes WHERE " + cle + " = ?").bind(valeur).first();
  const champs = Object.keys(infos);
  const maj = (id) => env.DB.prepare("UPDATE vx_comptes SET " + cle + " = ?, premium_verifie = 0" + champs.map(k => ", " + k + " = COALESCE(" + k + ", ?)").join("") + " WHERE id = ?")
    .bind(valeur, ...champs.map(k => infos[k]), id);
  if (actuel) {
    if (existant && existant.id !== actuel.id) {
      if (existant[autreCle]) return { erreur: cle === "google_id" ? "Ce compte Google est déjà relié à un autre compte Visxeur." : "Ce Discord est déjà relié à un autre compte Visxeur." };
      await env.DB.batch([
        env.DB.prepare("DELETE FROM vx_sessions WHERE compte_id = ?").bind(existant.id),
        env.DB.prepare("DELETE FROM vx_comptes WHERE id = ?").bind(existant.id),
      ]);
    }
    await maj(actuel.id).run();
    return { compteId: actuel.id };
  }
  if (existant) {
    await maj(existant.id).run();
    return { compteId: existant.id, session: await vxNouvelleSession(env, existant.id, "web") };
  }
  const r = await env.DB.prepare("INSERT INTO vx_comptes (" + cle + ", " + champs.join(", ") + ", cree, vu) VALUES (?" + ", ?".repeat(champs.length) + ", ?, ?) RETURNING id")
    .bind(valeur, ...champs.map(k => infos[k]), Date.now(), Date.now()).first();
  await env.DB.prepare("UPDATE vx_comptes SET essai_fin = ? WHERE id = ?").bind(Date.now() + VX_ESSAI_MS, r.id).run();
  return { compteId: r.id, session: await vxNouvelleSession(env, r.id, "web") };
}

async function vxDiscord(env, request) {
  const d = await request.json().catch(() => ({}));
  if (typeof d.token !== "string" || !/^[\w.-]{10,200}$/.test(d.token)) return json({ erreur: "Connexion refusée." }, 400);
  const r = await fetch(API + "/oauth2/@me", { headers: { Authorization: "Bearer " + d.token } });
  const a = await r.json().catch(() => null);
  if (!r.ok || !a || !a.user || !a.application || a.application.id !== env.BOT_ID) return json({ erreur: "Discord n'a pas validé la connexion, réessaie." }, 401);
  const nom = a.user.global_name || a.user.username;
  const res = await vxIdentite(env, request, "discord_id", a.user.id, { discord_nom: texte(a.user.username, 40), nom: texte(nom, 60) });
  if (res.erreur) return json({ erreur: res.erreur }, 409);
  return json({ ok: true }, 200, res.session ? { "Set-Cookie": vxCookie("vx_session", res.session, VX_SESSION_JOURS * 86400) } : {});
}

function vxGoogleDepart(env, url) {
  if (!env.GOOGLE_CLIENT_ID) return new Response("Connexion Google pas encore configurée.", { status: 503 });
  const etat = hex(crypto.getRandomValues(new Uint8Array(32)));
  const q = new URLSearchParams({ client_id: env.GOOGLE_CLIENT_ID, redirect_uri: env.URL_BOT + "/visxeur/google/retour", response_type: "code", scope: "openid email profile", state: etat, prompt: "select_account" });
  return new Response(null, { status: 302, headers: { Location: "https://accounts.google.com/o/oauth2/v2/auth?" + q, "Set-Cookie": vxCookie("vx_etat", etat, 600) } });
}

async function vxGoogleRetour(env, request, url) {
  const retour = (msg) => new Response(null, { status: 302, headers: { Location: "/visxeur" + (msg ? "?erreur=" + encodeURIComponent(msg) : ""), "Set-Cookie": vxCookie("vx_etat", "", 0) } });
  const etat = cookieDe(request, "vx_etat");
  if (!etat || url.searchParams.get("state") !== etat) return retour("Connexion Google expirée, réessaie.");
  if (!url.searchParams.get("code")) return retour("Connexion Google annulée.");
  const r = await fetch("https://oauth2.googleapis.com/token", {
    method: "POST", headers: { "Content-Type": "application/x-www-form-urlencoded" },
    body: new URLSearchParams({ code: url.searchParams.get("code"), client_id: env.GOOGLE_CLIENT_ID, client_secret: env.GOOGLE_CLIENT_SECRET, redirect_uri: env.URL_BOT + "/visxeur/google/retour", grant_type: "authorization_code" }),
  });
  const t = await r.json().catch(() => ({}));
  if (!r.ok || !t.id_token) return retour("Google a refusé la connexion.");
  // Jeton reçu directement de Google en HTTPS : sa signature n'a pas besoin d'être revérifiée (OpenID Connect, § 3.1.3.7)
  let p;
  try { p = JSON.parse(atob(t.id_token.split(".")[1].replace(/-/g, "+").replace(/_/g, "/"))); } catch (e) { return retour("Réponse Google illisible."); }
  if (p.aud !== env.GOOGLE_CLIENT_ID || !/^(https:\/\/)?accounts\.google\.com$/.test(p.iss) || !p.sub) return retour("Réponse Google invalide.");
  const res = await vxIdentite(env, request, "google_id", String(p.sub), { email: texte(p.email_verified ? p.email : "", 120) || null, nom: texte(p.name || p.email, 60) });
  if (res.erreur) return retour(res.erreur);
  const h = new Headers({ Location: "/visxeur" });
  h.append("Set-Cookie", vxCookie("vx_etat", "", 0));
  if (res.session) h.append("Set-Cookie", vxCookie("vx_session", res.session, VX_SESSION_JOURS * 86400));
  return new Response(null, { status: 302, headers: h });
}

// L'appli demande un code, ouvre /visxeur?code=…, puis attend que la page valide ce code
async function vxAppareil(env) {
  const octets = crypto.getRandomValues(new Uint8Array(8));
  const code = Array.from(octets, b => VX_LETTRES[b % VX_LETTRES.length]).join("");
  await env.DB.batch([
    env.DB.prepare("DELETE FROM vx_appareils WHERE expire < ?").bind(Date.now()),
    env.DB.prepare("INSERT INTO vx_appareils (code, expire) VALUES (?, ?)").bind(code, Date.now() + VX_CODE_MIN * 60000),
  ]);
  return json({ code, lien: env.URL_BOT + "/visxeur?code=" + code, expire: VX_CODE_MIN * 60 });
}

async function visxeur(env, request, url) {
  if (request.method === "GET" && (url.pathname === "/visxeur/telecharger" || url.pathname === "/visxeur/telecharger/")) {
    if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "vue");  // publique : ni compte ni cookie
    return new Response(vxTelecharger(env), { headers: VX_ENTETES_DL });
  }
  if (request.method === "POST" && url.pathname === "/visxeur/telecharger/clic") {
    if (request.headers.get("X-Visxeur") !== "1") return json({ erreur: "Requête refusée." }, 403);
    const d = await request.json().catch(() => ({}));
    await vxCompter(env, d.app === "optic" || d.app === "cross" ? d.app : "audio");
    return json({ ok: true });
  }
  await vxTables(env);
  const m = request.method, p = url.pathname;
  if (m === "GET" && (p === "/visxeur" || p === "/visxeur/")) return new Response(vxPage(env), { headers: VX_ENTETES });
  if (m === "GET" && p === "/visxeur/google") return vxGoogleDepart(env, url);
  if (m === "GET" && p === "/visxeur/google/retour") return vxGoogleRetour(env, request, url);
  if (!p.startsWith("/visxeur/api/")) return new Response("Introuvable", { status: 404 });

  // Appli Windows (pas de cookie : code d'appareil puis jeton Bearer)
  if (p === "/visxeur/api/appareil" && m === "POST") return vxAppareil(env);
  let r;
  if ((r = p.match(/^\/visxeur\/api\/appareil\/([A-Z2-9]{8})$/)) && m === "GET") {
    const a = await env.DB.prepare("SELECT * FROM vx_appareils WHERE code = ? AND expire > ?").bind(r[1], Date.now()).first();
    if (!a) return json({ erreur: "Code expiré, recommence depuis l'appli." }, 404);
    if (!a.jeton) return json({ attente: true });
    await env.DB.prepare("DELETE FROM vx_appareils WHERE code = ?").bind(r[1]).run();
    return json({ jeton: a.jeton });
  }
  if (p === "/visxeur/api/moi" && m === "GET") {
    const c = await vxCompteDe(env, request);
    return c ? json(await vxMoi(env, c)) : json({ connecte: false, google: !!env.GOOGLE_CLIENT_ID, invitation: env.INVITATION }, 200);
  }

  // Le reste vient de la page du site : en-tête impossible à forger depuis un autre site
  if (m !== "GET" && request.headers.get("X-Visxeur") !== "1") return json({ erreur: "Requête refusée." }, 403);
  if (p === "/visxeur/api/discord" && m === "POST") return vxDiscord(env, request);
  if (p === "/visxeur/api/deconnexion" && m === "POST") {
    const m2 = (request.headers.get("Authorization") || "").match(/^Bearer ([0-9a-f]{64})$/);
    const j = m2 ? m2[1] : cookieDe(request, "vx_session");
    if (j) await env.DB.prepare("DELETE FROM vx_sessions WHERE jeton = ?").bind(await empreinteJeton(j)).run();
    return json({ ok: true }, 200, m2 ? {} : { "Set-Cookie": vxCookie("vx_session", "", 0) });
  }
  if (p === "/visxeur/api/appareil/valider" && m === "POST") {
    const c = await vxCompteDe(env, request);
    if (!c) return json({ erreur: "Connecte-toi d'abord." }, 401);
    const d = await request.json().catch(() => ({}));
    const code = String(d.code || "").toUpperCase();
    const a = await env.DB.prepare("SELECT * FROM vx_appareils WHERE code = ? AND expire > ?").bind(code, Date.now()).first();
    if (!a || a.jeton) return json({ erreur: "Ce code a expiré : relance la connexion depuis l'appli." }, 404);
    const jeton = await vxNouvelleSession(env, c.id, "appli");
    await env.DB.prepare("UPDATE vx_appareils SET compte_id = ?, jeton = ? WHERE code = ?").bind(c.id, jeton, code).run();
    return json({ ok: true });
  }
  // Rapport de plantage envoyé par l'appli au lancement suivant (sans compte, taille bornée, 300 derniers gardés)
  if (p === "/visxeur/api/crash" && m === "POST") {
    const d = await request.json().catch(() => ({}));
    const app = d.app === "optic" || d.app === "cross" ? d.app : "audio";
    await env.DB.prepare("INSERT INTO vx_crashs (app, version, texte, cree) VALUES (?, ?, ?, ?)")
      .bind(app, String(d.version || "").slice(0, 20), String(d.texte || "").slice(0, 6000), Date.now()).run();
    await env.DB.prepare("DELETE FROM vx_crashs WHERE id <= (SELECT MAX(id) - 300 FROM vx_crashs)").run();
    return json({ ok: true });
  }
  if (p.startsWith("/visxeur/api/forum")) return vxForum(env, request, m, p);
  return json({ erreur: "Introuvable." }, 404);
}

// Forum des configs : tout le monde lit, seuls les Premium publient et installent. Le CEO peut tout supprimer.
const vxEstCeo = (env, c) => !!c && (c.rang_manuel === "ceo" || (!!c.discord_id && (c.discord_id === VX_CEO || c.discord_id === env.PROPRIO)));

// Réglages d'une config : uniquement des nombres et des booléens sous des noms simples (l'appli borne chaque valeur)
function vxReglages(r) {
  if (!r || typeof r !== "object" || Array.isArray(r) || Object.keys(r).length > 200) return null;
  const out = {};
  for (const [k, v] of Object.entries(r)) {
    if (!/^[\w.]{1,40}$/.test(k) || !(typeof v === "boolean" || (typeof v === "number" && Number.isFinite(v)))) return null;
    out[k] = v;
  }
  return out;
}

// Soundboard partagée : 1 à 10 fichiers audio en base64, 8 Mo au total. Rangés par morceaux pour rester sous les limites de D1.
const VX_SON_MAX = 10, VX_SON_OCTETS = 8 * 1024 * 1024, VX_MORCEAU = 60000;

function vxSons(s) {
  if (!Array.isArray(s) || s.length < 1 || s.length > VX_SON_MAX) return null;
  let total = 0;
  const out = s.map((x) => {
    const nom = texte(x && x.nom, 60), data = x && typeof x.data === "string" ? x.data : "";
    total += data.length;
    return nom && data && /^[A-Za-z0-9+/]*={0,2}$/.test(data) ? { nom, data } : null;
  });
  return out.every(Boolean) && total <= Math.ceil(VX_SON_OCTETS * 4 / 3) ? out : null;
}

async function vxEnregistrerSons(env, id, sons) {
  const lots = [];
  sons.forEach((son, i) => {
    for (let k = 0, m = 0; k < son.data.length; k += VX_MORCEAU, m++)
      lots.push(env.DB.prepare("INSERT INTO vx_sons (config_id, ordre, morceau, nom, data) VALUES (?, ?, ?, ?, ?)").bind(id, i, m, son.nom, son.data.slice(k, k + VX_MORCEAU)));
  });
  for (let k = 0; k < lots.length; k += 50) await env.DB.batch(lots.slice(k, k + 50));
}

async function vxForum(env, request, m, p) {
  const c = await vxCompteDe(env, request);
  if (p === "/visxeur/api/forum" && m === "GET") {
    const q = new URL(request.url).searchParams, app = q.get("app");
    const types = app === "vision" ? ["vision", "vision"] : app === "cross" ? ["cross", "cross"] : ["config", "soundboard"];  // one forum per app
    const ordre = q.get("tri") === "populaires" ? "likes DESC, f.installs DESC, f.id DESC" : "f.id DESC";  // never user text in the SQL
    const r = await env.DB.prepare("SELECT f.id, f.titre, f.micro, f.casque, f.cree, f.installs, f.compte_id, f.type, c.nom, c.discord_nom, " +
      "(SELECT COUNT(*) FROM vx_sons s WHERE s.config_id = f.id AND s.morceau = 0) AS nb_sons, " +
      "(SELECT COUNT(*) FROM vx_likes l WHERE l.config_id = f.id) AS likes, " +
      "EXISTS (SELECT 1 FROM vx_likes l WHERE l.config_id = f.id AND l.compte_id = ?) AS aime, " +
      "CASE WHEN c.discord_id IN (?, ?) THEN 'ceo' WHEN c.premium = 1 THEN 'premium' ELSE '' END AS rang " +
      "FROM vx_configs f JOIN vx_comptes c ON c.id = f.compte_id WHERE COALESCE(f.type, 'config') IN (?, ?) ORDER BY " + ordre + " LIMIT 100")
      .bind(c ? c.id : 0, VX_CEO, env.PROPRIO || VX_CEO, types[0], types[1]).all();
    const ceo = vxEstCeo(env, c);
    return json({
      premium: c ? await vxPremium(env, c) : false,
      configs: r.results.map(x => ({ id: x.id, type: x.type || "config", sons: x.nb_sons || 0, titre: x.titre, micro: x.micro, casque: x.casque, cree: x.cree, installs: x.installs,
        likes: x.likes, aime: !!x.aime, auteur: x.nom || x.discord_nom || "Membre", rang: x.rang, supprimable: !!c && (ceo || x.compte_id === c.id) })),
    });
  }
  if (!c) return json({ erreur: "Connecte-toi à ton compte Visxeur." }, 401);
  let r;
  if ((r = p.match(/^\/visxeur\/api\/forum\/(\d+)\/supprimer$/)) && m === "POST") {
    const f = await env.DB.prepare("SELECT compte_id FROM vx_configs WHERE id = ?").bind(Number(r[1])).first();
    if (!f) return json({ erreur: "Config introuvable." }, 404);
    if (f.compte_id !== c.id && !vxEstCeo(env, c)) return json({ erreur: "Ce n'est pas ta config." }, 403);
    await env.DB.prepare("DELETE FROM vx_configs WHERE id = ?").bind(Number(r[1])).run();
    await env.DB.prepare("DELETE FROM vx_sons WHERE config_id = ?").bind(Number(r[1])).run();
    await env.DB.prepare("DELETE FROM vx_likes WHERE config_id = ?").bind(Number(r[1])).run();
    return json({ ok: true });
  }
  // Thumbs up: any connected account, once per config; a second press takes it back
  if ((r = p.match(/^\/visxeur\/api\/forum\/(\d+)\/aimer$/)) && m === "POST") {
    const id = Number(r[1]);
    if (!(await env.DB.prepare("SELECT 1 AS x FROM vx_configs WHERE id = ?").bind(id).first())) return json({ erreur: "Config introuvable." }, 404);
    const del = await env.DB.prepare("DELETE FROM vx_likes WHERE config_id = ? AND compte_id = ?").bind(id, c.id).run();
    const aime = !(del.meta && del.meta.changes);
    if (aime) await env.DB.prepare("INSERT OR IGNORE INTO vx_likes (config_id, compte_id) VALUES (?, ?)").bind(id, c.id).run();
    const n = await env.DB.prepare("SELECT COUNT(*) AS n FROM vx_likes WHERE config_id = ?").bind(id).first();
    return json({ ok: true, aime, likes: n.n });
  }
  if (!(await vxPremium(env, c))) return json({ erreur: "Réservé au Premium." }, 403);
  if ((r = p.match(/^\/visxeur\/api\/forum\/(\d+)$/)) && m === "GET") {
    const f = await env.DB.prepare("SELECT id, titre, reglages, type FROM vx_configs WHERE id = ?").bind(Number(r[1])).first();
    if (!f) return json({ erreur: "Config introuvable." }, 404);
    await env.DB.prepare("UPDATE vx_configs SET installs = installs + 1 WHERE id = ?").bind(f.id).run();
    if (f.type === "soundboard") {
      const rows = await env.DB.prepare("SELECT ordre, morceau, nom, data FROM vx_sons WHERE config_id = ? ORDER BY ordre, morceau").bind(f.id).all();
      const sons = [];
      for (const x of rows.results) {
        if (!sons[x.ordre] || x.morceau === 0) sons[x.ordre] = { nom: x.nom, data: "" };
        sons[x.ordre].data += x.data;
      }
      return json({ id: f.id, titre: f.titre, type: "soundboard", sons: sons.filter(Boolean) });
    }
    return json({ id: f.id, titre: f.titre, type: f.type || "config", reglages: JSON.parse(f.reglages) });
  }
  if (p === "/visxeur/api/forum" && m === "POST") {
    const d = await request.json().catch(() => ({}));
    const titre = texte(d.titre, 60), soundboard = d.type === "soundboard", type = soundboard ? "soundboard" : d.type === "vision" || d.type === "cross" ? d.type : "config";
    const reglages = soundboard ? {} : vxReglages(d.reglages), sons = soundboard ? vxSons(d.sons) : null;
    if (!titre) return json({ erreur: "Donne un titre." }, 400);
    if (soundboard ? !sons : !reglages) return json({ erreur: soundboard ? "Soundboard illisible (1 à 10 sons, 8 Mo max)." : "Config illisible." }, 400);
    const recent = await env.DB.prepare("SELECT COUNT(*) AS n FROM vx_configs WHERE compte_id = ? AND cree > ?").bind(c.id, Date.now() - 60000).first();
    if (recent && recent.n > 0) return json({ erreur: "Attends une minute avant de republier." }, 429);
    const f = await env.DB.prepare("INSERT INTO vx_configs (compte_id, titre, micro, casque, reglages, cree, type) VALUES (?, ?, ?, ?, ?, ?, ?) RETURNING id")
      .bind(c.id, titre, texte(d.micro, 80), texte(d.casque, 80), JSON.stringify(reglages), Date.now(), type).first();
    if (sons) {
      try { await vxEnregistrerSons(env, f.id, sons); }
      catch (e) {  // no half-saved soundboard in the forum
        await env.DB.prepare("DELETE FROM vx_sons WHERE config_id = ?").bind(f.id).run();
        await env.DB.prepare("DELETE FROM vx_configs WHERE id = ?").bind(f.id).run();
        return json({ erreur: "Envoi interrompu, réessaie." }, 500);
      }
    }
    return json({ ok: true, id: f.id });
  }
  return json({ erreur: "Introuvable." }, 404);
}

// Onglet « Visxeur » du panel (réservé au propriétaire, appelé après la vérification de session du panel)
async function vxPanel(env) {
  await vxTables(env);
  const semaine = Date.now() - 7 * 86400000;
  const ceo = env.PROPRIO || VX_CEO;
  const depuis = vxJour(Date.now() - 29 * 86400000);
  const [liste, chiffres, forum, crashs, visites] = await env.DB.batch([
    env.DB.prepare("SELECT id, email, nom, discord_nom, discord_id, google_id IS NOT NULL AS google, premium, rang_manuel, cree, vu, COALESCE(essai_fin, 0) AS essai_fin, " +
      "CASE WHEN rang_manuel = 'ceo' OR discord_id IN (?, ?) THEN 'ceo' WHEN rang_manuel = 'premium' OR (rang_manuel IS NULL AND premium = 1) THEN 'premium' " +
      "WHEN rang_manuel = 'booster' OR (rang_manuel IS NULL AND booster = 1) THEN 'booster' ELSE 'basic' END AS rang " +
      "FROM vx_comptes ORDER BY COALESCE(vu, cree) DESC LIMIT 300").bind(VX_CEO, ceo),
    env.DB.prepare("SELECT COUNT(*) AS total, COALESCE(SUM(premium), 0) AS premium, COALESCE(SUM(booster), 0) AS boosters, COALESCE(SUM(discord_id IS NOT NULL), 0) AS discord, COALESCE(SUM(cree > ?), 0) AS nouveaux, COALESCE(SUM(vu > ?), 0) AS actifs FROM vx_comptes").bind(semaine, semaine),
    env.DB.prepare("SELECT CASE COALESCE(type, 'config') WHEN 'vision' THEN 'optic' WHEN 'cross' THEN 'cross' ELSE 'audio' END AS app, COUNT(*) AS publications, COALESCE(SUM(installs), 0) AS installs FROM vx_configs GROUP BY 1"),
    env.DB.prepare("SELECT app, version, texte, cree FROM vx_crashs ORDER BY id DESC LIMIT 60"),
    env.DB.prepare("SELECT jour, type, n FROM vx_visites WHERE jour >= ?").bind(depuis),
  ]);
  // 30 jours pleins (les jours sans visite valent 0) : vue = visites de la page, audio / optic / cross = clics sur « Télécharger »
  const jours = [];
  for (let i = 29; i >= 0; i--) jours.push({ jour: vxJour(Date.now() - i * 86400000), vue: 0, audio: 0, optic: 0, cross: 0 });
  for (const v of visites.results) { const j = jours.find(x => x.jour === v.jour); if (j) j[v.type] = v.n; }
  const parApp = { audio: { publications: 0, installs: 0 }, optic: { publications: 0, installs: 0 }, cross: { publications: 0, installs: 0 } };
  for (const r of forum.results) parApp[r.app] = { publications: r.publications, installs: r.installs };
  const comptes = liste.results.map(c => ({ id: c.id, email: c.email, nom: c.nom, discord: c.discord_nom, discord_lie: !!c.discord_id,
    google: !!c.google, premium: c.rang !== "basic", rang: c.rang, essai: !c.rang_manuel && c.essai_fin > Date.now(), manuel: c.rang_manuel || "", cree: c.cree, vu: c.vu }));
  return Object.assign({ comptes, forum: parApp, crashs: crashs.results, visites: jours, lien: env.URL_BOT + "/visxeur", google: !!env.GOOGLE_CLIENT_ID }, chiffres.results[0]);
}

// Le propriétaire fixe le statut d'un compte depuis le panel : "basic", "premium", "ceo", ou "" pour revenir au rôle Discord
async function vxDefinirRang(env, id, rang) {
  await vxTables(env);
  if (!["", "basic", "booster", "premium", "ceo"].includes(rang)) return { erreur: "Statut inconnu." };
  const r = await env.DB.prepare("UPDATE vx_comptes SET rang_manuel = ?, premium_verifie = 0 WHERE id = ?").bind(rang || null, Number(id)).run();
  if (!r.meta || !r.meta.changes) return { erreur: "Compte introuvable." };
  return { ok: true };
}

const VX_ENTETES = Object.assign({}, ENTETES_PAGE, {
  "Content-Security-Policy": "default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline' https://fonts.googleapis.com; font-src https://fonts.gstatic.com; img-src 'self' data:; connect-src 'self'; base-uri 'none'; form-action 'none'; frame-ancestors 'none'",
});

// Même feuille de style et mêmes icônes que le panel : la page fait partie du site sans en changer le design
function vxPage(env) {
  const tete = (PAGE_PANEL.match(/<head>[\s\S]*?<\/head>/) || ["<head><meta charset=\"utf-8\"></head>"])[0]
    .replace(/<title>[\s\S]*?<\/title>/, "<title>Visxeur · Compte</title>").replace(/<link rel="manifest"[^>]*>/, "");
  const icones = (PAGE_PANEL.match(/<svg width="0"[\s\S]*?<\/svg>/) || [""])[0];
  return "<!doctype html>\n<html lang=\"fr\">\n" + tete + "\n<body>\n" + icones + VX_CORPS
    .replace("__BOT_ID__", env.BOT_ID).replace("__ADRESSE__", env.URL_BOT + "/connexion") + "\n</body>\n</html>";
}

// ---------- Page publique de téléchargement : /visxeur/telecharger (aucun lien avec le panel ni les comptes) ----------
const VX_DEPOT = "visstickccb/graphify";
// Visites de la page et clics sur « Télécharger » : un compteur par jour, aucune adresse IP ni donnée perso gardée
const vxJour = t => new Date(t + 3600000).toISOString().slice(0, 10);
const VX_ROBOTS = /bot|crawl|spider|preview|slurp|headless|facebookexternalhit|whatsapp|telegram/i;
async function vxCompter(env, type) {
  try {
    await vxTables(env);
    await env.DB.prepare("INSERT INTO vx_visites (jour, type, n) VALUES (?, ?, 1) ON CONFLICT(jour, type) DO UPDATE SET n = n + 1").bind(vxJour(Date.now()), type).run();
  } catch (e) { /* le compteur ne doit jamais casser la page */ }
}
const VX_LOGOS = { audio: "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAGAAAABgCAMAAADVRocKAAAAkFBMVEUPCBAAAABgJVbw8PVEGDtS1vxZT3L7Vd6pp/z+Wvz0cfWiNIzWiftz1/+aYp2ql6metv5ZrPyIxv+pmu3jpdw4Z4Ne8/86X3z6p/5/f/9sZZuCK26rpfi2fvb///8xMUZm3/6FUXz9Yu8/v/9+PYCe5Pr/P7//D/9Op8y4cbj/PNTOmP8M///rUa1Hl7s+hqMFT+fUAAAAMHRSTlP+AP7//v3+/QcGrP+sq///qgSv8/v/DP4FAv//YgYB/WT/ZAT//wQB/wP/ZwEJ//8PPifRAAAEH0lEQVR42uXa63KiMBQA4JOUq9ogC0WhitrWaldt3//tNgkhhIsRMczuzJ4fdaYD5yM5SUQCoJED/goAvv/p62IpwxOxXK+9tB/gfx6GXm2+Tm8Cvs/+vL1NNDHrjNNpSU9tNaMOHHyW3XVdMn3Ft8JRI8sIRPHJo0R+HbjQ9BOXYBgYmEQzSnxdAz7RZeJO4aHIohnUBFDz+y6Bh4NEHlp3AQf05mIwEE60UgSort9QfoCNKoCSH4wFFdI6cKH5LXMAawOowMG/mOqfsg5emiuAjyZgNsgceRXwdfBdwwBEHoAELmgyNQ1kognAO8h8A1gT+EiCYogS80C2ksABmR1C5UBCeQHAKD1U9hGwEryNA6xYmYGvcmQMgBYh5MDnCINUDNRU1GDyOhIAogYTPAbgzEUN/h/AoqF+mgVYVnovtHGcDf3oZdwDiPQOCaIoIE4/4g6gzB8/8Yj7Cf2BMv+TjF5Cb6BIj52gAgIm4BtCX0Dkx4Sn3u/5B8G3hX6AVebHvAE22DZvAi4F63EAq4BdA7AJAOsA8TsBYwMAr8HetvdVDfi/g6LoHcCvXoDMtHtSYldefTm0AjwQULpCHabN/F3C3cBOZgt2areVk+9hAO9EPiI7iK8dcRx3NuF+AL+SPQ0if4DyxSP+7f6Ou5owCGDDtAJ43V0WhgCMGYDrgNEWfDDgo+qiogZu8YHNA+rIfSLWnYDV7qEWUH4FDZkHbI3JHEcPVELgtFa9hRYoJ2ngtItceyIiD4O7AOX7cacF6GymE410LacKMGv3X1z/AtYB7OlP1/iQwLINWOrwCLQATCkwvRfAsZijzSbcCYTXgMYiMxB4vgHIRWY3EhDTM021oLlOiTUgfqzIGgAcdZHRAPSu5SrwogNw0DlKm4A1GAD5dRtolgrrAQCKdYzdqVc3dw2Ape8DeJ0AQLEG8MuUhAKU96XDgerMUrAKwBLpLTAFgGiFBCzlttoIIIkCUPNrgaQ/IO7kS0Bz2HCADS0O3DxsOLBhwMYUYNEzm6vgt21/NycMPczSAl9oll35bdA+cbHodZgAQA88GBR458AanUZ5pPa9lfPgNEZ+OG5FDVK0jMYA7EQ8s0M5ikd4IrWwywezIxWB9tC7AFLkRWP1UPF43xthoP7wtVQA/sF8E+zknFRbLB6aG67Cka8TEsj9deSYHUJhcla3uXxa543BbS5a4aS+UfeFVgbLYBdDtLbVuKbCxtT1V/mVzVImOGb6f4vOXdu9TDAwHY7q9dc3rFO0nj9K/NjPoZq/vuXOduQpMbijFkf7mQ6e8PpLAzkjVlEUZVnmXItFGS+1+D7a9pamT87a1x5Stj/orVbzevxqxnMrtiw7CpObL26kaT70xY3ze9rv1ZPcC1NPF6EaCY/3MMn/nZdnTMYfPl9czK9Jc4YAAAAASUVORK5CYII=", optic: "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAGAAAABgCAMAAADVRocKAAAAkFBMVEUWChkAAADw8fRKHkiem+2SV6DTceJCFD2pp/tSX4tgVG2jmqb9d/vdjP91su+9fvyfs/75dPparP121P/Ent6Hxf87Y4Nszf1i7vmndtBs2/4zUm2wXa9/f///AP////90dHtQlLzEULoAAP+rq/v/ZvLGmv8xMk0A//9rFWu/P79qtLT/f3//arTGlvokJEh27MPAAAAAMHRSTlP+AP/+/P/8/wj///8GfP8EqnwErf2v/vYL/1X+BQIBAQP//wFUmY3/AQYEAwIDGwfU3u7fAAAEcUlEQVR42u2aWXujIBSGoaAI2qzORJs9bafLbP//3w07uJsGn+lFz0XyNNXv5XwHEFQAJw7wHwDH3+9Zd8x7IjkNA07vx5savNv3Ak4Z/8iyZXvcD8Yffnqy7wZw+WwZx/El+liUOP+RcEQH4JDB7Dm+IHBDoAgLxKkN8AvCZRyBm4PihZ8EcPa8PccIhAiM53BXB/yCu/gCAgXFiSUA4/9bCHt8QlYBZPD5AkBIwik5eICM1xcEDV7pxAH2hyxQfT1CoghAGxQF1gd0oaogAG8wi0Hw0CkIwG+4vIQH0IUFZDB4BXi88BQeJeAwiUPSIyAB2UQA+iQ84oB3uIwmASw0IJsIwL4AX4D2izoPMg0AsTTFdzJwmjJGggJYeteIlKFAANSibhgBAH7j81RGPg4xCuBaz23X9SW80MzU4y5Ft8xFzPebyC5E5JcoeqQziT4OUM3PhboSR8h9E9Gx+pIYBCDVQGbajhidyaAUKRRPMTfHXA9ApnXKFUJnmw1XxzKotguAqJMwAEC2+SqBs5TX+jxkEvx/7sDrAPK0HOlOg9BMyjt9SzA9jV0HGNbnBDsxtRN6AbnRlwBS1RfTEY+yRkBXAOQJwOrTur4iRMTOreKEdDyA2Qb5Bsnes91SC/BMAi0meYD7GsAdLdvIjD61+Fzo514KrGkS/dYFYC5f55DVF4ZIfZyXajTI36KGSd0A1xg1KRh/3BGl+JNvqD2PQCOFToCfgAFgPwHei3kKuQA4j/zTBgBeU3SNVf/ZVnaqcVwDoNz0vDpgPghQ3fPFHydlAyC76ihA6uZ4bZGe4HyL4gag26J5W5FbAF6RIwPwipzWR0I3IK13U1xLwSQQe92UdXfT+dBAMwBDsPreQEPNodwDqE8VdgItxcXT+FNxqGUy6gF4h1dTwDnOc6tfm+zuwHiANCltSYEnEcfNBKK2C0IvgHURYk+f9Or3A2oEYgi50wekcrlpSvQDFIFf1IgmlHV/7EW/Q38IoFd1YlkhhhtBEXbljSOlT8xhbQJ0DVd9AH2qWN6qaqKorMjLBWTas/AaAqj5USGUH0gHIBX5dn3wfRBgFqf+2lfPTwTYlWnn+noMwO0OxOpdqgMiWW7b0LlDGAVwK3gBSVNxA5l/ud96zhwJaN+g6d1g7xZqNEDMby2MvH+HdhVA72J9s9jwPbLrAHobzpjYqo07+gOA6+IL8CkAhQb8mBawmygDO10n8L6cAnB+0IA9/IOnAMwetEXwCPEEN8fBpoCvCjBNlVWN9e39BE/i0E/ziCWBCxpaf7spgH2GszuET2Ej+5B5zMVTCEw4r5W+BjwmENOwBq2Ohf8kcA/nIQm8ALLC3sPSHe9JNJy+HGPVx72CEKgOZ97+ovnAOoF/FyGS2G7WK0/We+S+h/CJI15uG78zbo/uQI2XBnhfEghMKXNBe+J7Neh5tllz+eK187UHcORWJU+L9vhWi3U9Hh6E9UXvixtJctubJkXxOPTqyTHZr5JRsapEIT5eP8XLM2HjH8JCWkOSs49LAAAAAElFTkSuQmCC" , cross: "data:image/svg+xml,<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 64 64'><defs><linearGradient id='g' x1='0' y1='0' x2='1' y2='1'><stop offset='0' stop-color='%23ff3fd8'/><stop offset='1' stop-color='%2333e6ff'/></linearGradient></defs><rect width='64' height='64' rx='14' fill='%2310101a'/><g stroke='url(%23g)' stroke-width='4' stroke-linecap='round' fill='none'><circle cx='32' cy='32' r='17'/><path d='M32 9v12M32 43v12M9 32h12M43 32h12'/></g><circle cx='32' cy='32' r='3' fill='%2333e6ff'/></svg>" };
const VX_ENTETES_DL = Object.assign({}, VX_ENTETES, {
  "Content-Security-Policy": VX_ENTETES["Content-Security-Policy"].replace("connect-src 'self'", "connect-src 'self' https://api.github.com"),
});
const VX_LOGICIELS = {
  audio: {
    nom: "Visxeur Audio", slogan: "Le mixeur audio pour Discord et tes jeux.",
    texte: "Visxeur Audio nettoie ta voix, la transforme et lance tes sons en direct, partout sur Windows : Discord, jeux, streams.",
    points: ["Antibruit IA : clavier, ventilo, souffle effacés", "Voice changer : Grave, Monstre, Aigu, UHQ", "Soundboard sur la touche de ton choix, même en jeu",
      "Égaliseur, compresseur, gate, limiteur et Intellipan", "S'écouter : ta voix traitée dans ton casque", "Forum : partage et installe des configs et des soundboards",
      "Reste actif près de l'horloge, fenêtre fermée", "Mises à jour en un clic"],
    gratuit: "3 sons, voix Grave, tous les réglages de base",
    premium: "Sons illimités, toutes les voix et UHQ, forum (publier et installer)",
    etapes: ["Lance VisxeurAudio.exe", "Clique sur « Installer VB-CABLE automatiquement », puis redémarre ton PC", "Dans l'onglet Sortie, choisis ton micro et ton casque (point vert = connecté)", "Sur Discord, laisse ton micro sur « Par défaut »"],
    lien: "https://github.com/" + VX_DEPOT + "/releases/latest/download/VisxeurAudio.exe",
  },
  optic: {
    nom: "VX Optic", slogan: "Le filtre d'écran pour tes jeux.",
    texte: "VX Optic éclaircit les zones sombres, règle les couleurs et le contraste de tout ton écran en un clic, dans tous tes jeux. Les réglages de lumière ne coûtent aucun FPS.",
    points: ["20 réglages : luminosité, contraste, ombres, couleurs, tonalité, RVB", "Profils prêts : Jeu, Vif, Cinéma, Chaud, Froid, Mode nuit, Rust nuit",
      "Avant / après sur tes propres captures", "Choix des écrans", "Raccourcis clavier à ta façon, même en jeu", "Profil automatique par jeu",
      "Reste actif près de l'horloge, fenêtre fermée", "Forum de profils et mises à jour en un clic"],
    gratuit: "Luminosité, contraste, couleurs (jusqu'à 50), canaux RVB et les profils intégrés",
    premium: "Visibilité, Tonalité, Balance des blancs, couleurs au-delà de 50, profils Mode nuit et Rust nuit, profil par jeu, forum",
    etapes: ["Lance VXOptic.exe", "Choisis un profil (par exemple « Jeu »)", "Clique sur « Activer » : c'est tout"],
    note: "Mets ton jeu en « fenêtré sans bordure » pour que les couleurs marchent partout. Avec le HDR de Windows activé, la luminosité ne s'applique pas.",
    lien: "https://github.com/" + VX_DEPOT + "/releases",  // remplacé par le vrai fichier de la dernière version par le script de la page
  },
  cross: {
    nom: "VX Cross", slogan: "Le réticule personnalisable pour tes jeux.",
    texte: "VX Cross affiche ton propre réticule au centre de l'écran, par-dessus tous tes jeux : forme, taille, couleur, contour et position. Il ne touche pas au jeu et ne coûte aucun FPS.",
    points: ["6 formes : croix, point, cercle, T, X, chevron", "Taille, épaisseur, écart, point central et contour", "Toutes les couleurs et l'opacité",
      "8 réticules prêts, crée et exporte les tiens", "Aperçu en direct avant de l'afficher", "Choix de l'écran et décalage au pixel près",
      "Raccourcis clavier à ta façon, même en jeu", "Forum de réticules et mises à jour en un clic"],
    gratuit: "Tous les réglages, toutes les formes et les réticules prêts",
    premium: "Forum (publier et installer des réticules) et réticule automatique par jeu",
    etapes: ["Lance VXCross.exe", "Choisis un réticule ou règle le tien", "Clique sur « Activer » : il s'affiche au centre de l'écran"],
    dev: true,  // pas encore public : la carte affiche « En développement » à la place du lien
    note: "Mets ton jeu en « fenêtré sans bordure » : en plein écran exclusif, Windows peut cacher le réticule. Certains anti-triche n'aiment pas les fenêtres par-dessus le jeu : utilise-le à tes risques.",
    lien: "https://github.com/" + VX_DEPOT + "/releases",  // remplacé par le vrai fichier de la dernière version par le script de la page
  },
};
const vxEsc = s => String(s).replace(/[&<>"']/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));

function vxTelecharger(env) {
  const discord = /^https:\/\/[^\s"<>]+$/.test(env.INVITATION || "") ? env.INVITATION : "";
  const carte = (k, l) => '<section class="carte" data-panel="' + k + '" role="tabpanel"' + (k === "audio" ? "" : " hidden") + '>' +
    '<div class="tete"><img src="' + VX_LOGOS[k] + '" width="64" height="64" alt=""><div><h2>' + l.nom + '</h2><p class="slogan">' + l.slogan + "</p></div></div>" +
    "<p class=\"texte\">" + l.texte + "</p>" +
    '<ul class="points">' + l.points.map(p => "<li>" + p + "</li>").join("") + "</ul>" +
    '<div class="offres"><div><b>Gratuit</b><span>' + l.gratuit + '</span></div><div class="prem"><b>★ Premium</b><span>' + l.premium + "</span></div></div>" +
    (l.dev ? '<div class="telecharger dev" aria-disabled="true"><span>En développement</span><small>Bientôt disponible</small></div>'  // no link until it goes public
           : '<a class="telecharger" id="dl-' + k + '" href="' + l.lien + '" rel="noopener"><span>Télécharger pour Windows</span><small id="v-' + k + '">Windows 10 et 11 · gratuit</small></a>') +
    '<details><summary>Comment l\'installer ?</summary><ol>' + l.etapes.map(e => "<li>" + e + "</li>").join("") + "</ol>" +
    "<p class=\"note\">Si Windows affiche « Windows a protégé votre ordinateur » : Informations complémentaires, puis Exécuter quand même." + (l.note ? " " + l.note : "") + "</p></details></section>";
  return "<!doctype html>\n<html lang=\"fr\"><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">" +
    "<title>Visxeur · Télécharger Visxeur Audio, VX Optic et VX Cross</title><meta name=\"description\" content=\"Visxeur Audio : mixeur audio pour Discord et tes jeux. VX Optic : filtre d'écran pour tes jeux. VX Cross : réticule personnalisable. Téléchargement gratuit pour Windows.\">" +
    '<meta name="theme-color" content="#07070b"><link rel="icon" href="' + VX_LOGOS.audio + '">' +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700;800&display=swap" rel="stylesheet">' +
    "<style>" + VX_CSS_DL + "</style></head><body>" +
    '<main><div class="marque"><img src="' + VX_LOGOS.audio + '" width="28" height="28" alt=""><img src="' + VX_LOGOS.optic + '" width="28" height="28" alt=""><img src="' + VX_LOGOS.cross + '" width="28" height="28" alt=""><b>VISXEUR</b></div>' +
    "<h1>Télécharge ton logiciel</h1><p class=\"intro\">Trois logiciels Windows, un seul compte. Choisis le tien.</p>" +
    '<div class="onglets" role="tablist"><button type="button" role="tab" data-tab="audio" aria-selected="true">Visxeur Audio</button><button type="button" role="tab" data-tab="optic" aria-selected="false">VX Optic</button><button type="button" role="tab" data-tab="cross" aria-selected="false">VX Cross</button></div>' +
    carte("audio", VX_LOGICIELS.audio) + carte("optic", VX_LOGICIELS.optic) + carte("cross", VX_LOGICIELS.cross) +
    '<p class="pied">2 h de Premium offertes à la création du compte. Premium : rôle Premium sur le Discord Visstick.' +
    (discord ? ' <a href="' + vxEsc(discord) + '" rel="noopener">Rejoindre le Discord</a>' : "") + "</p></main>" +
    "<script>" + VX_JS_DL + "</script></body></html>";
}

const VX_CSS_DL = `
:root{--m:#ff4fd8;--c:#4cd2ff;--bg:#07070b;--carte:#0e0e15;--bord:rgba(255,255,255,.09);--t:#f4f4f8;--d:#9a9aae}
*{box-sizing:border-box}html{background:var(--bg)}
body{margin:0;min-height:100vh;color:var(--t);font:15px/1.55 Inter,system-ui,Segoe UI,sans-serif;
  background:radial-gradient(900px 420px at 50% -80px,rgba(255,79,216,.16),transparent 70%),radial-gradient(700px 380px at 85% 0,rgba(76,210,255,.10),transparent 70%),var(--bg)}
main{max-width:760px;margin:0 auto;padding:44px 20px 60px;text-align:center}
.marque{display:inline-flex;align-items:center;gap:8px;font-size:13px;letter-spacing:.22em;color:var(--d)}
.marque img{border-radius:8px}.marque b{margin-left:4px;font-weight:700;color:var(--t)}
h1{margin:22px 0 6px;font-size:clamp(30px,6vw,44px);font-weight:800;letter-spacing:-.02em;background:linear-gradient(90deg,var(--m),var(--c));-webkit-background-clip:text;background-clip:text;color:transparent}
.intro{margin:0 0 26px;color:var(--d)}
.onglets{display:inline-flex;gap:6px;padding:5px;border:1px solid var(--bord);border-radius:999px;background:rgba(255,255,255,.03);margin-bottom:22px}
.onglets button{font:inherit;font-weight:600;color:var(--d);background:none;border:0;border-radius:999px;padding:10px 22px;cursor:pointer;transition:.15s}
.onglets button:hover{color:var(--t)}
.onglets button[aria-selected=true]{color:#fff;background:linear-gradient(90deg,rgba(255,79,216,.28),rgba(76,210,255,.28));box-shadow:inset 0 0 0 1px rgba(255,255,255,.14)}
.carte{text-align:left;background:var(--carte);border:1px solid var(--bord);border-radius:22px;padding:28px;box-shadow:0 20px 60px rgba(0,0,0,.45)}
.carte[hidden]{display:none}
.tete{display:flex;align-items:center;gap:16px}.tete img{border-radius:16px}
h2{margin:0;font-size:26px;font-weight:800;letter-spacing:-.01em}.slogan{margin:2px 0 0;color:var(--d)}
.texte{margin:18px 0 6px;font-size:16px}
.points{list-style:none;margin:14px 0 0;padding:0;display:grid;grid-template-columns:1fr 1fr;gap:9px 22px}
.points li{position:relative;padding-left:24px;font-size:14px;color:#d9d9e6}
.points li:before{content:"✓";position:absolute;left:0;top:0;font-weight:800;background:linear-gradient(90deg,var(--m),var(--c));-webkit-background-clip:text;background-clip:text;color:transparent}
.offres{display:grid;grid-template-columns:1fr 1fr;gap:12px;margin:22px 0}
.offres>div{border:1px solid var(--bord);border-radius:14px;padding:13px 15px;background:rgba(255,255,255,.02)}
.offres b{display:block;font-size:13px;margin-bottom:3px}.offres span{font-size:13px;color:var(--d)}
.offres .prem{border-color:rgba(255,196,77,.35)}.offres .prem b{color:#ffc44d}
.telecharger{display:flex;flex-direction:column;align-items:center;gap:2px;padding:16px 22px;border-radius:16px;text-decoration:none;color:#0a0a10;
  background:linear-gradient(90deg,var(--m),var(--c));box-shadow:0 10px 34px rgba(255,79,216,.28);transition:transform .15s,box-shadow .15s}
.telecharger:hover{transform:translateY(-2px);box-shadow:0 14px 42px rgba(76,210,255,.35)}
.telecharger span{font-size:17px;font-weight:800}.telecharger small{font-size:12.5px;font-weight:600;opacity:.75}
.telecharger.dev{background:rgba(255,255,255,.06);color:#c9c9d6;border:1px dashed rgba(255,255,255,.22);box-shadow:none;cursor:default}.telecharger.dev:hover{transform:none;box-shadow:none}
details{margin-top:16px;color:var(--d)}summary{cursor:pointer;font-weight:600;color:var(--t);font-size:14px}
details ol{margin:10px 0 0;padding-left:20px;font-size:14px}details li{margin:4px 0}
.note{margin:10px 0 0;font-size:12.5px}
.pied{margin:26px 0 0;font-size:13px;color:var(--d)}.pied a{color:var(--c)}
@media(max-width:620px){.points,.offres{grid-template-columns:1fr}.carte{padding:22px}}
`;

const VX_JS_DL = `
"use strict";
var DEPOT = "${VX_DEPOT}";
var onglets = document.querySelectorAll("[data-tab]"), cartes = document.querySelectorAll("[data-panel]");
function voir(n) {
  if (n !== "optic" && n !== "cross") n = "audio";
  onglets.forEach(function (b) { b.setAttribute("aria-selected", b.dataset.tab === n ? "true" : "false"); });
  cartes.forEach(function (c) { c.hidden = c.dataset.panel !== n; });
  history.replaceState(null, "", "#" + n);
}
onglets.forEach(function (b) { b.addEventListener("click", function () { voir(b.dataset.tab); }); });
voir(location.hash.replace("#", ""));
document.querySelectorAll(".telecharger").forEach(function (a) {
  a.addEventListener("click", function () {
    fetch("/visxeur/telecharger/clic", { method: "POST", keepalive: true, headers: { "X-Visxeur": "1", "Content-Type": "application/json" }, body: JSON.stringify({ app: a.id.replace("dl-", "") }) }).catch(function () {});
  });
});
// Dernière version : lue chez GitHub par le navigateur du visiteur (sans clé). Sans réponse, les liens de repli restent valables.
fetch("https://api.github.com/repos/" + DEPOT + "/releases?per_page=30").then(function (r) { return r.json(); }).then(function (l) {
  if (!Array.isArray(l)) return;
  function dernier(prefixe, fichier) {
    for (var i = 0; i < l.length; i++) {
      var r = l[i];
      if (r.draft || r.prerelease || r.tag_name.indexOf(prefixe) !== 0 || !/^\\d/.test(r.tag_name.slice(prefixe.length))) continue;
      for (var j = 0; j < r.assets.length; j++) if (r.assets[j].name === fichier) return { version: r.tag_name.slice(prefixe.length), url: r.assets[j].browser_download_url };
    }
    return null;
  }
  [["audio", "v", "VisxeurAudio.exe"], ["optic", "optic-v", "VXOptic.exe"]].forEach(function (x) {
    var d = dernier(x[1], x[2]);
    if (!d) return;
    document.getElementById("dl-" + x[0]).href = d.url;
    document.getElementById("v-" + x[0]).textContent = "Version " + d.version + " · Windows 10 et 11 · gratuit";
  });
}).catch(function () {});
`;

const VX_CORPS = `
<section id="connexion">
  <div class="carte-connexion">
    <svg class="logo"><use href="#logo"/></svg>
    <h1 class="nacre">Visxeur</h1>
    <p id="vx-sous">Ton compte pour Visxeur Audio, VX Optic et VX Cross</p>
    <div id="vx-contenu" style="display:grid;gap:10px;width:100%"><p class="chargement">Chargement…</p></div>
    <div class="message-connexion" id="vx-msg" role="status"></div>
    <small>Premium : rôle Premium sur le Discord Visstick, compte Discord lié.</small>
  </div>
</section>
<script>
"use strict";
var BOT_ID = "__BOT_ID__", ADRESSE = "__ADRESSE__";
function $(s) { return document.querySelector(s); }
function e(s) { return String(s == null ? "" : s).replace(/[&<>"']/g, function (c) { return { "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]; }); }
function msg(t, erreur) { $("#vx-msg").textContent = t || ""; $("#vx-msg").style.color = erreur ? "#ff6b6b" : ""; }
function api(chemin, corps) {
  return fetch(chemin, { method: corps === undefined ? "GET" : "POST", headers: { "X-Visxeur": "1", "Content-Type": "application/json" }, body: corps === undefined ? undefined : JSON.stringify(corps), credentials: "same-origin" })
    .catch(function () { throw new Error("Pas de connexion internet."); })
    .then(function (r) { return r.json().then(function (d) { if (!r.ok) throw new Error(d.erreur || "Erreur"); return d; }); });
}
var q = new URLSearchParams(location.search);
if (q.get("code")) { try { sessionStorage.setItem("vx_code", q.get("code")); } catch (err) {} }
if (q.get("erreur")) msg(q.get("erreur"), true);
if (q.get("code") || q.get("erreur")) history.replaceState(null, "", "/visxeur");
function codeAppli() { try { return sessionStorage.getItem("vx_code"); } catch (err) { return null; } }
var DISCORD_SVG = '<svg width="22" height="22"><use href="#discord"/></svg>';
function lienDiscord() {
  var aleat = "vx" + Array.from(crypto.getRandomValues(new Uint8Array(16)), function (b) { return b.toString(16).padStart(2, "0"); }).join("");
  try { sessionStorage.setItem("vx_etat", aleat); } catch (err) {}
  location.href = "https://discord.com/oauth2/authorize?client_id=" + BOT_ID + "&response_type=token&scope=identify&redirect_uri=" + encodeURIComponent(ADRESSE) + "&state=" + aleat;
}
function afficher(d) {
  var c = $("#vx-contenu"), code = codeAppli(), h = "";
  if (!d.connecte) {
    $("#vx-sous").textContent = code ? "Connecte-toi pour activer l'appli Visxeur sur ton PC" : "Crée ton compte ou connecte-toi";
    if (d.google) h += '<a class="btn btn-nacre btn-large" href="/visxeur/google">Continuer avec Google</a>';
    h += '<a class="btn ' + (d.google ? "btn-discret" : "btn-nacre") + ' btn-large" id="vx-discord" href="#">' + DISCORD_SVG + "Continuer avec Discord</a>";
    c.innerHTML = h;
    $("#vx-discord").addEventListener("click", function (ev) { ev.preventDefault(); lienDiscord(); });
    return;
  }
  $("#vx-sous").innerHTML = "Connecté : <b>" + e(d.nom) + "</b>" + (d.email ? " · " + e(d.email) : "");
  h += '<p style="margin:0;font-weight:700">' + (d.ceo ? "CEO : accès complet ✓" : d.essai_fin ? "Essai Premium : encore " + Math.max(1, Math.ceil((d.essai_fin - Date.now()) / 3600000)) + " h ✓" : d.premium ? "Premium actif ✓" : "Basic : version gratuite") + "</p>";
  if (code) h += '<button class="btn btn-nacre btn-large" id="vx-valider" type="button">Activer l’appli sur ce PC</button>';
  if (!d.discord) h += '<a class="btn ' + (code ? "btn-discret" : "btn-nacre") + ' btn-large" id="vx-discord" href="#">' + DISCORD_SVG + "Lier mon Discord</a>";
  else h += '<p style="margin:0;color:var(--doux)">Discord lié : ' + e(d.discord) + "</p>";
  if (!d.premium) h += '<a class="btn btn-discret btn-large" href="' + e(d.invitation) + '" target="_blank" rel="noopener">Passer Premium sur le Discord</a>';
  h += '<button class="btn btn-discret" id="vx-sortir" type="button">Se déconnecter</button>';
  c.innerHTML = h;
  if ($("#vx-discord")) $("#vx-discord").addEventListener("click", function (ev) { ev.preventDefault(); lienDiscord(); });
  if ($("#vx-valider")) $("#vx-valider").addEventListener("click", function () {
    api("/visxeur/api/appareil/valider", { code: code }).then(function () {
      try { sessionStorage.removeItem("vx_code"); } catch (err) {}
      msg("C'est bon ! Retourne dans l'appli Visxeur, tu es connecté.");
      charger();
    }).catch(function (err) { msg(err.message, true); });
  });
  $("#vx-sortir").addEventListener("click", function () { api("/visxeur/api/deconnexion", {}).then(charger); });
}
function charger() { return api("/visxeur/api/moi").then(afficher).catch(function (err) { msg(err.message, true); }); }
var p = new URLSearchParams(location.hash.slice(1));
if (p.get("state") && /^vx/.test(p.get("state"))) {
  history.replaceState(null, "", "/visxeur");
  var attendu = null; try { attendu = sessionStorage.getItem("vx_etat"); } catch (err) {}
  if (p.get("error")) { msg("Connexion Discord annulée."); charger(); }
  else if (!attendu || attendu !== p.get("state")) { msg("Connexion expirée, réessaie.", true); charger(); }
  else api("/visxeur/api/discord", { token: p.get("access_token") }).then(charger).catch(function (err) { msg(err.message, true); charger(); });
} else charger();
</script>`;
