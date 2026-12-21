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
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_avis (id INTEGER PRIMARY KEY AUTOINCREMENT, compte_id INTEGER, app TEXT, version TEXT, note INTEGER, texte TEXT, cree INTEGER)"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_likes (config_id INTEGER, compte_id INTEGER, PRIMARY KEY (config_id, compte_id))"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_sons (config_id INTEGER, ordre INTEGER, morceau INTEGER, nom TEXT, data TEXT, PRIMARY KEY (config_id, ordre, morceau))"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_clips (config_id INTEGER PRIMARY KEY, salon TEXT, message TEXT, duree INTEGER, image BLOB, url TEXT, url_fin INTEGER DEFAULT 0)"),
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
  let clip;
  if (m === "GET" && (clip = p.match(/^\/visxeur\/clip\/(\d{1,12})(\.jpg)?$/))) return clip[2] ? vxClipImage(env, Number(clip[1])) : vxClipPage(env, request, Number(clip[1]));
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
    const app = d.app === "optic" || d.app === "cross" || d.app === "core" ? d.app : "audio";
    await env.DB.prepare("INSERT INTO vx_crashs (app, version, texte, cree) VALUES (?, ?, ?, ?)")
      .bind(app, String(d.version || "").slice(0, 20), String(d.texte || "").slice(0, 6000), Date.now()).run();
    await env.DB.prepare("DELETE FROM vx_crashs WHERE id <= (SELECT MAX(id) - 300 FROM vx_crashs)").run();
    return json({ ok: true });
  }
  if (p === "/visxeur/api/avis" && m === "POST") return vxAvis(env, request);
  if (p.startsWith("/visxeur/api/forum")) return vxForum(env, request, m, p);
  return json({ erreur: "Introuvable." }, 404);
}

