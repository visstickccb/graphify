// =====================================================================
//  Visxeur Audio et Visxeur Vision : un seul compte (Google ou Discord), Premium = rôle Discord, connexion des applis Windows
//  Pages : /visxeur (compte). API : /visxeur/api/... ; l'onglet « Visxeur » du panel lit /api/visxeur.
//  Google : variables GOOGLE_CLIENT_ID et secret GOOGLE_CLIENT_SECRET (sans elles, seul Discord est proposé).
//  S'insère dans le worker visstick-communaute (réutilise json, cookieDe, empreinteJeton, hex, discord, API, PAGE_PANEL).
// =====================================================================
const VX_SERVEUR = "1578928497005568204", VX_ROLE_PREMIUM = "1579610610432217209", VX_CEO = "805183404056379463";
const VX_SESSION_JOURS = 365, VX_CODE_MIN = 10, VX_SONS_GRATUITS = 3, VX_ESSAI_MS = 12 * 3600000;
const VX_LETTRES = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
let vxTablesPretes = false;

async function vxTables(env) {
  if (vxTablesPretes) return;
  await env.DB.batch([
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_comptes (id INTEGER PRIMARY KEY AUTOINCREMENT, google_id TEXT UNIQUE, email TEXT, nom TEXT, discord_id TEXT UNIQUE, discord_nom TEXT, premium INTEGER DEFAULT 0, premium_verifie INTEGER DEFAULT 0, rang_manuel TEXT, cree INTEGER, vu INTEGER)"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_sessions (jeton TEXT PRIMARY KEY, compte_id INTEGER, expire INTEGER, type TEXT)"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_appareils (code TEXT PRIMARY KEY, compte_id INTEGER, jeton TEXT, expire INTEGER)"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_configs (id INTEGER PRIMARY KEY AUTOINCREMENT, compte_id INTEGER, titre TEXT, micro TEXT, casque TEXT, reglages TEXT, cree INTEGER, installs INTEGER DEFAULT 0)"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_crashs (id INTEGER PRIMARY KEY AUTOINCREMENT, app TEXT, version TEXT, texte TEXT, cree INTEGER)"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_likes (config_id INTEGER, compte_id INTEGER, PRIMARY KEY (config_id, compte_id))"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_sons (config_id INTEGER, ordre INTEGER, morceau INTEGER, nom TEXT, data TEXT, PRIMARY KEY (config_id, ordre, morceau))"),
  ]);
  await env.DB.prepare("ALTER TABLE vx_comptes ADD COLUMN rang_manuel TEXT").run().catch(() => {}); // anciennes bases
  await env.DB.prepare("ALTER TABLE vx_configs ADD COLUMN type TEXT DEFAULT 'config'").run().catch(() => {});
  await env.DB.prepare("ALTER TABLE vx_comptes ADD COLUMN essai_fin INTEGER").run().catch(() => {});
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
  if (c.rang_manuel === "basic") return false;
  if ((c.essai_fin || 0) > Date.now()) return true;  // essai Premium de 12 h à la création du compte
  if (!c.discord_id) return false;
  if (c.discord_id === VX_CEO || c.discord_id === env.PROPRIO) { // CEO : accès complet sans rôle
    if (!c.premium) await env.DB.prepare("UPDATE vx_comptes SET premium = 1, premium_verifie = ? WHERE id = ?").bind(Date.now(), c.id).run();
    return true;
  }
  if (Date.now() - (c.premium_verifie || 0) < 120000) return !!c.premium;
  const r = await discord(env, "GET", "/guilds/" + VX_SERVEUR + "/members/" + c.discord_id);
  if (!r.ok && r.code !== 404) return !!c.premium; // Discord indisponible : on garde le dernier état connu
  const p = r.ok && Array.isArray(r.data && r.data.roles) && r.data.roles.includes(VX_ROLE_PREMIUM);
  await env.DB.prepare("UPDATE vx_comptes SET premium = ?, premium_verifie = ? WHERE id = ?").bind(p ? 1 : 0, Date.now(), c.id).run();
  return p;
}