// « Votre avis compte » : 1 à 5 étoiles et un mot, publiés par le bot dans #avis-client. Un avis par compte et par jour.
async function vxAvis(env, request) {
  const c = await vxCompteDe(env, request);
  if (!c) return json({ erreur: "Connecte-toi pour donner ton avis." }, 401);
  const d = await request.json().catch(() => ({}));
  const note = Number(d.note), mot = texte(d.texte, 500);
  if (!Number.isInteger(note) || note < 1 || note > 5) return json({ erreur: "Choisis une note de 1 à 5 étoiles." }, 400);
  const jour = Date.now() - 86400000;
  // Une seule requête : deux envois en même temps n'en laissent passer qu'un
  const a = await env.DB.prepare("INSERT INTO vx_avis (compte_id, app, version, note, texte, cree) SELECT ?, 'optic', ?, ?, ?, ? WHERE NOT EXISTS (SELECT 1 FROM vx_avis WHERE compte_id = ? AND cree > ?) RETURNING id")
    .bind(c.id, texte(d.version, 20), note, mot, Date.now(), c.id, jour).first();
  if (!a) return json({ erreur: "Tu as déjà donné ton avis aujourd'hui, merci ! Reviens demain." }, 429);
  const salon = await salonId(env, "avis-client") || await salonId(env, "avis-clients");
  // Le nom Google n'est jamais publié, seulement le compte Discord s'il est lié
  const r = salon && await discord(env, "POST", "/channels/" + salon + "/messages", { allowed_mentions: { parse: [] }, embeds: [{
    color: 0x2EE6A8, title: "⭐".repeat(note) + "☆".repeat(5 - note) + "  " + note + "/5",
    description: (mot ? mot + "\n\n" : "") + "— " + (c.discord_id ? "<@" + c.discord_id + ">" : "Un joueur"),
    footer: { text: "VX Optic " + texte(d.version, 20) }, timestamp: new Date().toISOString() }] });
  if (!r || !r.ok) {
    await env.DB.prepare("DELETE FROM vx_avis WHERE id = ?").bind(a.id).run();
    return json({ erreur: "L'avis n'a pas pu être publié sur le Discord, réessaie plus tard." }, 502);
  }
  return json({ ok: true });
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

// Clips de jeu : tout compte connecté en partage, 5 par jour. Le bot poste la vidéo dans le salon « clips » du Discord, le site n'en garde que l'image.
const VX_CLIP_OCTETS = 9.5 * 1024 * 1024, VX_CLIP_IMAGE = 60000, VX_CLIP_JOUR = 5;
const vxClipSupprimer = (env, id) => env.DB.batch(["vx_configs WHERE id", "vx_clips WHERE config_id", "vx_likes WHERE config_id"].map(t => env.DB.prepare("DELETE FROM " + t + " = ?").bind(id)));

async function vxClipSalon(env) {
  const id = await salonId(env, "clips");
  if (id) return id;
  const r = await discord(env, "POST", "/guilds/" + env.GUILD_ID + "/channels", { name: "clips", type: 0, topic: "Les clips partagés depuis VX Optic" });
  return r.ok ? r.data.id : null;
}

// Corps : l'image JPEG (X-Vignette octets) puis la vidéo MP4
async function vxClipPublier(env, request, c) {
  const q = new URL(request.url).searchParams, titre = texte(q.get("titre"), 60), duree = Math.round(Number(q.get("duree"))) || 0;
  const n = Number(request.headers.get("X-Vignette")), taille = Number(request.headers.get("Content-Length"));
  if (!titre) return json({ erreur: "Donne un titre." }, 400);
  if (!Number.isInteger(n) || n < 100 || n > VX_CLIP_IMAGE) return json({ erreur: "Clip illisible." }, 400);
  if (!(taille > 0) || taille > VX_CLIP_OCTETS + n) return json({ erreur: "Clip trop lourd pour Discord." }, 413);
  const corps = new Uint8Array(await request.arrayBuffer()), image = corps.slice(0, n), video = corps.subarray(n);
  const mp4 = video.length > 1000 && video.length <= VX_CLIP_OCTETS && String.fromCharCode(...video.subarray(4, 8)) === "ftyp";
  if (!mp4 || image[0] !== 0xff || image[1] !== 0xd8) return json({ erreur: "Clip illisible." }, 400);
  // Une seule requête : la place est prise avant l'envoi, deux envois en même temps ne dépassent pas la limite
  const f = await env.DB.prepare("INSERT INTO vx_configs (compte_id, titre, micro, casque, reglages, cree, type) SELECT ?, ?, '', '', '{}', ?, 'clip' " +
    "WHERE (SELECT COUNT(*) FROM vx_configs WHERE compte_id = ? AND type = 'clip' AND cree > ?) < ? RETURNING id")
    .bind(c.id, titre, Date.now(), c.id, Date.now() - 86400000, VX_CLIP_JOUR).first();
  if (!f) return json({ erreur: "Tu as déjà partagé " + VX_CLIP_JOUR + " clips aujourd'hui. Reviens demain." }, 429);
  let ok = false;
  try {
    const salon = await vxClipSalon(env);
    if (salon) {
      const form = new FormData();
      form.append("payload_json", JSON.stringify({ allowed_mentions: { parse: [] }, embeds: [{ color: 0x8EA6FF, title: titre,
        description: (c.discord_id ? "<@" + c.discord_id + ">" : "Un joueur") + " · [Voir et partager](" + env.URL_BOT + "/visxeur/clip/" + f.id + ")", footer: { text: "Clip VX Optic" } }] }));
      form.append("files[0]", new Blob([video], { type: "video/mp4" }), "clip-" + f.id + ".mp4");
      const r = await fetch(API + "/channels/" + salon + "/messages", { method: "POST", headers: { Authorization: "Bot " + env.BOT_TOKEN, "User-Agent": "DiscordBot (https://visstick, 1.0)" }, body: form });
      const d = await r.json().catch(() => null);
      if (r.status === 404) await ecrire(env, "salon_clips", "");  // salon supprimé : cherché de nouveau au prochain partage
      if (r.ok && d && d.id) {
        await env.DB.prepare("INSERT INTO vx_clips (config_id, salon, message, duree, image) VALUES (?, ?, ?, ?, ?)").bind(f.id, salon, d.id, Math.max(0, Math.min(600, duree)), image).run();
        ok = true;
      }
    }
  } finally { if (!ok) await vxClipSupprimer(env, f.id); }
  return ok ? json({ ok: true, id: f.id, lien: env.URL_BOT + "/visxeur/clip/" + f.id }) : json({ erreur: "Discord a refusé le clip, réessaie plus tard." }, 502);
}

async function vxClipImage(env, id) {
  const k = await env.DB.prepare("SELECT image FROM vx_clips WHERE config_id = ?").bind(id).first();
  if (!k) return new Response("Introuvable", { status: 404 });
  return new Response(new Uint8Array(k.image), { headers: { "Content-Type": "image/jpeg", "Cache-Control": "public, max-age=604800, immutable", "X-Content-Type-Options": "nosniff" } });
}

// Les liens des fichiers Discord expirent : redemandés au plus une fois par heure. Message supprimé sur Discord = clip retiré du forum.
async function vxClipPage(env, request, id) {
  const k = await env.DB.prepare("SELECT k.*, f.titre, c.nom, c.discord_nom, (SELECT COUNT(*) FROM vx_likes l WHERE l.config_id = f.id) AS likes " +
    "FROM vx_clips k JOIN vx_configs f ON f.id = k.config_id JOIN vx_comptes c ON c.id = f.compte_id WHERE k.config_id = ?").bind(id).first();
  let url = k && k.url_fin > Date.now() ? k.url : "";
  if (k && !url) {
    const r = await discord(env, "GET", "/channels/" + k.salon + "/messages/" + k.message);
    const a = r.ok && r.data && r.data.attachments && r.data.attachments[0];
    if (a && /^https:\/\/(cdn|media)\.discordapp\.(com|net)\//.test(a.url)) {
      url = a.url;
      await env.DB.prepare("UPDATE vx_clips SET url = ?, url_fin = ? WHERE config_id = ?").bind(url, Date.now() + 3600000, id).run();
    } else if (r.code === 404 || (r.ok && !a)) await vxClipSupprimer(env, id);
  }
  if (url && !VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await env.DB.prepare("UPDATE vx_configs SET installs = installs + 1 WHERE id = ?").bind(id).run();
  const corps = url ? '<video controls autoplay playsinline poster="/visxeur/clip/' + id + '.jpg" src="' + vxEsc(url) + '"></video><h1>' + vxEsc(k.titre) + "</h1><p>" + vxEsc(k.discord_nom || k.nom || "Membre") + " · ♥ " + k.likes + "</p>"
                    : "<h1>Ce clip n'est plus disponible</h1><p>Il a été supprimé, ou Discord ne répond pas. Réessaie dans un instant.</p>";
  return new Response('<!doctype html><html lang="fr"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>' + (url ? vxEsc(k.titre) + " · " : "") + "Clip VX Optic</title><style>" +
    "body{margin:0;min-height:100vh;display:grid;place-items:center;background:#0e0f12;color:#f4f5f7;font:16px/1.5 Inter,Segoe UI,system-ui,sans-serif}main{width:min(1080px,100% - 32px);padding:24px 0}" +
    "video{width:100%;max-height:78vh;border-radius:16px;background:#000}h1{font-size:24px;margin:18px 0 2px;overflow-wrap:anywhere}p{margin:0;color:#969ca8}a{display:inline-block;margin-top:18px;color:#8ea6ff;font-weight:600;text-decoration:none}</style></head><body><main>" +
    corps + '<a href="/visxeur/telecharger#optic">Fais tes clips avec VX Optic</a></main></body></html>',
    { status: url ? 200 : 404, headers: Object.assign({}, VX_ENTETES, { "Content-Security-Policy": "default-src 'none'; style-src 'unsafe-inline'; img-src 'self'; media-src https://cdn.discordapp.com https://media.discordapp.net; base-uri 'none'; form-action 'none'; frame-ancestors 'none'" }) });
}

async function vxForum(env, request, m, p) {
  const c = await vxCompteDe(env, request);
  if (p === "/visxeur/api/forum" && m === "GET") {
    const q = new URL(request.url).searchParams, app = q.get("app");
    const types = app === "vision" ? ["vision", "vision"] : app === "cross" ? ["cross", "cross"] : app === "core" ? ["core", "core"] : app === "clip" ? ["clip", "clip"] : ["config", "soundboard"];  // one forum per app
    const ordre = q.get("tri") === "populaires" ? "likes DESC, f.installs DESC, f.id DESC" : "f.id DESC";  // never user text in the SQL
    const r = await env.DB.prepare("SELECT f.id, f.titre, f.micro, f.casque, f.cree, f.installs, f.compte_id, f.type, k.duree, c.nom, c.discord_nom, " +
      "(SELECT COUNT(*) FROM vx_sons s WHERE s.config_id = f.id AND s.morceau = 0) AS nb_sons, " +
      "(SELECT COUNT(*) FROM vx_likes l WHERE l.config_id = f.id) AS likes, " +
      "EXISTS (SELECT 1 FROM vx_likes l WHERE l.config_id = f.id AND l.compte_id = ?) AS aime, " +
      "CASE WHEN c.discord_id IN (?, ?) THEN 'ceo' WHEN c.premium = 1 THEN 'premium' ELSE '' END AS rang " +
      "FROM vx_configs f JOIN vx_comptes c ON c.id = f.compte_id LEFT JOIN vx_clips k ON k.config_id = f.id " +
      "WHERE COALESCE(f.type, 'config') IN (?, ?) AND (COALESCE(f.type, 'config') <> 'clip' OR k.message IS NOT NULL) ORDER BY " + ordre + " LIMIT 100")
      .bind(c ? c.id : 0, VX_CEO, env.PROPRIO || VX_CEO, types[0], types[1]).all();
    const ceo = vxEstCeo(env, c);
    return json({
      premium: c ? await vxPremium(env, c) : false,
      configs: r.results.map(x => ({ id: x.id, type: x.type || "config", sons: x.nb_sons || 0, titre: x.titre, micro: x.micro, casque: x.casque, cree: x.cree, installs: x.installs,
        duree: x.duree || 0, likes: x.likes, aime: !!x.aime, auteur: x.nom || x.discord_nom || "Membre", rang: x.rang, supprimable: !!c && (ceo || x.compte_id === c.id) })),
    });
  }
  if (!c) return json({ erreur: "Connecte-toi à ton compte Visxeur." }, 401);
  let r;
  if ((r = p.match(/^\/visxeur\/api\/forum\/(\d+)\/supprimer$/)) && m === "POST") {
    const f = await env.DB.prepare("SELECT f.compte_id, k.salon, k.message FROM vx_configs f LEFT JOIN vx_clips k ON k.config_id = f.id WHERE f.id = ?").bind(Number(r[1])).first();
    if (!f) return json({ erreur: "Config introuvable." }, 404);
    if (f.compte_id !== c.id && !vxEstCeo(env, c)) return json({ erreur: "Ce n'est pas ta config." }, 403);
    if (f.message) {
      const d = await discord(env, "DELETE", "/channels/" + f.salon + "/messages/" + f.message);
      if (!d.ok && d.code !== 404) return json({ erreur: "Discord n'a pas supprimé la vidéo, réessaie." }, 502);  // jamais retiré ici mais encore visible là-bas
    }
    await vxClipSupprimer(env, Number(r[1]));
    await env.DB.prepare("DELETE FROM vx_sons WHERE config_id = ?").bind(Number(r[1])).run();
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
  if (p === "/visxeur/api/forum/clip" && m === "POST") return vxClipPublier(env, request, c);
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
    const titre = texte(d.titre, 60), soundboard = d.type === "soundboard", type = soundboard ? "soundboard" : d.type === "vision" || d.type === "cross" || d.type === "core" ? d.type : "config";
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
    env.DB.prepare("SELECT CASE COALESCE(type, 'config') WHEN 'vision' THEN 'optic' WHEN 'clip' THEN 'optic' WHEN 'cross' THEN 'cross' WHEN 'core' THEN 'core' ELSE 'audio' END AS app, COUNT(*) AS publications, COALESCE(SUM(installs), 0) AS installs FROM vx_configs GROUP BY 1"),
    env.DB.prepare("SELECT app, version, texte, cree FROM vx_crashs ORDER BY id DESC LIMIT 60"),
    env.DB.prepare("SELECT jour, type, n FROM vx_visites WHERE jour >= ?").bind(depuis),
  ]);
  // 30 jours pleins (les jours sans visite valent 0) : vue = visites de la page, audio / optic / cross = clics sur « Télécharger »
  const jours = [];
  for (let i = 29; i >= 0; i--) jours.push({ jour: vxJour(Date.now() - i * 86400000), vue: 0, audio: 0, optic: 0, cross: 0 });
  for (const v of visites.results) { const j = jours.find(x => x.jour === v.jour); if (j) j[v.type] = v.n; }
  const parApp = { audio: { publications: 0, installs: 0 }, optic: { publications: 0, installs: 0 }, cross: { publications: 0, installs: 0 }, core: { publications: 0, installs: 0 } };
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
// Logos et captures : dans le dépôt, figés à une version publiée
const VX_IMAGES = "https://raw.githubusercontent.com/" + VX_DEPOT + "/optic-v0.11.0/banana-mixer/site/images/";
const VX_ENTETES_DL = Object.assign({}, VX_ENTETES, {
  "Content-Security-Policy": VX_ENTETES["Content-Security-Policy"].replace("connect-src 'self'", "connect-src 'self' https://api.github.com").replace("img-src 'self'", "img-src 'self' https://raw.githubusercontent.com"),
});
const VX_LOGICIELS = {
  audio: {
    nom: "Visxeur Audio", slogan: "Ta voix, propre et à ta façon.",
    texte: "Nettoie ton micro, change ta voix et lance tes sons en direct, sur Discord, en jeu et en stream.",
    points: [["Antibruit", "Clavier, ventilo et souffle disparaissent."], ["Voix", "Grave, Monstre, Aigu, Chipmunk ou UHQ."], ["Soundboard", "Tes sons sur la touche de ton choix, même en jeu."], ["Effets", "Égaliseur, porte et compresseur."]],
    gratuit: "3 sons, voix Grave et tous les réglages de base.",
    premium: "Sons illimités, toutes les voix, partage sur le forum.",
    etapes: ["Lance VisxeurAudio.exe", "Clique sur « Installer VB-CABLE automatiquement », puis redémarre ton PC", "Dans l'onglet Sortie, choisis ton micro et ton casque (point vert = connecté)", "Sur Discord, laisse ton micro sur « Par défaut »"],
    lien: "https://github.com/" + VX_DEPOT + "/releases/latest/download/VisxeurAudio.exe",
  },
  // Liens de repli : le script de la page met le vrai fichier de la dernière version
  optic: {
    nom: "VX Optic", slogan: "Ton écran, prêt pour jouer.",
    texte: "Vois mieux dans le noir, affiche ton réticule, garde tes meilleurs moments. Tout dans une seule appli.",
    points: [["Filtre", "Lumière et couleurs, avec des profils prêts à jouer."], ["Clips", "Une touche, et ta dernière action est enregistrée."], ["Réticule", "Le tien, au centre de l'écran."], ["Performance", "Résolution étirée, réglages Windows et NVIDIA."]],
    gratuit: "Filtre, réticule, clips, résolution et performance.",
    premium: "Visibilité, tonalité, couleurs au maximum, Mode nuit et Rust nuit.",
    etapes: ["Lance VXOptic.exe", "Choisis un profil (par exemple « Jeu »)", "Clique sur « Activer le filtre »"],
    note: "Le « fenêtré sans bordure » est le mode où tout marche le mieux. Avec le HDR de Windows activé, la luminosité ne s'applique pas. Certains anti-triche n'aiment pas les fenêtres par-dessus le jeu : utilise le réticule à tes risques.",
    lien: "https://github.com/" + VX_DEPOT + "/releases",
  },
  cross: { nom: "VX Cross", texte: "Le réticule seul, sans le reste. Il est déjà inclus dans VX Optic.", lien: "https://github.com/" + VX_DEPOT + "/releases" },
};
const vxEsc = s => String(s).replace(/[&<>"']/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));

function vxTelecharger(env) {
  const discord = /^https:\/\/[^\s"<>]+$/.test(env.INVITATION || "") ? env.INVITATION : "";
  const logo = (k, t) => '<img src="' + VX_IMAGES + "logo-" + k + '.webp" width="' + t + '" height="' + t + '" alt="">';
  const bouton = (k, l) => '<a class="telecharger" id="dl-' + k + '" href="' + l.lien + '" rel="noopener">Télécharger</a><small id="v-' + k + '">Windows 10 et 11</small>';
  const produit = (k, l) => '<section class="produit" id="' + k + '"><div class="tete">' + logo(k, 56) + "<div><h2>" + l.nom + "</h2><p>" + l.slogan + "</p></div></div>" +
    '<img class="capture" src="' + VX_IMAGES + k + '.webp" width="1300" height="820" alt="Fenêtre de ' + l.nom + '">' +
    '<div class="bas"><div><p class="texte">' + l.texte + "</p>" + bouton(k, l) + "</div>" +
    "<dl>" + l.points.map(p => "<div><dt>" + p[0] + "</dt><dd>" + p[1] + "</dd></div>").join("") + "</dl></div>" +
    '<p class="offre"><b>Gratuit</b> ' + l.gratuit + '</p><p class="offre"><b class="prem">Premium</b> ' + l.premium + "</p>" +
    "<details><summary>Installation</summary><ol>" + l.etapes.map(e => "<li>" + e + "</li>").join("") + "</ol>" +
    "<p>Si Windows affiche « Windows a protégé votre ordinateur » : Informations complémentaires, puis Exécuter quand même." + (l.note ? " " + l.note : "") + "</p></details></section>";
  const { audio, optic, cross } = VX_LOGICIELS;
  return "<!doctype html>\n<html lang=\"fr\"><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">" +
    "<title>Visxeur · Télécharger Visxeur Audio et VX Optic</title><meta name=\"description\" content=\"Visxeur Audio : ta voix et tes sons sur Discord et en jeu. VX Optic : filtre d'écran, clips et réticule pour tes jeux. Gratuit, pour Windows.\">" +
    '<meta name="theme-color" content="#0e0f12"><link rel="icon" href="' + VX_IMAGES + 'logo-audio.webp">' +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700&display=swap" rel="stylesheet">' +
    "<style>" + VX_CSS_DL + "</style></head><body>" +
    '<header><b>Visxeur</b><nav><a href="#audio">Audio</a><a href="#optic">Optic</a>' + (discord ? '<a href="' + vxEsc(discord) + '" rel="noopener">Discord</a>' : "") + "</nav></header>" +
    '<main><h1>Le son et l\'image, réglés pour jouer.</h1><p class="intro">Deux applis Windows gratuites, un seul compte.</p>' +
    produit("audio", audio) + produit("optic", optic) +
    '<section class="petit" id="cross">' + logo("cross", 44) + "<div><h3>" + cross.nom + "</h3><p>" + cross.texte + '</p></div><div class="fin">' + bouton("cross", cross) + "</div></section>" +
    '<p class="pied">2 h de Premium offertes à la création du compte. Ensuite, Premium vient du rôle Premium sur le Discord Visstick.</p></main>' +
    "<script>" + VX_JS_DL + "</script></body></html>";
}

const VX_CSS_DL = `
:root{--fond:#0e0f12;--carte:#17191e;--t:#f4f5f7;--d:#969ca8}
#audio{--a:#ff7ac0}#optic{--a:#8ea6ff}#cross{--a:#f4f5f7}
*{box-sizing:border-box}html{background:var(--fond);scroll-behavior:smooth}
body{margin:0;color:var(--t);font:16px/1.55 Inter,system-ui,Segoe UI,sans-serif}
header,main{max-width:1080px;margin:0 auto;padding:0 24px}
header{display:flex;justify-content:space-between;align-items:center;height:72px}header b{font-size:18px}
nav{display:flex;gap:24px}nav a{color:var(--d);text-decoration:none;font-weight:500}nav a:hover{color:var(--t)}
h1{margin:64px 0 12px;max-width:13em;font-size:clamp(34px,6vw,60px);line-height:1.08;font-weight:700;letter-spacing:-.03em}
.intro{margin:0 0 56px;font-size:19px;color:var(--d)}
.produit{background:var(--carte);border-radius:24px;padding:36px;margin-bottom:28px;scroll-margin-top:20px}
.tete{display:flex;align-items:center;gap:16px;margin-bottom:28px}.tete p,.petit p{margin:0;color:var(--d)}
h2{margin:0;font-size:28px;letter-spacing:-.02em;line-height:1.2}h3{margin:0;font-size:18px}
.capture{display:block;width:100%;height:auto;border-radius:14px;background:var(--fond)}
.bas{display:grid;grid-template-columns:5fr 6fr;gap:48px;margin:32px 0 28px}
.texte{margin:0 0 22px;font-size:18px}
.telecharger{display:inline-block;padding:14px 30px;border-radius:12px;background:var(--a);color:#101114;font-weight:700;text-decoration:none}
.telecharger:hover{filter:brightness(1.1)}a:focus-visible,summary:focus-visible{outline:2px solid var(--t);outline-offset:3px}
small{display:block;margin-top:10px;font-size:13px;color:var(--d)}
dl{display:grid;grid-template-columns:1fr 1fr;gap:20px 28px;margin:0}dt{font-weight:600}dd{margin:2px 0 0;color:var(--d);font-size:15px}
.offre{margin:0 0 6px;color:var(--d);font-size:15px}.offre b{display:inline-block;min-width:84px;color:var(--t)}.offre .prem{color:#ffc44d}
details{margin-top:20px;color:var(--d);font-size:15px}summary{cursor:pointer;color:var(--t);font-weight:600}details ol{margin:12px 0;padding-left:20px}
.petit{display:flex;align-items:center;gap:18px;background:var(--carte);border-radius:24px;padding:24px 36px}.petit .fin{margin-left:auto;text-align:right;flex:none}
.petit .telecharger{padding:10px 20px;background:#2a2d35;color:var(--t)}
.pied{margin:32px 0 64px;font-size:14px;color:var(--d)}
@media(max-width:760px){.bas{grid-template-columns:1fr;gap:28px}.produit{padding:22px}.petit{flex-wrap:wrap;padding:22px}.petit .fin{margin-left:0;text-align:left}h1{margin-top:32px}.intro{margin-bottom:36px}}
@media(max-width:420px){dl{grid-template-columns:1fr}}
@media(prefers-reduced-motion:reduce){html{scroll-behavior:auto}}
`;

const VX_JS_DL = `
"use strict";
var DEPOT = "${VX_DEPOT}";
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
  [["audio", "v", "VisxeurAudio.exe"], ["optic", "optic-v", "VXOptic.exe"], ["cross", "cross-v", "VXCross.exe"]].forEach(function (x) {
    var d = dernier(x[1], x[2]);
    if (!d) return;
    document.getElementById("dl-" + x[0]).href = d.url;
    document.getElementById("v-" + x[0]).textContent = "Version " + d.version + " · Windows 10 et 11";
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