async function vxMoi(env, c) {
  const premium = await vxPremium(env, c);
  return {
    connecte: true, nom: c.nom || c.email || c.discord_nom || "Mon compte", email: c.email || null,
    discord: c.discord_nom || null, google: !!c.google_id, premium, ceo: vxEstCeo(env, c),
    essai_fin: (c.essai_fin || 0) > Date.now() && !c.rang_manuel ? c.essai_fin : null,
    limites: { sons: premium ? null : VX_SONS_GRATUITS, voix: premium ? "toutes" : "grave" },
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
    const app = d.app === "optic" ? "optic" : "audio";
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
    const q = new URL(request.url).searchParams, vision = q.get("app") === "vision";
    const ordre = q.get("tri") === "populaires" ? "likes DESC, f.installs DESC, f.id DESC" : "f.id DESC";  // never user text in the SQL
    const r = await env.DB.prepare("SELECT f.id, f.titre, f.micro, f.casque, f.cree, f.installs, f.compte_id, f.type, c.nom, c.discord_nom, " +
      "(SELECT COUNT(*) FROM vx_sons s WHERE s.config_id = f.id AND s.morceau = 0) AS nb_sons, " +
      "(SELECT COUNT(*) FROM vx_likes l WHERE l.config_id = f.id) AS likes, " +
      "EXISTS (SELECT 1 FROM vx_likes l WHERE l.config_id = f.id AND l.compte_id = ?) AS aime, " +
      "CASE WHEN c.discord_id IN (?, ?) THEN 'ceo' WHEN c.premium = 1 THEN 'premium' ELSE '' END AS rang " +
      "FROM vx_configs f JOIN vx_comptes c ON c.id = f.compte_id WHERE (COALESCE(f.type, 'config') = 'vision') = ? ORDER BY " + ordre + " LIMIT 100")
      .bind(c ? c.id : 0, VX_CEO, env.PROPRIO || VX_CEO, vision ? 1 : 0).all();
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
    const titre = texte(d.titre, 60), soundboard = d.type === "soundboard", type = soundboard ? "soundboard" : d.type === "vision" ? "vision" : "config";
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
  const [liste, chiffres, forum, crashs] = await env.DB.batch([
    env.DB.prepare("SELECT id, email, nom, discord_nom, discord_id, google_id IS NOT NULL AS google, premium, rang_manuel, cree, vu, COALESCE(essai_fin, 0) AS essai_fin, " +
      "CASE WHEN rang_manuel = 'ceo' OR discord_id IN (?, ?) THEN 'ceo' WHEN rang_manuel = 'premium' OR (rang_manuel IS NULL AND premium = 1) THEN 'premium' ELSE 'basic' END AS rang " +
      "FROM vx_comptes ORDER BY COALESCE(vu, cree) DESC LIMIT 300").bind(VX_CEO, ceo),
    env.DB.prepare("SELECT COUNT(*) AS total, COALESCE(SUM(premium), 0) AS premium, COALESCE(SUM(discord_id IS NOT NULL), 0) AS discord, COALESCE(SUM(cree > ?), 0) AS nouveaux, COALESCE(SUM(vu > ?), 0) AS actifs FROM vx_comptes").bind(semaine, semaine),
    env.DB.prepare("SELECT COALESCE(type, 'config') = 'vision' AS optic, COUNT(*) AS publications, COALESCE(SUM(installs), 0) AS installs FROM vx_configs GROUP BY 1"),
    env.DB.prepare("SELECT app, version, texte, cree FROM vx_crashs ORDER BY id DESC LIMIT 60"),
  ]);
  const parApp = { audio: { publications: 0, installs: 0 }, optic: { publications: 0, installs: 0 } };
  for (const r of forum.results) parApp[r.optic ? "optic" : "audio"] = { publications: r.publications, installs: r.installs };
  const comptes = liste.results.map(c => ({ id: c.id, email: c.email, nom: c.nom, discord: c.discord_nom, discord_lie: !!c.discord_id,
    google: !!c.google, premium: c.rang !== "basic", rang: c.rang, essai: !c.rang_manuel && c.essai_fin > Date.now(), manuel: c.rang_manuel || "", cree: c.cree, vu: c.vu }));
  return Object.assign({ comptes, forum: parApp, crashs: crashs.results, lien: env.URL_BOT + "/visxeur", google: !!env.GOOGLE_CLIENT_ID }, chiffres.results[0]);
}

// Le propriétaire fixe le statut d'un compte depuis le panel : "basic", "premium", "ceo", ou "" pour revenir au rôle Discord
async function vxDefinirRang(env, id, rang) {
  await vxTables(env);
  if (!["", "basic", "premium", "ceo"].includes(rang)) return { erreur: "Statut inconnu." };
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

const VX_CORPS = `
<section id="connexion">
  <div class="carte-connexion">
    <svg class="logo"><use href="#logo"/></svg>
    <h1 class="nacre">Visxeur</h1>
    <p id="vx-sous">Ton compte pour Visxeur Audio et VX Optic</p>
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
