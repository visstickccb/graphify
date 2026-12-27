// =====================================================================
//  Visxeur Audio et Visxeur Vision : un seul compte (Google ou Discord), Premium = rôle Discord, connexion des applis Windows
//  Pages : /visxeur (compte). API : /visxeur/api/... ; l'onglet « Visxeur » du panel lit /api/visxeur.
//  Google : variables GOOGLE_CLIENT_ID et secret GOOGLE_CLIENT_SECRET (sans elles, seul Discord est proposé).
//  S'insère dans le worker visstick-communaute (réutilise json, cookieDe, empreinteJeton, hex, discord, API, PAGE_PANEL).
// =====================================================================
const VX_COURT = "vx.visstickcb.workers.dev/"; // l'adresse à taper, montrée dans les images et les vidéos : un petit worker « vx » qui renvoie vers /visxeur/…
const VX_SERVEUR = "1578928497005568204", VX_ROLE_PREMIUM = "1579610610432217209", VX_CEO = "805183404056379463";
const VX_SESSION_JOURS = 365, VX_CODE_MIN = 10, VX_SONS_GRATUITS = 3, VX_SONS_BOOSTER = 5;
const VX_ROLE_CREATOR = "1578930906968887299", VX_ROLE_COCREATOR = "1586103986556117012", VX_ROLE_STAFF = "1578930907983777853", VX_ROLE_INVESTOR = "1586103987860676698", VX_ROLE_STREAMER = "1585084756213637315", VX_ROLE_BOOSTER = "1580993369331470487";
// Les grades, du plus haut au plus bas : [nom pour les applis et le panel, colonne du compte, rôle Discord, saturation et vibrance maximum dans VX Optic, nom affiché, couleur].
// Tous ouvrent ce que Premium ouvre, sauf Booster : 5 sons, voix UHQ, compresseur. "ceo" s'affiche « Creator » : les applis déjà installées connaissent ce mot-là
const VX_GRADES = [
  ["ceo", "createur", VX_ROLE_CREATOR, 150, "Creator", 0xFF4D5E],
  ["cocreator", "cocreator", VX_ROLE_COCREATOR, 150, "Co-Creator", 0x6F7DFF],
  ["staff", "staff", VX_ROLE_STAFF, 150, "Staff", 0x7FD0FF],
  ["investor", "investor", VX_ROLE_INVESTOR, 150, "Investisseur", 0x2BFF5B],
  ["streamer", "streamer", VX_ROLE_STREAMER, 120, "Streamer", 0xFF8A3D],
  ["premium", "premium", VX_ROLE_PREMIUM, 150, "Premium", 0xFFC857],
  ["booster", "booster", VX_ROLE_BOOSTER, 62, "Booster", 0xB44CFF],
];
const vxGrade = rang => VX_GRADES.find(g => g[0] === rang) || ["basic", "", "", 50, "Basic", 0x5B616D];
const vxColonnes = VX_GRADES.map(g => g[1]);
const vxEquipe = roles => roles.includes(VX_ROLE_STAFF) || roles.includes(VX_ROLE_COCREATOR); // le Co-Creator peut tout ce que peut le Staff
const VX_SALON_AVIS = "1581349642166341712";    // #avis-appli : par son numéro, le salon peut changer de nom
// Le grade d'un compte (deux ? : les comptes Discord du propriétaire)
const VX_RANG = "CASE WHEN c.rang_manuel = 'ceo' OR c.discord_id IN (?, ?) OR (c.rang_manuel IS NULL AND c.createur = 1) THEN 'ceo' " +
  VX_GRADES.slice(1).map(([r]) => "WHEN c.rang_manuel = '" + r + "' OR (c.rang_manuel IS NULL AND c." + r + " = 1) THEN '" + r + "' ").join("") + "ELSE 'basic' END AS rang ";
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
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_defis (jour TEXT, jeu TEXT, score INTEGER, n INTEGER DEFAULT 0, PRIMARY KEY (jour, jeu, score))"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_duels (code TEXT PRIMARY KEY, graine INTEGER, cree INTEGER, cle_a TEXT, cle_b TEXT, vu_a INTEGER, vu_b INTEGER, etat_a TEXT, etat_b TEXT, depart INTEGER, gagnant TEXT, suite TEXT)"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_bases (g TEXT, jour INTEGER, qui TEXT, nom TEXT, d INTEGER, e INTEGER, cree INTEGER, PRIMARY KEY (g, jour, qui))"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_duos (salon TEXT, qui TEXT, nom TEXT, code TEXT, cree INTEGER, PRIMARY KEY (salon, qui))"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_crashs (id INTEGER PRIMARY KEY AUTOINCREMENT, app TEXT, version TEXT, texte TEXT, cree INTEGER)"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_avis (id INTEGER PRIMARY KEY AUTOINCREMENT, compte_id INTEGER, app TEXT, version TEXT, note INTEGER, texte TEXT, cree INTEGER)"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_likes (config_id INTEGER, compte_id INTEGER, PRIMARY KEY (config_id, compte_id))"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_sons (config_id INTEGER, ordre INTEGER, morceau INTEGER, nom TEXT, data TEXT, PRIMARY KEY (config_id, ordre, morceau))"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_clips (config_id INTEGER PRIMARY KEY, salon TEXT, message TEXT, duree INTEGER, image BLOB, url TEXT, url_fin INTEGER DEFAULT 0)"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_sauvegardes (compte_id INTEGER, app TEXT, pc TEXT, donnees TEXT, maj INTEGER, PRIMARY KEY (compte_id, app))"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_codes (code TEXT PRIMARY KEY, compte_id INTEGER UNIQUE)"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_profils (code TEXT PRIMARY KEY, compte_id INTEGER, nom TEXT, reglages TEXT, cree INTEGER)"),
    // Par compte Discord et non par compte Visxeur : supprimer son compte ne permet pas d'être invité deux fois
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_parrainages (filleul TEXT PRIMARY KEY, parrain_id INTEGER, cree INTEGER)"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS gw (id INTEGER PRIMARY KEY AUTOINCREMENT, titre TEXT, texte TEXT, jours INTEGER, gagnants INTEGER, invitations INTEGER, fin INTEGER, statut TEXT DEFAULT 'ouvert', message_id TEXT, channel_id TEXT, cree INTEGER)"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS gw_participants (gw_id INTEGER, membre TEXT, nom TEXT, date INTEGER, gagne INTEGER DEFAULT 0, donne INTEGER DEFAULT 0, PRIMARY KEY (gw_id, membre))"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS tickets (id INTEGER PRIMARY KEY AUTOINCREMENT, membre TEXT, sujet TEXT, salon TEXT, cree INTEGER, statut TEXT DEFAULT 'ouvert')"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS vx_avertissements (id INTEGER PRIMARY KEY AUTOINCREMENT, membre TEXT, par TEXT, raison TEXT, date INTEGER)"),
    env.DB.prepare("CREATE TABLE IF NOT EXISTS patch_notes (id TEXT PRIMARY KEY, note TEXT, cree INTEGER, statut TEXT DEFAULT 'brouillon')"),
  ]);
  await env.DB.prepare("ALTER TABLE patch_notes ADD COLUMN publier_a INTEGER").run().catch(() => {}); // heure de publication choisie
  await env.DB.prepare("ALTER TABLE patch_notes ADD COLUMN mp TEXT").run().catch(() => {});           // message privé avec les boutons
  await env.DB.prepare("ALTER TABLE vx_comptes ADD COLUMN rang_manuel TEXT").run().catch(() => {}); // anciennes bases
  await env.DB.prepare("ALTER TABLE vx_configs ADD COLUMN type TEXT DEFAULT 'config'").run().catch(() => {});
  await env.DB.prepare("ALTER TABLE vx_configs ADD COLUMN officiel INTEGER DEFAULT 0").run().catch(() => {});  // les profils Visxeur (profils-officiels.json), sans compte
  await env.DB.prepare("ALTER TABLE vx_comptes ADD COLUMN essai_fin INTEGER").run().catch(() => {});
  await env.DB.prepare("ALTER TABLE vx_comptes ADD COLUMN booster INTEGER DEFAULT 0").run().catch(() => {});
  await env.DB.prepare("ALTER TABLE vx_comptes ADD COLUMN staff INTEGER DEFAULT 0").run().catch(() => {});
  await env.DB.prepare("ALTER TABLE vx_comptes ADD COLUMN streamer INTEGER DEFAULT 0").run().catch(() => {});
  await env.DB.prepare("ALTER TABLE vx_comptes ADD COLUMN cocreator INTEGER DEFAULT 0").run().catch(() => {});
  await env.DB.prepare("ALTER TABLE vx_comptes ADD COLUMN investor INTEGER DEFAULT 0").run().catch(() => {});
  await env.DB.prepare("ALTER TABLE vx_comptes ADD COLUMN couleurs INTEGER").run().catch(() => {});
  await env.DB.prepare("ALTER TABLE vx_comptes ADD COLUMN createur INTEGER DEFAULT 0").run().catch(() => {});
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

// ---------- Les grades suivent les rôles Discord, dans les deux sens : un rôle changé sur Discord change le grade, un grade choisi sur le panel change le rôle ----------
function vxDesRoles(roles) {
  const a = VX_GRADES.filter(g => roles.includes(g[2])), d = Object.fromEntries(VX_GRADES.map(g => [g[1], a.includes(g) ? 1 : 0]));
  return Object.assign(d, { premium: a.some(g => g[0] !== "booster") ? 1 : 0, rang: a.length ? a[0][0] : "basic", couleurs: Math.max(50, ...a.map(g => g[3])) }); // avec plusieurs rôles, la plus haute limite
}

// Le dernier changement compte : si les rôles ont bougé, le grade fixé depuis le panel (rang_manuel) est oublié
async function vxNoterRoles(env, c, roles) {
  const d = vxDesRoles(roles), k = vxColonnes;
  const r = await env.DB.prepare("UPDATE vx_comptes SET rang_manuel = CASE WHEN " + k.map(x => "COALESCE(" + x + ", 0) = ?").join(" AND ") + " THEN rang_manuel END, " + k.map(x => x + " = ?").join(", ") +
    ", couleurs = ?, premium_verifie = ? WHERE id = ? RETURNING *").bind(...k.map(x => d[x]), ...k.map(x => d[x]), d.couleurs, Date.now(), c.id).first();
  if (r) Object.assign(c, r);
}

// Appelée avec la liste des membres, lue toutes les 5 s pour les arrivées. Les comptes ne sont relus qu'une fois par minute, et écrits seulement si un rôle a changé
async function vxSynchro(env, membres) {
  if (Date.now() - (MEMOIRE.comptesLus || 0) > 55000) {
    await vxTables(env);
    MEMOIRE.comptes = (await env.DB.prepare("SELECT id, discord_id, " + vxColonnes.join(", ") + ", couleurs FROM vx_comptes WHERE discord_id IS NOT NULL").all()).results;
    MEMOIRE.comptesLus = Date.now();
  }
  const de = new Map(membres.map(m => [m.user.id, m.roles || []]));
  for (const c of MEMOIRE.comptes) {
    if (!de.has(c.discord_id) && membres.length >= 1000) continue; // liste coupée à 1000 : absent ne veut pas dire parti
    const roles = de.get(c.discord_id) || [], d = vxDesRoles(roles);
    if ([...vxColonnes, "couleurs"].some(k => (c[k] || 0) !== d[k])) await vxNoterRoles(env, c, roles);
  }
}

async function vxPremium(env, c) {
  // Le bot tient les grades à jour ; ceci sert à la première connexion, ou s'il est arrêté depuis 10 minutes
  if (c.discord_id && Date.now() - (c.premium_verifie || 0) > 600000) {
    const r = await discord(env, "GET", "/guilds/" + VX_SERVEUR + "/members/" + c.discord_id);
    if (r.ok || r.code === 404) await vxNoterRoles(env, c, (r.ok && r.data.roles) || []); // Discord indisponible : on garde le dernier état connu
  }
  if (vxEstCeo(env, c)) return true; // Creator : accès complet, même sans rôle pour le propriétaire
  if (c.rang_manuel && !["basic", "booster"].includes(c.rang_manuel)) return true; // fixé depuis le panel, sans rôle Discord correspondant
  return (!c.rang_manuel && !!c.premium && !!c.discord_id) || (c.essai_fin || 0) > Date.now();  // essai : Premium offert pour un temps (invitations, giveaway, panel)
}

async function vxMoi(env, c) {
  const premium = await vxPremium(env, c); // relit les rôles s'il le faut : à faire en premier
  const a = c.rang_manuel || (c.discord_id && (VX_GRADES.find(g => c[g[1]]) || [])[0]) || "basic";
  const rang = vxEstCeo(env, c) ? "ceo" : premium && ["basic", "booster"].includes(a) ? "premium" : a;
  const essai = (c.essai_fin || 0) > Date.now() && c.rang_manuel !== "premium" && (!!c.rang_manuel || !c.premium) && rang === "premium"; // un rôle reçu pendant l'essai passe devant
  return {
    connecte: true, nom: c.nom || c.email || c.discord_nom || "Mon compte", email: c.email || null,
    discord: c.discord_nom || null, google: !!c.google_id, premium, ceo: vxEstCeo(env, c),
    essai_fin: essai ? c.essai_fin : null,
    booster: rang === "booster", staff: vxEquipe([vxGrade(rang)[2]]), streamer: rang === "streamer", rang, // les trois premiers : pour les applis d'avant, qui ne lisent pas rang
    couleurs: Math.max(vxGrade(rang)[3], c.rang_manuel ? 0 : c.couleurs || 0), // avec plusieurs rôles, le plus haut
    limites: { sons: premium ? null : rang === "booster" ? VX_SONS_BOOSTER : VX_SONS_GRATUITS, voix: premium ? "toutes" : rang === "booster" ? "grave et UHQ" : "grave" },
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
        env.DB.prepare("UPDATE OR IGNORE vx_sauvegardes SET compte_id = ? WHERE compte_id = ?").bind(actuel.id, existant.id),
        env.DB.prepare("DELETE FROM vx_sauvegardes WHERE compte_id = ?").bind(existant.id),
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
  const essaiH = await lire(env, "vx_essai_heures"); // durée réglable sur le panel ; vide = pas d'essai
  await env.DB.prepare("UPDATE vx_comptes SET essai_fin = ? WHERE id = ?").bind(Date.now() + Math.max(0, Number(essaiH)) * 3600000, r.id).run();
  await log(env, "👤 **Nouveau compte** n° " + r.id + " : " + (cle === "discord_id" ? "<@" + valeur + "> (" + infos.discord_nom + "), avec Discord" : infos.nom.split("@")[0] + ", avec Google"), VERT, LOG_COMPTES).catch(() => {}); // un log raté n'empêche pas la connexion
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
  await gwDonner(env, a.user.id);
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

// Pour les moteurs de recherche : chaque page publique, en français puis en anglais
const VX_PAGES = [["telecharger", "download"], ["defi", "challenge"], ["duo", "duo-test"], ["reticule", "crosshair"], ["reticules", "crosshairs"], ["sensi", "sens"], ["voix", "voice"], ["tube", "song"], ["sons", "soundboard"], ["micro", "mic"], ["bestof", "montage"], ["soustitres", "captions"], ["raid", "raid-calculator"], ["genes", "genetics"], ["wipe", "next-wipe"], ["setup", "setup-test"], ["heures", "hours"], ["coupable", "culprit"], ["generique", "credits"]];
function vxPlan(env) {
  const lien = p => env.URL_BOT + "/visxeur/" + p;
  return '<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9" xmlns:xhtml="http://www.w3.org/1999/xhtml">' +
    VX_PAGES.flatMap(l => l.map(p => "<url><loc>" + lien(p) + "</loc>" + (l[1] ? l.map((a, i) => '<xhtml:link rel="alternate" hreflang="' + ["fr", "en"][i] + '" href="' + lien(a) + '"/>').join("") : "") + "</url>")).join("") + "</urlset>";
}

async function visxeur(env, request, url) {
  if (url.pathname === "/robots.txt") return new Response("User-agent: *\nDisallow: /visxeur/api/\nSitemap: " + env.URL_BOT + "/visxeur/sitemap.xml\n");
  if (url.pathname === "/visxeur/sitemap.xml") return new Response(vxPlan(env), { headers: { "Content-Type": "application/xml; charset=utf-8" } });
  if (request.method === "GET" && /^\/visxeur\/(telecharger|download)\/?$/.test(url.pathname)) {
    if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "vue");  // publique : ni compte ni cookie
    return new Response(vxTelecharger(env, /download/.test(url.pathname) ? 1 : 0), { headers: VX_ENTETES_DL });
  }
  if (request.method === "POST" && url.pathname === "/visxeur/telecharger/clic") {
    if (request.headers.get("X-Visxeur") !== "1") return json({ erreur: "Requête refusée." }, 403);
    const d = await request.json().catch(() => ({}));
    await vxCompter(env, ["optic", "cross", "envoi", "st-ok", "st-reseau", "st-rate", "st-video"].includes(d.app) ? d.app : "audio");  // envoi : le lien de la page, envoyé d'un téléphone vers le PC ; st- : ce que donne la page « Sous-titres » (clip écouté, écoute pas téléchargée, écoute ratée, vidéo créée)
    return json({ ok: true });
  }
  if (/^\/visxeur\/(defi(\/score|\/duel)?|challenge)$/.test(url.pathname)) return vxDefi(env, request, url);
  if (request.method === "GET" && /^\/visxeur\/(reticule(\.png)?|crosshair)$/.test(url.pathname)) return vxReticule(env, request, url);
  if (request.method === "GET" && /^\/visxeur\/sens(i)?$/.test(url.pathname)) return vxSensibilite(env, request, url);
  if (request.method === "GET" && /^\/visxeur\/(voix|voice)$/.test(url.pathname)) return vxVoix(env, request, url);
  if (request.method === "GET" && /^\/visxeur\/(tube|song)$/.test(url.pathname)) return vxTube(env, request, url);
  if (request.method === "GET" && /^\/visxeur\/(sons|soundboard)$/.test(url.pathname)) return vxSonsPage(env, request, url);
  if (request.method === "GET" && url.pathname === "/visxeur/bot") return vxBotPage(env, request);
  if (request.method === "GET" && /^\/visxeur\/raid(-calculator)?$/.test(url.pathname)) return vxRaidPage(env, request, url);
  if (request.method === "GET" && /^\/visxeur\/(wipe(\.ics)?|next-wipe)$/.test(url.pathname)) return vxWipePage(env, request, url);
  if (request.method === "GET" && /^\/visxeur\/setup(-test)?$/.test(url.pathname)) return vxSetupPage(env, request, url);
  if (request.method === "GET" && VX_VOLER_ADRESSES.includes(url.pathname)) return vxVolerPage(env, request, url);
  if (request.method === "GET" && /^\/visxeur\/(base|daily-raid)$/.test(url.pathname)) return vxBaseDuJour(env, request, url);
  if (request.method === "POST" && url.pathname === "/visxeur/api/base") return vxBaseApi(env, request);
  if (request.method === "GET" && /^\/visxeur\/gene(s|tics)$/.test(url.pathname)) return vxGenesPage(env, request, url);
  if (request.method === "GET" && /^\/visxeur\/(heures|hours)$/.test(url.pathname)) return vxHeuresPage(env, request, url);
  if (request.method === "GET" && /^\/visxeur\/(duo|duo-test)$/.test(url.pathname)) return vxDuoPage(env, request, url);
  if (request.method === "GET" && VX_COUPABLE_ADRESSES.includes(url.pathname)) return vxCoupablePage(env, request, url);
  if (request.method === "GET" && VX_GENERIQUE_ADRESSES.includes(url.pathname)) return vxGeneriquePage(env, request, url);
  if (request.method === "GET" && /^\/visxeur\/mic(ro)?$/.test(url.pathname)) return vxTestMicro(env, request, url);
  if (request.method === "GET" && /^\/visxeur\/(bestof|montage)$/.test(url.pathname)) return vxMontage(env, request, url);
  if (request.method === "GET" && /^\/visxeur\/(soustitres|captions)$/.test(url.pathname)) return vxSousTitres(env, request, url);
  await vxTables(env);
  const m = request.method, p = url.pathname;
  if (m === "GET" && (p === "/visxeur" || p === "/visxeur/")) return new Response(vxPage(env), { headers: VX_ENTETES });
  if (m === "GET" && p === "/visxeur/google") return vxGoogleDepart(env, url);
  if (m === "GET" && p === "/visxeur/google/retour") return vxGoogleRetour(env, request, url);
  let clip;
  if (m === "GET" && (clip = p.match(/^\/visxeur\/clip\/(\d{1,12})(\.jpg)?$/))) return clip[2] ? vxClipImage(env, Number(clip[1])) : vxClipPage(env, request, Number(clip[1]));
  if (!p.startsWith("/visxeur/api/")) return m === "GET" ? new Response(null, { status: 302, headers: { Location: "/visxeur/telecharger" } }) : new Response("Introuvable", { status: 404 }); // une adresse mal tapée mène quand même quelque part

  // Appli Windows (pas de cookie : code d'appareil puis jeton Bearer)
  if (p === "/visxeur/api/appareil" && m === "POST") {
    if ((request.cf || {}).asn !== 8075) await vxCompter(env, "cx");  // 8075 : les PC de GitHub, où le robot de nos essais clique aussi sur « Se connecter »
    return vxAppareil(env);
  }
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
    await vxCompter(env, "cx-ok");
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
  if (p.startsWith("/visxeur/api/reglages/")) return vxSauvegarde(env, request, m, p.slice(22));
  if (p === "/visxeur/api/parrainage") return vxParrainage(env, request, m);
  if (p === "/visxeur/api/profil" && m === "POST") return vxProfilCreer(env, request);
  if ((r = p.match(/^\/visxeur\/api\/profil\/(VX-[A-Z2-9]{4})$/)) && m === "GET") {  // sans compte : un code vu dans une vidéo marche tout de suite
    const k = await env.DB.prepare("SELECT nom, reglages FROM vx_profils WHERE code = ?").bind(r[1]).first();
    return k ? json({ nom: k.nom, reglages: JSON.parse(k.reglages) }) : json({ erreur: "Ce code n'existe pas, vérifie les lettres." }, 404);
  }
  if (p.startsWith("/visxeur/api/forum")) return vxForum(env, request, m, p);
  return json({ erreur: "Introuvable." }, 404);
}

// Les réglages d'une appli, gardés sur le compte pour les retrouver sur un autre PC. Le site ne les lit pas : des textes rangés par nom, que l'appli reconnaît ou ignore.
const VX_SAUVEGARDE_MAX = 200000;
async function vxSauvegarde(env, request, m, app) {
  const c = await vxCompteDe(env, request);
  if (!c) return json({ erreur: "Connecte-toi à ton compte Visxeur." }, 401);
  if (app !== "optic" && app !== "audio") return json({ erreur: "Appli inconnue." }, 400);
  if (m === "GET") {
    const s = await env.DB.prepare("SELECT pc, donnees, maj FROM vx_sauvegardes WHERE compte_id = ? AND app = ?").bind(c.id, app).first();
    return json(s ? { maj: s.maj, pc: s.pc, donnees: JSON.parse(s.donnees) } : { maj: 0 });
  }
  const brut = await request.text();
  let d = null;
  if (brut.length <= VX_SAUVEGARDE_MAX) try { d = JSON.parse(brut); } catch (e) {}
  const donnees = d && d.donnees;
  if (!donnees || typeof donnees !== "object" || Array.isArray(donnees) || !/^[0-9a-f]{16}$/.test(d.pc) ||
      !Object.entries(donnees).every(([k, v]) => /^[\w./-]{1,60}$/.test(k) && typeof v === "string")) return json({ erreur: "Réglages illisibles." }, 400);
  const maj = Date.now();
  await env.DB.prepare("INSERT INTO vx_sauvegardes (compte_id, app, pc, donnees, maj) VALUES (?, ?, ?, ?, ?) ON CONFLICT(compte_id, app) DO UPDATE SET pc = excluded.pc, donnees = excluded.donnees, maj = excluded.maj")
    .bind(c.id, app, d.pc, JSON.stringify(donnees), maj).run();
  return json({ ok: true, maj });
}

// Le lien d'un ami : on compte qui est venu par lui, une seule fois par Discord. Il ne donne plus de Premium
const VX_JOUR_MS = 86400000;
async function vxParrainage(env, request, m) {
  const c = await vxCompteDe(env, request);
  if (!c) return json({ erreur: "Connecte-toi à ton compte Visxeur." }, 401);
  const nouveau = (c.cree || 0) > Date.now() - 7 * VX_JOUR_MS;
  const deja = c.discord_id && await env.DB.prepare("SELECT 1 AS x FROM vx_parrainages WHERE filleul = ?").bind(c.discord_id).first();
  if (m === "GET") {
    let l = await env.DB.prepare("SELECT code FROM vx_codes WHERE compte_id = ?").bind(c.id).first();
    for (let i = 0; !l && i < 3; i++) {
      const code = Array.from(crypto.getRandomValues(new Uint8Array(6)), b => VX_LETTRES[b % VX_LETTRES.length]).join("");
      await env.DB.prepare("INSERT OR IGNORE INTO vx_codes (code, compte_id) VALUES (?, ?)").bind(code, c.id).run();
      l = await env.DB.prepare("SELECT code FROM vx_codes WHERE compte_id = ?").bind(c.id).first();
    }
    const n = await env.DB.prepare("SELECT COUNT(*) AS n FROM vx_parrainages WHERE parrain_id = ?").bind(c.id).first();
    return json({ code: l.code, lien: env.URL_BOT + "/visxeur?parrain=" + l.code, invites: n.n });
  }
  const d = await request.json().catch(() => ({}));
  const p = await env.DB.prepare("SELECT c.* FROM vx_codes k JOIN vx_comptes c ON c.id = k.compte_id WHERE k.code = ?").bind(String(d.code || "").trim().toUpperCase()).first();
  if (!p) return json({ erreur: "Ce code n'existe pas, vérifie-le avec ton ami." }, 404);
  if (p.id === c.id) return json({ erreur: "C'est ton propre code : donne-le à un ami." }, 400);
  if (deja) return json({ erreur: "Tu as déjà utilisé un code d'ami." }, 409);
  if (!nouveau) return json({ erreur: "Le code d'un ami se met dans les 7 jours après la création du compte." }, 403);
  if (!c.discord_id) return json({ erreur: "Relie d'abord ton Discord à ton compte.", discord: true }, 403);
  await env.DB.prepare("INSERT OR IGNORE INTO vx_parrainages (filleul, parrain_id, cree) VALUES (?, ?, ?)").bind(c.discord_id, p.id, Date.now()).run();
  return json({ ok: true });
}

// Offre de Noël : un avis envoyé le 25 décembre 2026 (heure de Paris) ouvre 72 h de Premium. Ensuite rien à remettre : le grade d'avant reprend tout seul
const VX_NOEL = [Date.UTC(2026, 11, 24, 23), Date.UTC(2026, 11, 25, 23)], VX_NOEL_MS = 72 * 3600000;

// « Votre avis compte » : 1 à 5 étoiles et un mot, publiés par le bot dans #avis-appli. Un avis par compte et par jour.
const avisCorps = (note, mot, qui, pied) => ({ allowed_mentions: { parse: [] }, embeds: [{ color: 0x2EE6A8, title: "⭐".repeat(note) + "☆".repeat(5 - note) + "  " + note + "/5",
  description: (mot ? mot + "\n\n" : "") + "— " + qui, footer: { text: pied }, timestamp: new Date().toISOString() }] });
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
  // Le nom Google n'est jamais publié, seulement le compte Discord s'il est lié
  const r = await discord(env, "POST", "/channels/" + VX_SALON_AVIS + "/messages", avisCorps(note, mot, c.discord_id ? "<@" + c.discord_id + ">" : "Un joueur", "VX Optic " + texte(d.version, 20)));
  if (!r.ok) {
    await env.DB.prepare("DELETE FROM vx_avis WHERE id = ?").bind(a.id).run();
    return json({ erreur: "L'avis n'a pas pu être publié sur le Discord, réessaie plus tard." }, 502);
  }
  const t = Date.now();
  if (t < VX_NOEL[0] || t >= VX_NOEL[1]) return json({ ok: true });
  // 72 h pile après l'avis : l'essai d'accueil ne s'y ajoute pas, et un Premium offert plus long n'est pas raccourci
  const fin = (await env.DB.prepare("UPDATE vx_comptes SET essai_fin = MAX(COALESCE(essai_fin, 0), ?) WHERE id = ? RETURNING essai_fin").bind(t + VX_NOEL_MS, c.id).first()).essai_fin;
  await log(env, "🎄 **3 jours de Premium** pour " + (c.discord_id ? "<@" + c.discord_id + ">" : "le compte n° " + c.id) + " grâce à son avis, jusqu'au <t:" + Math.floor(fin / 1000) + ":f>", VERT, LOG_COMPTES).catch(() => {});
  return json({ ok: true, premium_fin: fin });
}

// Forum des configs : tout le monde lit, seuls les Premium publient et installent. Le Creator peut tout supprimer.
const vxEstCeo = (env, c) => !!c && (c.rang_manuel === "ceo" || (!c.rang_manuel && !!c.createur) || (!!c.discord_id && (c.discord_id === VX_CEO || c.discord_id === env.PROPRIO)));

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
async function vxPublicationSupprimer(env, id) {
  const k = await env.DB.prepare("SELECT salon, message FROM vx_clips WHERE config_id = ?").bind(id).first();
  if (k) {
    const d = await discord(env, "DELETE", "/channels/" + k.salon + "/messages/" + k.message);
    if (!d.ok && d.code !== 404) return json({ erreur: "Discord n'a pas supprimé la vidéo, réessaie." }, 502);  // jamais retiré ici mais encore visible là-bas
  }
  await vxClipSupprimer(env, id);
  await env.DB.prepare("DELETE FROM vx_sons WHERE config_id = ?").bind(id).run();
  return json({ ok: true });
}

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
  const en = /^(?!.*\bfr)./i.test(request.headers.get("Accept-Language") || ""), qui = k ? k.discord_nom || k.nom || (en ? "a member" : "un membre") : "", ici = env.URL_BOT + "/visxeur/clip/" + id;
  const tete = url ? [["og:type", "website"], ["og:site_name", "Visxeur"], ["og:title", k.titre], ["og:description", (en ? "Clip by " : "Le clip de ") + qui], ["og:url", ici], ["og:image", ici + ".jpg"]]
    .map(([a, b]) => '<meta property="' + a + '" content="' + vxEsc(b) + '">').join("") + '<meta name="twitter:card" content="summary_large_image">' : "";
  const corps = url ? '<video controls autoplay playsinline poster="/visxeur/clip/' + id + '.jpg" src="' + vxEsc(url) + '"></video><h1>' + vxEsc(k.titre) + "</h1><p>" + vxEsc(qui) + " · ♥ " + k.likes + "</p>"
                    : en ? "<h1>This clip is no longer available</h1><p>It was deleted, or Discord is not answering. Try again in a moment.</p>"
                    : "<h1>Ce clip n'est plus disponible</h1><p>Il a été supprimé, ou Discord ne répond pas. Réessaie dans un instant.</p>";
  return new Response('<!doctype html><html lang="' + (en ? "en" : "fr") + '"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>' + (url ? vxEsc(k.titre) + " · " : "") + "Clip VX Optic</title>" + tete + "<style>" +
    "body{margin:0;min-height:100vh;display:grid;place-items:center;background:#0e0f12;color:#f4f5f7;font:16px/1.5 Inter,Segoe UI,system-ui,sans-serif}main{width:min(1080px,100% - 32px);padding:24px 0}" +
    "video{width:100%;max-height:78vh;border-radius:16px;background:#000}h1{font-size:24px;margin:18px 0 2px;overflow-wrap:anywhere}p{margin:0;color:#969ca8}aside{display:flex;flex-wrap:wrap;align-items:center;gap:14px 20px;margin-top:22px;padding:18px 20px;border-radius:16px;background:#17191e}aside p{flex:1 1 260px;color:#f4f5f7}" +
    "a{padding:13px 22px;border-radius:13px;background:#24272e;color:#f4f5f7;font-weight:600;text-decoration:none}a.fort{background:#8ea6ff;color:#101114}a:hover{filter:brightness(1.1)}a:focus-visible{outline:2px solid #f4f5f7;outline-offset:3px}</style></head><body><main>" +
    corps + "<aside><p>" + (en ? "Your last play, saved with one key. Free, for Windows." : "Ta dernière action, gardée avec une touche. Gratuit, pour Windows.") + '</p><a class="fort" href="/visxeur/' + (en ? 'download#optic">Get VX Optic' : 'telecharger#optic">Télécharger VX Optic') +
    '</a><a href="/visxeur/' + (en ? 'montage">Make a TikTok from your clips' : 'bestof">Fais un TikTok de tes clips') + "</a></aside></main></body></html>",
    { status: url ? 200 : 404, headers: Object.assign({}, VX_ENTETES, { "Content-Security-Policy": "default-src 'none'; style-src 'unsafe-inline'; img-src 'self'; media-src https://cdn.discordapp.com https://media.discordapp.net; base-uri 'none'; form-action 'none'; frame-ancestors 'none'" }) });
}

// Un réglage de VX Optic en un code court (VX-7K2M), à mettre dans une vidéo. Le même réglage redonne le même code.
const VX_PROFILS_JOUR = 20;
async function vxProfilCreer(env, request) {
  const c = await vxCompteDe(env, request);
  if (!c) return json({ erreur: "Connecte-toi à ton compte Visxeur." }, 401);
  const d = await request.json().catch(() => ({}));
  const nom = texte(d.nom, 40), r = vxReglages(d.reglages), reglages = JSON.stringify(r);
  if (!nom) return json({ erreur: "Donne un nom à ton profil." }, 400);
  if (!r) return json({ erreur: "Config illisible." }, 400);
  const deja = await env.DB.prepare("SELECT code FROM vx_profils WHERE compte_id = ? AND nom = ? AND reglages = ?").bind(c.id, nom, reglages).first();
  if (deja) return json({ code: deja.code });
  const n = await env.DB.prepare("SELECT COUNT(*) AS n FROM vx_profils WHERE compte_id = ? AND cree > ?").bind(c.id, Date.now() - VX_JOUR_MS).first();
  if (n.n >= VX_PROFILS_JOUR) return json({ erreur: "Tu as créé " + VX_PROFILS_JOUR + " codes aujourd'hui, réessaie demain." }, 429);
  // shortcut: 1 million de codes ; passer à 5 caractères quand 5 tirages ne suffisent plus à en trouver un libre
  for (let i = 0; i < 5; i++) {
    const code = "VX-" + Array.from(crypto.getRandomValues(new Uint8Array(4)), b => VX_LETTRES[b % VX_LETTRES.length]).join("");
    const mis = await env.DB.prepare("INSERT OR IGNORE INTO vx_profils (code, compte_id, nom, reglages, cree) VALUES (?, ?, ?, ?, ?) RETURNING code").bind(code, c.id, nom, reglages, Date.now()).first();
    if (mis) return json({ code });
  }
  return json({ erreur: "Pas de code libre, réessaie." }, 503);
}

async function vxForum(env, request, m, p) {
  const c = await vxCompteDe(env, request);
  if (p === "/visxeur/api/forum" && m === "GET") {
    const q = new URL(request.url).searchParams, app = q.get("app");
    const types = app === "vision" ? ["vision", "vision"] : app === "cross" ? ["cross", "cross"] : app === "core" ? ["core", "core"] : app === "clip" ? ["clip", "clip"] : ["config", "soundboard"];  // one forum per app
    const ordre = q.get("tri") === "populaires" ? "likes DESC, f.installs DESC, f.id DESC" : "f.id DESC";  // never user text in the SQL
    const r = await env.DB.prepare("SELECT f.id, f.titre, f.micro, f.casque, f.cree, f.installs, f.compte_id, f.type, f.officiel, CASE WHEN f.type IN ('vision', 'cross') THEN f.reglages END AS reglages, k.duree, c.nom, c.discord_nom, " +
      "(SELECT COUNT(*) FROM vx_sons s WHERE s.config_id = f.id AND s.morceau = 0) AS nb_sons, " +
      "(SELECT COUNT(*) FROM vx_likes l WHERE l.config_id = f.id) AS likes, " +
      "EXISTS (SELECT 1 FROM vx_likes l WHERE l.config_id = f.id AND l.compte_id = ?) AS aime, " +
      VX_RANG +
      "FROM vx_configs f LEFT JOIN vx_comptes c ON c.id = f.compte_id LEFT JOIN vx_clips k ON k.config_id = f.id " +
      "WHERE (c.id IS NOT NULL OR f.officiel = 1) AND COALESCE(f.type, 'config') IN (?, ?) AND (COALESCE(f.type, 'config') <> 'clip' OR k.message IS NOT NULL) ORDER BY " + ordre + " LIMIT 100")
      .bind(c ? c.id : 0, VX_CEO, env.PROPRIO || VX_CEO, types[0], types[1]).all();
    const ceo = vxEstCeo(env, c), premium = c ? await vxPremium(env, c) : false;
    return json({
      premium,
      configs: r.results.map(x => ({ id: x.id, type: x.type || "config", sons: x.nb_sons || 0, titre: x.titre, micro: x.micro, casque: x.casque, cree: x.cree, installs: x.installs,
        duree: x.duree || 0, likes: x.likes, aime: !!x.aime, officiel: !!x.officiel, auteur: x.officiel ? "Visxeur" : x.nom || x.discord_nom || "Membre", rang: x.officiel ? "ceo" : x.rang, supprimable: !!c && (ceo || x.compte_id === c.id),
        ...(x.reglages && (x.officiel || premium) ? { reglages: JSON.parse(x.reglages) } : {}) })),  // l'aperçu dans l'appli : seulement ce que ce compte peut installer
    });
  }
  let r;
  const lire = p.match(/^\/visxeur\/api\/forum\/(\d+)$/);
  // Les profils officiels s'installent sans compte ni Premium
  const officiel = lire && m === "GET" && await env.DB.prepare("UPDATE vx_configs SET installs = installs + 1 WHERE id = ? AND officiel = 1 RETURNING id, titre, type, reglages").bind(Number(lire[1])).first();
  if (officiel) return json({ id: officiel.id, titre: officiel.titre, type: officiel.type, reglages: JSON.parse(officiel.reglages) });
  if (!c) return json({ erreur: "Connecte-toi à ton compte Visxeur." }, 401);
  if ((r = p.match(/^\/visxeur\/api\/forum\/(\d+)\/supprimer$/)) && m === "POST") {
    const f = await env.DB.prepare("SELECT compte_id FROM vx_configs WHERE id = ?").bind(Number(r[1])).first();
    if (!f) return json({ erreur: "Config introuvable." }, 404);
    if (f.compte_id !== c.id && !vxEstCeo(env, c)) return json({ erreur: "Ce n'est pas ta config." }, 403);
    return vxPublicationSupprimer(env, Number(r[1]));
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
  const [liste, chiffres, forum, crashs, visites, amis] = await env.DB.batch([
    env.DB.prepare("SELECT id, email, nom, discord_nom, discord_id, google_id IS NOT NULL AS google, premium, rang_manuel, cree, vu, COALESCE(essai_fin, 0) AS essai_fin, " +
      VX_RANG +
      "FROM vx_comptes c ORDER BY COALESCE(vu, cree) DESC LIMIT 300").bind(VX_CEO, ceo),
    env.DB.prepare("SELECT COUNT(*) AS total, COALESCE(SUM(premium), 0) AS premium, COALESCE(SUM(booster), 0) AS boosters, COALESCE(SUM(discord_id IS NOT NULL), 0) AS discord, COALESCE(SUM(cree > ?), 0) AS nouveaux, COALESCE(SUM(vu > ?), 0) AS actifs FROM vx_comptes").bind(semaine, semaine),
    env.DB.prepare("SELECT CASE COALESCE(type, 'config') WHEN 'vision' THEN 'optic' WHEN 'clip' THEN 'optic' WHEN 'cross' THEN 'cross' WHEN 'core' THEN 'core' ELSE 'audio' END AS app, COUNT(*) AS publications, COALESCE(SUM(installs), 0) AS installs FROM vx_configs GROUP BY 1"),
    env.DB.prepare("SELECT app, version, texte, cree FROM vx_crashs ORDER BY id DESC LIMIT 60"),
    env.DB.prepare("SELECT jour, type, n FROM vx_visites WHERE jour >= ?").bind(depuis),
    env.DB.prepare("SELECT COUNT(*) AS parrainages FROM vx_parrainages"),
  ]);
  // 30 jours pleins (les jours sans visite valent 0) : vue = visites de la page, audio / optic / cross = clics sur « Télécharger »
  const jours = [];
  for (let i = 29; i >= 0; i--) jours.push({ jour: vxJour(Date.now() - i * 86400000), vue: 0, audio: 0, optic: 0, cross: 0, envoi: 0, cx: 0, "cx-ok": 0, defi: 0, reticule: 0, sensi: 0, voix: 0, tube: 0, bestof: 0, micro: 0, raid: 0, bot: 0, "bot-raid": 0, "bot-duel": 0, wipe: 0, "bot-wipe": 0, "bot-base": 0, "bot-duo": 0, "bot-credits": 0, setup: 0, heures: 0, duo: 0, coupable: 0, generique: 0, genes: 0, base: 0, reticules: 0, sons: 0, soustitres: 0, "st-ok": 0, "st-reseau": 0, "st-rate": 0, "st-video": 0 });
  for (const v of visites.results) { const j = jours.find(x => x.jour === v.jour); if (j) j[v.type] = v.n; }
  const parApp = { audio: { publications: 0, installs: 0 }, optic: { publications: 0, installs: 0 }, cross: { publications: 0, installs: 0 }, core: { publications: 0, installs: 0 } };
  for (const r of forum.results) parApp[r.app] = { publications: r.publications, installs: r.installs };
  const comptes = liste.results.map(c => ({ id: c.id, email: c.email, nom: c.nom, discord: c.discord_nom, discord_lie: !!c.discord_id,
    google: !!c.google, premium: c.rang !== "basic", rang: c.rang, essai: c.rang === "basic" && c.essai_fin > Date.now(), manuel: c.rang_manuel || "", fin: c.essai_fin, cree: c.cree, vu: c.vu }));
  return Object.assign({ comptes, forum: parApp, crashs: crashs.results, visites: jours, lien: env.URL_BOT + "/visxeur", google: !!env.GOOGLE_CLIENT_ID }, amis.results[0], chiffres.results[0]);
}

// Le propriétaire choisit le grade d'un compte depuis le panel, et le rôle Discord suit. Les rôles au-dessus sont retirés, ceux en dessous restent (un Premium nommé Staff garde son Premium).
// Restent seulement dans les applis (rang_manuel) : Booster, que seul Discord donne ; Creator, dont le rôle ouvrirait tout le serveur ; et les comptes qui ne sont pas sur le Discord
const VX_ECHELLE = VX_GRADES.slice(0, -1).map(g => g[0]);
async function vxDefinirRang(env, id, rang) {
  await vxTables(env);
  if (!["basic", "booster"].concat(VX_ECHELLE).includes(rang)) return { erreur: "Grade inconnu." };
  const c = await env.DB.prepare("SELECT * FROM vx_comptes WHERE id = ?").bind(Number(id)).first();
  if (!c) return { erreur: "Compte introuvable." };
  if (c.discord_id && [VX_CEO, env.PROPRIO].includes(c.discord_id)) return { erreur: "C'est ton compte : il reste Creator." };
  const g = "/guilds/" + VX_SERVEUR + "/members/" + c.discord_id, m = c.discord_id ? await discord(env, "GET", g) : null, de = VX_ECHELLE.map(r => vxGrade(r)[2]);
  if (m && !m.ok && m.code !== 404) return { erreur: "Discord ne répond pas (" + m.code + "), réessaie." };
  let roles = (m && m.ok && m.data.roles) || [], change = false;
  if (m && m.ok && rang !== "ceo") {
    const i = VX_ECHELLE.indexOf(rang), faire = de.slice(0, i < 0 ? de.length : i).filter(r => roles.includes(r)).map(r => ["DELETE", r]).concat(i < 0 || roles.includes(de[i]) ? [] : [["PUT", de[i]]]);
    for (const [methode, r] of faire) {
      const x = await discord(env, methode, g + "/roles/" + r, undefined, "Grade changé depuis le panel");
      if (!x.ok) return { erreur: "Discord a refusé de changer le rôle (" + x.code + ")." };
      roles = methode === "PUT" ? roles.concat(r) : roles.filter(y => y !== r); change = true;
    }
  }
  const d = vxDesRoles(roles);
  await env.DB.prepare("UPDATE vx_comptes SET rang_manuel = ?, " + vxColonnes.map(x => x + " = ?").join(", ") + ", couleurs = ?, premium_verifie = ?, essai_fin = CASE WHEN ? THEN 0 ELSE essai_fin END WHERE id = ?")
    .bind(d.rang === rang ? null : rang, ...vxColonnes.map(x => d[x]), d.couleurs, Date.now(), rang === "basic" ? 1 : 0, c.id).run(); // Basic arrête aussi l'essai
  return { ok: true, discord: change };
}

const VX_ENTETES = Object.assign({}, ENTETES_PAGE, {
  "Content-Security-Policy": "default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline' https://fonts.googleapis.com; font-src https://fonts.gstatic.com; img-src 'self' data:; connect-src 'self'; base-uri 'none'; form-action 'none'; frame-ancestors 'none'",
});

// Le compte : même fenêtre que dans les applis (AccountSheet.h)
function vxPage(env) {
  return "<!doctype html>\n<html lang=\"fr\"><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">" +
    '<title>Visxeur · Compte</title><meta name="robots" content="noindex"><meta name="theme-color" content="#0e0f12">' +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;600;700&display=swap" rel="stylesheet">' +
    "<style>" + VX_CSS_COMPTE + "</style></head><body>" +
    VX_CORPS.replace("__BOT_ID__", env.BOT_ID).replace("__ADRESSE__", env.URL_BOT + "/connexion") + "</body></html>";
}

// ---------- Page publique de téléchargement : /visxeur/telecharger, /visxeur/download en anglais (aucun lien avec le panel ni les comptes) ----------
const VX_DEPOT = "visstickccb/graphify";
// Visites de la page et clics sur « Télécharger » : un compteur par jour, aucune adresse IP ni donnée perso gardée
const vxJour = t => new Date(t + 3600000).toISOString().slice(0, 10);
const VX_ROBOTS = /bot|crawl|spider|preview|slurp|headless|facebookexternalhit|whatsapp|telegram/i;
// Le raid du jour vit dans VX Roam, qui a le moteur 3D (rust-companion/app/raid-du-jour.js) : ici, on compte et on y mène.
async function vxBaseDuJour(env, request, url) {
  if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "base");
  const en = url.pathname.endsWith("raid") || /^(?!.*\bfr)./i.test(request.headers.get("Accept-Language") || "");
  return new Response(null, { status: 302, headers: { Location: "https://vx-roam.visstickcb.workers.dev/" + (en ? "daily-raid" : "raid-du-jour") + url.search, "Cache-Control": "no-store" } });
}

async function vxCompter(env, type) {
  try {
    await vxTables(env);
    await env.DB.prepare("INSERT INTO vx_visites (jour, type, n) VALUES (?, ?, 1) ON CONFLICT(jour, type) DO UPDATE SET n = n + 1").bind(vxJour(Date.now()), type).run();
  } catch (e) { /* le compteur ne doit jamais casser la page */ }
}
// Logos et captures : dans le dépôt, figés à un commit
const VX_IMAGES = "https://raw.githubusercontent.com/" + VX_DEPOT + "/c5bd46dfc048711d225441fe08cf36d956c2e2f6/banana-mixer/site/images/";
const VX_ENTETES_DL = Object.assign({}, VX_ENTETES, {
  "Content-Security-Policy": VX_ENTETES["Content-Security-Policy"].replace("connect-src 'self'", "connect-src 'self' https://api.github.com").replace("img-src 'self'", "img-src 'self' https://raw.githubusercontent.com"),
});
// Chaque texte en français puis en anglais
const VX_LOGICIELS = {
  audio: {
    nom: "Visxeur Audio", fichier: "VisxeurAudio.exe", slogan: ["Ta voix, propre et à ta façon.", "Your voice, clean and your way."],
    texte: ["Nettoie ton micro, change ta voix et lance tes sons en direct, sur Discord, en jeu et en stream.", "Clean up your mic, change your voice and play your sounds live, on Discord, in games and on stream."],
    points: [
      [["Voix", "Voices"], ["Féminine, Robot, Démon, Autotune… plus de 20, chacune sur sa touche.", "Feminine, Robot, Demon, Autotune… more than 20, each on its own key."]],
      [["Attrape ça", "Catch that"], ["Un pote sort une phrase culte ? Une touche, et elle passe en chanson dans le vocal.", "A friend says something legendary? One key, and it plays as a song on voice chat."]],
      [["Soundboard", "Soundboard"], ["Tes sons et tes vidéos sur la touche de ton choix, même en jeu.", "Your sounds and videos on the key you like, even in game."]],
      [["Télécommande", "Remote"], ["Ton téléphone lance tes sons et change ta voix.", "Your phone plays your sounds and changes your voice."]],
      [["Réglage magique", "Magic tuning"], ["Parle 10 secondes, ton micro se règle tout seul.", "Talk for 10 seconds, your mic tunes itself."]],
      [["Antibruit", "Noise removal"], ["Clavier, ventilo et souffle disparaissent.", "Keyboard, fan and hiss are gone."]],
    ],
    gratuit: ["3 sons, voix Grave, Attrape ça, musique et réglage magique.", "3 sounds, the Deep voice, Catch that, music and magic tuning."],
    premium: ["Sons illimités, toutes les voix, partage sur le forum.", "Unlimited sounds, every voice, sharing on the forum."],
    etapes: [
      ["<b>Connecte ton Discord</b>, puis suis les trois étapes à l'écran : ton micro, le micro de Visxeur, ton casque.", "<b>Connect your Discord</b>, then follow the three steps on screen: your mic, the Visxeur mic, your headset."],
      ["<b>Sur Discord, laisse ton micro sur « Par défaut »</b> : tes potes entendent Visxeur.", "<b>On Discord, leave your mic on “Default”</b>: your friends hear Visxeur."],
    ],
    lien: "https://github.com/" + VX_DEPOT + "/releases/latest/download/VisxeurAudio.exe",
  },
  // Liens de repli : le script de la page met le vrai fichier de la dernière version
  optic: {
    nom: "VX Optic", fichier: "VXOptic.exe", slogan: ["Ton écran, prêt pour jouer.", "Your screen, ready to play."],
    texte: ["Vois mieux dans le noir, change tout sans quitter la partie, garde tes meilleurs moments.", "See better in the dark, change everything without leaving the match, keep your best moments."],
    points: [
      [["Vision auto", "Auto vision"], ["Le filtre suit la lumière du jeu, de jour comme de nuit.", "The filter follows the light of the game, day and night."]],
      [["Jeux", "Games"], ["Filtre, réticule et résolution : chaque jeu garde les siens.", "Filter, crosshair and resolution: every game keeps its own."]],
      [["Réticule et sensi", "Crosshair and sens"], ["Colle ton code Valorant ou CS2, et garde la même visée partout.", "Paste your Valorant or CS2 code, and keep the same aim everywhere."]],
      [["Clips", "Clips"], ["Ta dernière action enregistrée, prête pour TikTok.", "Your last play recorded, ready for TikTok."]],
      [["Live", "Live"], ["Tes viewers voient ton filtre, sur TikTok, OBS et Discord.", "Your viewers see your filter, on TikTok, OBS and Discord."]],
      [["Performance", "Performance"], ["Bilan de ton PC, mode potato, résolution étirée.", "PC check-up, potato mode, stretched resolution."]],
    ],
    gratuit: ["Vision auto jusqu'à 50 %, roue rapide, réticule, clips, résolution et performance.", "Auto vision up to 50%, quick wheel, crosshair, clips, resolution and performance."],
    premium: ["Saturation et vibrance jusqu'à 150, Vision auto au maximum, visibilité, tonalité, Mode nuit et Rust nuit. Résolution étirée automatique par jeu, thème Or et curseur Éclair.", "Saturation and vibrance up to 150, Auto vision at full strength, visibility, tone, Night mode and Rust night. Automatic stretched resolution per game, Gold theme and Lightning pointer."],
    etapes: [["<b>Dis à quel jeu tu joues</b> : le filtre se règle tout seul. En partie, garde F9 enfoncé et pousse la souris pour en changer.", "<b>Say which game you play</b>: the filter sets itself. In a match, hold F9 and push the mouse to change it."]],
    note: ["Le « fenêtré sans bordure » est le mode où tout marche le mieux. Si le HDR de Windows est activé, l'appli propose de le couper tant que le filtre est allumé. Certains anti-triche n'aiment pas les fenêtres par-dessus le jeu : utilise le réticule à tes risques.", "“Borderless windowed” is the mode where everything works best. If Windows HDR is on, the app offers to turn it off while the filter is on. Some anti-cheats dislike windows on top of the game: use the crosshair at your own risk."],
    lien: "https://github.com/" + VX_DEPOT + "/releases",
  },
};
const VX_DL_DIT = {
  titre: ["Visxeur · Télécharger Visxeur Audio et VX Optic", "Visxeur · Download Visxeur Audio and VX Optic"],
  h1: ["Le son et l'image, réglés pour jouer.", "Sound and picture, tuned to play."],
  resume: ["Visxeur Audio : ta voix et tes sons sur Discord et en jeu. VX Optic : filtre d'écran, clips et réticule pour tes jeux. Gratuit, pour Windows.", "Visxeur Audio: your voice and your sounds on Discord and in games. VX Optic: screen filter, clips and crosshair for your games. Free, for Windows."],
  intro: ["Deux applis Windows gratuites, un seul compte.", "Two free Windows apps, one account."],
  langue: ["English", "Français"], telecharger: ["Télécharger", "Download"], fenetre: ["Fenêtre de %s", "%s's window"], windows: ["Windows 10 et 11", "Windows 10 and 11"],
  essai: { audio: ["Essaie les voix ici, avec la tienne", "Try the voices here, with your own"], optic: ["Monte un best-of ici, avec tes clips", "Make a montage here, with your clips"] }, gratuit: ["Gratuit", "Free"], premium: ["Premium", "Premium"],
  pied: ["Premium vient du rôle Premium sur le Discord Visxeur.", "Premium comes from the Premium role on the Visxeur Discord."],
  installer: ["Installer %s", "Install %s"], arrive: ["%s se télécharge. La suite :", "%s is downloading. Next:"],
  ouvre: ["<b>Ouvre %s</b>, en haut à droite de ton navigateur ou dans Téléchargements. S'il le retient, choisis « Conserver ».", "<b>Open %s</b>, at the top right of your browser or in Downloads. If it holds the file back, choose “Keep”."],
  bleu: ["<b>Windows affiche ce message bleu ?</b> C'est normal : il l'affiche pour les applis sans signature payante. Deux clics et c'est passé.", "<b>Windows shows this blue message?</b> That's normal: it shows it for apps without a paid signature. Two clicks and it's gone."],
  compte: ["<b>Connecte ton compte Discord</b> : l'appli ne s'utilise pas sans.", "<b>Sign in with Discord</b>: the app needs it."],
  protege: ["Windows a protégé votre ordinateur", "Windows protected your PC"], empeche: ["Microsoft Defender SmartScreen a empêché le démarrage d'une application non reconnue.", "Microsoft Defender SmartScreen prevented an unrecognized app from starting."],
  infos: ["Informations complémentaires", "More info"], non: ["Ne pas exécuter", "Don't run"], executer: ["Exécuter quand même", "Run anyway"], application: ["Application :", "App:"], editeur: ["Éditeur : Éditeur inconnu", "Publisher: Unknown publisher"],
  dessin1: ["D'abord : Informations complémentaires", "First: More info"], dessin2: ["Puis : Exécuter quand même", "Then: Run anyway"],
};
// Ce que le script de la page écrit lui-même
const VX_DL_JS_DIT = {
  envoyer: ["M'envoyer le lien pour mon PC", "Send me the link for my PC"], surpc: ["Pour Windows 10 et 11 : ouvre le lien sur ton PC", "For Windows 10 and 11: open the link on your PC"],
  ouvrir: ["À ouvrir sur mon PC :", "To open on my PC:"], copie: ["Lien copié", "Link copied"], copier: ["Copie ce lien :", "Copy this link:"], version: ["Version %s · Windows 10 et 11", "Version %s · Windows 10 and 11"],
};
// L'image et le texte qui s'affichent quand on colle le lien sur Discord, WhatsApp, X… : une affiche par page et par langue, celle du défi sinon
const vxAffiche = adresse => {
  const n = new URL(adresse).pathname.split("/").pop(), p = [["telecharger", "download"]].concat(VX_DL_OUTILS.pages.map(x => x[0])).find(x => x[1] && x.includes(n));
  return VX_IMAGES + (p ? "lien-" + p[0] + (p[1] === n ? "-en" : "-fr") : "apercu") + ".jpg";
};
const vxApercu = (titre, texte, adresse) => [["og:type", "website"], ["og:site_name", "Visxeur"], ["og:title", titre], ["og:description", texte], ["og:url", adresse], ["og:image", vxAffiche(adresse)], ["og:image:width", "1200"], ["og:image:height", "630"]]
  .map(x => '<meta property="' + x[0] + '" content="' + vxEsc(x[1]) + '">').join("") + '<meta name="description" content="' + vxEsc(texte) + '"><meta name="twitter:card" content="summary_large_image"><meta name="theme-color" content="#0b0c0f"><link rel="icon" href="' + VX_IMAGES + 'logo-optic.webp">';
const vxEsc = s => String(s).replace(/[&<>"']/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));

function vxTelecharger(env, en = 0) {
  const x = {}, js = {}, adresses = ["/visxeur/telecharger", "/visxeur/download"].map(p => env.URL_BOT + p), ici = (fr, an) => "/visxeur/" + [fr, an][en];
  for (const k in VX_DL_DIT) x[k] = VX_DL_DIT[k][en];
  for (const k in VX_DL_JS_DIT) js[k] = VX_DL_JS_DIT[k][en];
  const discord = /^https:\/\/[^\s"<>]+$/.test(env.INVITATION || "") ? env.INVITATION : "";
  const logo = (k, t) => '<img src="' + VX_IMAGES + "logo-" + k + '.webp" width="' + t + '" height="' + t + '" alt="">';
  // Le message de Windows, dessiné : où cliquer, dans l'ordre
  const alerte = (l, fin) => '<figure><div class="alerte" aria-hidden="true"><b>' + x.protege + "</b><p>" + x.empeche + (fin ? "<br><br>" + x.application + " " + l.fichier + "<br>" + x.editeur : '<br><u class="ici">' + x.infos + "</u>") + "</p>" +
    "<div>" + (fin ? '<i class="ici">' + x.executer + "</i>" : "") + "<i>" + x.non + "</i></div></div><figcaption>" + (fin ? x.dessin2 : x.dessin1) + "</figcaption></figure>";
  const produit = (k, l) => '<section class="produit" id="' + k + '"><div class="tete">' + logo(k, 56) + "<div><h2>" + l.nom + "</h2><p>" + l.slogan[en] + "</p></div></div>" +
    '<img class="capture" src="' + VX_IMAGES + k + (en ? "-en" : "") + '.webp" width="2000" height="1257" alt="' + x.fenetre.replace("%s", l.nom) + '">' +
    '<div class="bas"><div><p class="texte">' + l.texte[en] + '</p><a class="telecharger" id="dl-' + k + '" href="' + l.lien + '" rel="noopener">' + x.telecharger + '</a><small id="v-' + k + '">' + x.windows + "</small>" +
    '<a class="essai" href="' + (k === "audio" ? ici("voix", "voice") : ici("bestof", "montage")) + '">' + VX_DL_DIT.essai[k][en] + "</a></div>" +
    "<dl>" + l.points.map(p => "<div><dt>" + p[0][en] + "</dt><dd>" + p[1][en] + "</dd></div>").join("") + "</dl></div>" +
    '<p class="offre"><b>' + x.gratuit + "</b> " + l.gratuit[en] + '</p><p class="offre"><b class="prem">' + x.premium + "</b> " + l.premium[en] + "</p>" +
    '<details id="guide-' + k + '"><summary data-suite="' + x.arrive.replace("%s", l.nom) + '">' + x.installer.replace("%s", l.nom) + "</summary><ol>" +
    "<li>" + x.ouvre.replace("%s", l.fichier) + "</li><li>" + x.bleu + '<div class="alertes">' + alerte(l, false) + alerte(l, true) + "</div></li><li>" + x.compte + "</li>" +
    l.etapes.map(e => "<li>" + e[en] + "</li>").join("") + "</ol>" + (l.note ? "<p>" + l.note[en] + "</p>" : "") + "</details></section>";
  const defi = en ? ["/visxeur/challenge", "Someone’s aiming at you. See him?", "Today’s challenge: survive 5 nights. Nothing to install."] : ["/visxeur/defi", "Quelqu'un te vise. Tu le vois ?", "Le défi du jour : survis à 5 nuits. Sans rien installer."];
  return "<!doctype html>\n<html lang=\"" + ["fr", "en"][en] + "\"><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">" +
    "<title>" + x.titre + "</title>" + vxApercu(x.h1.slice(0, -1), x.resume, adresses[en]) +
    '<link rel="canonical" href="' + adresses[en] + '"><link rel="alternate" hreflang="fr" href="' + adresses[0] + '"><link rel="alternate" hreflang="en" href="' + adresses[1] + '">' +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700&display=swap" rel="stylesheet">' +
    "<style>" + VX_CSS_DL + VX_CSS_OUTILS + "</style></head><body>" +
    '<header><b>Visxeur</b><nav><a href="' + adresses[1 - en] + '" hreflang="' + ["en", "fr"][en] + '">' + x.langue + "</a>" +
    '<a href="#audio">Audio</a><a href="#optic">Optic</a><a class="garde" href="#outils">' + VX_DL_OUTILS.nom[en] + "</a>" + (discord ? '<a href="' + vxEsc(discord) + '" rel="noopener">Discord</a>' : "") + "</nav></header>" +
    "<main><h1>" + x.h1 + '</h1><p class="intro">' + x.intro + "</p>" +
    '<a class="defi" href="' + defi[0] + '"><b>' + defi[1] + "</b><span>" + defi[2] + "</span></a>" +
    produit("audio", VX_LOGICIELS.audio) + produit("optic", VX_LOGICIELS.optic) +
    '<section id="outils"><h2>' + VX_DL_OUTILS.titre[en] + '</h2>' + vxOutils(VX_DL_OUTILS.pages, en) + "</section>" +
    '<p class="pied">' + x.pied + "</p></main>" +
    "<script>var DIT = " + JSON.stringify(js) + ";" + VX_JS_DL + "</script></body></html>";
}

const VX_CSS_OUTILS = ".outils{display:grid;grid-template-columns:repeat(auto-fill,minmax(min(230px,calc(50% - 5px)),1fr));gap:10px;margin-top:18px}.outils a{padding-bottom:16px;border-radius:18px;overflow:hidden;background:var(--carte);color:var(--t);text-decoration:none}.outils a:hover{background:#20232a}.outils i{display:block;margin-bottom:12px;aspect-ratio:4/3;background:#20232a url(" + VX_IMAGES + "outils-fr.webp) 0 50%/2142% 102%}:lang(en) .outils i{background-image:url(" + VX_IMAGES + "outils-en.webp)}.outils b,.outils span{display:block;padding:0 16px}.outils b{margin-bottom:2px;font-size:17px;line-height:1.3}.outils span{font-size:15px;line-height:1.4;color:var(--d)}@media(max-width:480px){.outils b,.outils span{padding:0 12px}.outils span{font-size:14px}}";
// Un dessin par outil : une seule image, dans l'ordre de VX_DL_OUTILS.pages, les applis en dernier. Grossie de 2 % : le dessin voisin ne dépasse jamais
const vxOutils = (pages, en) => '<div class="outils">' + pages.filter(p => p[0][en]).map(p => '<a href="/visxeur/' + p[0][en] + '"><i style="background-position:' + ((VX_DL_OUTILS.pages.indexOf(p) + 21) % 21 * 1.02 + .01) / 20.42 * 100 + '% 50%"></i><b>' + p[1][en] + "</b><span>" + p[2][en] + "</span></a>").join("") + "</div>";
// En bas de chaque page sans installation : les trois suivantes, puis les applis. ici : l'adresse française de la page
function vxAutres(en, ici) {
  const l = VX_DL_OUTILS.pages.filter(p => p[0][en]), i = l.findIndex(p => p[0][0] === ici);
  return "<style>" + VX_CSS_OUTILS + "main{padding-bottom:72px}</style><section><h2>" + ["Essaie aussi", "Try these too"][en] + "</h2>" + vxOutils([1, 2, 3].map(n => l[(i + n) % l.length]).concat([[["telecharger", "download"], ["Les applis Visxeur", "The Visxeur apps"], ["Ta voix, ton son, tes couleurs, tes clips. Gratuites, sur Windows.", "Your voice, your sound, your colours, your clips. Free, on Windows."]]]), en) + "</section>";
}

// Les pages qui marchent sans rien installer : adresse, nom, ce qu'elle fait (français puis anglais)
const VX_DL_OUTILS = {
  nom: ["Sans installer", "No install"], titre: ["Sans rien installer", "Nothing to install"],
  pages: [
    [["generique", "credits"], ["Le générique de ton année", "Roll the credits on your year"], ["Ton année finit comme un film. Tes potes jouent dedans.", "Your year ends like a movie. Your friends are in it."]],
    [["coupable", "culprit"], ["Qui fait laguer ton jeu ?", "Who’s making your game lag?"], ["Six suspects, 20 secondes de test, un coupable.", "Six suspects, a 20-second test, one culprit."]],
    [["tube", "song"], ["Tube", "Hit maker"], ["Dis une phrase : elle devient une chanson, avec ta voix.", "Say a sentence: it becomes a song, in your voice."]],
    [["soustitres", "captions"], ["Sous-titres TikTok", "TikTok captions"], ["Dépose un clip : ils se font tout seuls, gros mots bipés.", "Drop a clip: they write themselves, swear words bleeped."]],
    [["duo", "duo-test"], ["Teste ton duo", "Test your duo"], ["7 questions chacun : duo de rêve ou catastrophe ?", "7 questions each: dream team or disaster?"]],
    [["heures", "hours"], ["Tes heures de jeu, en vrai", "Your gaming hours, for real"], ["Tape tes heures : jours, argent, voyages vers la Lune.", "Type your hours: days, money, trips to the Moon."]],
    [["raid", "raid-calculator"], ["Raid Rust", "Rust raid"], ["Combien de C4 et de roquettes pour chaque porte.", "How many C4 and rockets for every door."]],
    [["base", "daily-raid"], ["Raid du jour", "Daily raid"], ["Une base Rust en 3D, 5 secondes pour trouver l'armoire.", "A 3D Rust base, 5 seconds to find the cupboard."]],
    [["genes", "genetics"], ["Gènes Rust", "Rust genetics"], ["Quels plants croiser pour un clone parfait.", "Which plants to cross for a perfect clone."]],
    [["wipe", "next-wipe"], ["Prochain wipe Rust", "Next Rust wipe"], ["Le compte à rebours, et toutes les dates.", "The countdown, and every date."]],
    [["setup", "setup-test"], ["Teste ton setup", "Test your setup"], ["Les vrais Hz de ton écran, ta souris, tes réflexes.", "Your real screen Hz, your mouse, your reflexes."]],
    [["voix", "voice"], ["Changeur de voix", "Voice changer"], ["Une phrase, 22 voix.", "One sentence, 22 voices."]],
    [["sons", "soundboard"], ["Soundboard", "Soundboard"], ["36 sons à lancer, et de quoi piéger un pote.", "36 sounds to play, and a way to prank a friend."]],
    [["micro", "mic"], ["Test micro", "Mic test"], ["Écoute-toi comme tes potes t'entendent.", "Hear yourself the way your friends do."]],
    [["reticules", "crosshairs"], ["Vole un réticule", "Steal a crosshair"], ["Essaie-les sur des cibles, copie le code.", "Try them on targets, copy the code."]],
    [["reticule", "crosshair"], ["Créateur de réticule", "Crosshair maker"], ["Pour Valorant, CS2 et tous les autres.", "For Valorant, CS2 and every other game."]],
    [["sensi", "sens"], ["Sensibilité", "Sensitivity"], ["La même dans tous tes jeux, et un test de visée.", "The same in every game, and an aim test."]],
    [["bestof", "montage"], ["Best-of", "Montage"], ["Dépose tes clips, la vidéo se monte toute seule.", "Drop your clips, the video edits itself."]],
    [["defi", "challenge"], ["Défi du jour", "Daily challenge"], ["Quelqu'un te vise. Survis à 5 nuits.", "Someone’s aiming at you. Survive 5 nights."]],
    [["bot", "bot"], ["Dans ton Discord", "In your Discord"], ["/generique, /duo, /raid, /base, /wipe et /duel dans tous tes serveurs.", "/credits, /duo, /raid, /base, /wipe and /duel in all your servers."]],
  ],
};

const VX_CSS_DL = `
:root{--fond:#0e0f12;--carte:#17191e;--t:#f4f5f7;--d:#969ca8}
#audio{--a:#ff7ac0}#optic{--a:#8ea6ff}
*{box-sizing:border-box}html{background:var(--fond);scroll-behavior:smooth}
body{margin:0;color:var(--t);font:16px/1.55 Inter,system-ui,Segoe UI,sans-serif}
header,main{max-width:1080px;margin:0 auto;padding:0 24px}
header{display:flex;justify-content:space-between;align-items:center;height:72px}header b{font-size:18px}
nav{display:flex;flex-wrap:wrap;gap:6px 24px}nav a{color:var(--d);text-decoration:none;font-weight:500}nav a:hover{color:var(--t)}
h1{margin:64px 0 12px;max-width:13em;font-size:clamp(34px,6vw,60px);line-height:1.08;font-weight:700;letter-spacing:-.03em}
.intro{margin:0 0 56px;font-size:19px;color:var(--d)}
.produit{background:var(--carte);border-radius:24px;padding:36px;margin-bottom:28px;scroll-margin-top:20px}
.tete{display:flex;align-items:center;gap:16px;margin-bottom:28px}.tete p{margin:0;color:var(--d)}
h2{margin:0;font-size:28px;letter-spacing:-.02em;line-height:1.2}
.capture{display:block;width:100%;height:auto;border-radius:14px;background:var(--fond)}
.bas{display:grid;grid-template-columns:5fr 6fr;gap:48px;margin:32px 0 28px}
.texte{margin:0 0 22px;font-size:18px}.essai{display:inline-block;margin-top:14px;padding:8px 0;color:var(--t);font-weight:600;text-underline-offset:4px}
#outils{margin:56px 0;scroll-margin-top:20px}
.defi{display:block;margin:-20px 0 32px;padding:22px 28px;border-radius:20px;background:#8ea6ff;color:#101114;text-decoration:none}.defi b{display:block;font-size:22px;letter-spacing:-.02em}.defi:hover{filter:brightness(1.06)}
.telecharger{display:inline-block;border:0;font:inherit;cursor:pointer;padding:14px 30px;border-radius:12px;background:var(--a);color:#101114;font-weight:700;text-decoration:none}
.telecharger:hover{filter:brightness(1.1)}a:focus-visible,summary:focus-visible{outline:2px solid var(--t);outline-offset:3px}
small{display:block;margin-top:10px;font-size:13px;color:var(--d)}
dl{display:grid;grid-template-columns:1fr 1fr;gap:20px 28px;margin:0}dt{font-weight:600}dd{margin:2px 0 0;color:var(--d);font-size:15px}
.offre{margin:0 0 6px;color:var(--d);font-size:15px}.offre b{display:inline-block;min-width:84px;color:var(--t)}.offre .prem{color:#ffc857}
details{margin-top:24px;border-radius:16px;background:var(--fond);color:var(--d);scroll-margin-top:20px}summary{padding:18px 22px;cursor:pointer;color:var(--t);font-weight:600}
details ol{margin:0;padding:4px 22px 6px;list-style:none;counter-reset:n}details li{position:relative;padding:0 0 22px 44px;counter-increment:n}details li b{color:var(--t);font-weight:600}details>p{margin:0;padding:0 22px 20px;font-size:14px}
details li:before{content:counter(n);position:absolute;left:0;top:-1px;width:28px;height:28px;border-radius:50%;background:var(--a);color:#101114;font-weight:700;font-size:14px;line-height:28px;text-align:center}
.suite{box-shadow:0 0 0 2px var(--a)}.suite summary{font-size:20px;letter-spacing:-.01em}
.alertes{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:16px;max-width:760px;margin-top:16px}figure{margin:0}figcaption{margin-top:8px;font-size:14px;color:var(--t);font-weight:600}
.alerte{display:flex;flex-direction:column;min-height:236px;padding:18px 18px 16px;background:#0a5fb4;color:#fff;font:13px/1.45 "Segoe UI",system-ui,sans-serif}.alerte b{color:#fff;font-size:18px;font-weight:400;line-height:1.25}.alerte p{flex:1;margin:10px 0 14px}
.alerte div{display:flex;flex-wrap:wrap;justify-content:flex-end;gap:12px}.alerte i{padding:6px 12px;border:2px solid #ffffff80;font-style:normal;white-space:nowrap}.alerte .ici{outline:3px solid #ffc857;outline-offset:3px}.alerte u.ici{display:inline-block;margin-top:10px}
.pied{margin:32px 0 64px;font-size:14px;color:var(--d)}
@media(max-width:480px){header{flex-direction:column;align-items:flex-start;gap:10px;height:auto;padding-top:22px}nav{gap:18px}}@media(max-width:350px){nav{gap:12px;font-size:14px}}@media(max-width:760px){nav .garde{display:none}.bas{grid-template-columns:1fr;gap:28px}.produit{padding:22px}h1{margin-top:32px}.intro{margin-bottom:36px}}
@media(max-width:620px){.alertes{grid-template-columns:minmax(0,1fr)}details ol{padding:4px 16px 6px}details li{padding-left:40px}}@media(max-width:420px){dl{grid-template-columns:1fr}}
@media(prefers-reduced-motion:reduce){html{scroll-behavior:auto}}
`;

const VX_JS_DL = `
"use strict";
var DEPOT = "${VX_DEPOT}";
// Un téléphone ne peut rien installer : le bouton y envoie le lien vers le PC
var TELEPHONE = /Android|iPhone|iPad|Mobile/i.test(navigator.userAgent) || (navigator.maxTouchPoints > 1 && /Mac/.test(navigator.platform));
if (TELEPHONE) document.querySelector(".defi").after(document.getElementById("outils"));  // et ce qui marche tout de suite passe devant
document.querySelectorAll(".telecharger").forEach(function (a) {
  if (TELEPHONE) { a.textContent = DIT.envoyer; document.getElementById(a.id.replace("dl-", "v-")).textContent = DIT.surpc; }
  a.addEventListener("click", function (ev) {
    if (TELEPHONE) {
      ev.preventDefault();
      var lien = location.origin + location.pathname;
      if (navigator.share) navigator.share({ text: DIT.ouvrir, url: lien }).catch(function () {});
      else if (navigator.clipboard) navigator.clipboard.writeText(lien).then(function () { a.textContent = DIT.copie; }, function () { prompt(DIT.copier, lien); });
      else prompt(DIT.copier, lien);
    } else {  // le fichier arrive : la suite s'ouvre au même moment
      var guide = document.getElementById(a.id.replace("dl-", "guide-")), titre = guide.querySelector("summary");
      guide.open = true; guide.className = "suite"; titre.textContent = titre.dataset.suite;
      setTimeout(function () { guide.scrollIntoView({ block: "start" }); }, 300);
    }
    fetch("/visxeur/telecharger/clic", { method: "POST", keepalive: true, headers: { "X-Visxeur": "1", "Content-Type": "application/json" }, body: JSON.stringify({ app: TELEPHONE ? "envoi" : a.id.replace("dl-", "") }) }).catch(function () {});
  });
});
// Dernière version : lue chez GitHub par le navigateur du visiteur (sans clé). Sans réponse, les liens de repli restent valables.
fetch("https://api.github.com/repos/" + DEPOT + "/releases?per_page=100").then(function (r) { return r.json(); }).then(function (l) {
  if (!Array.isArray(l)) return;
  function cle(v) { return v.split(".").reduce(function (a, n) { return a * 1000 + Number(n); }, 0); }
  // La plus haute version, pas la première de la liste : GitHub range 0.9.0 avant 0.11.0
  function dernier(prefixe, fichier) {
    var d = null;
    l.forEach(function (r) {
      if (r.draft || r.prerelease || r.tag_name.indexOf(prefixe) !== 0 || !/^\\d+\\.\\d+\\.\\d+$/.test(r.tag_name.slice(prefixe.length))) return;
      var v = r.tag_name.slice(prefixe.length), f = r.assets.filter(function (a) { return a.name === fichier; })[0];
      if (f && (!d || cle(v) > cle(d.version))) d = { version: v, url: f.browser_download_url };
    });
    return d;
  }
  [["audio", "v", "VisxeurAudio.exe"], ["optic", "optic-v", "VXOptic.exe"]].forEach(function (x) {
    var d = dernier(x[1], x[2]);
    if (!d) return;
    if (TELEPHONE) return;
    document.getElementById("dl-" + x[0]).href = d.url;
    document.getElementById("v-" + x[0]).textContent = DIT.version.replace("%s", d.version);
  });
}).catch(function () {});
`;

const VX_CSS_COMPTE = `
:root{--fond:#0e0f12;--carte:#17191e;--t:#f4f5f7;--d:#969ca8;--a:#8ea6ff}
*{box-sizing:border-box}html{background:var(--fond)}
body{margin:0;min-height:100vh;display:grid;place-items:center;padding:20px;color:var(--t);font:16px/1.5 Inter,system-ui,Segoe UI,sans-serif}
main{width:100%;max-width:820px;min-height:486px;display:grid;grid-template-columns:300px 1fr;border-radius:22px;overflow:hidden;background:var(--carte)}
.art{display:grid;align-content:center;justify-items:center;gap:40px;background:var(--a);color:#101114;font-weight:700}
.art svg{width:206px;height:206px}
.anneau{fill:none;stroke:#101114;stroke-width:34;stroke-linecap:round;stroke-dasharray:461 79.4;transform-origin:center;transform:rotate(1.2deg);transition:stroke-dasharray .7s}
.attente .anneau{animation:tour 2.4s linear infinite}.ferme .anneau{stroke-dasharray:541 0}
@keyframes tour{to{transform:rotate(361.2deg)}}
.corps{padding:44px 40px;display:flex;flex-direction:column;justify-content:center;min-width:0}
h1{margin:0;font-size:28px;line-height:1.2;letter-spacing:-.02em;overflow-wrap:anywhere}#vx-sous{margin:6px 0 24px;color:var(--d);font-size:15px}
#vx-contenu{display:grid;gap:12px}
.b{display:flex;align-items:center;justify-content:center;gap:12px;min-height:52px;padding:10px 20px;border:0;border-radius:13px;background:#24272e;color:var(--t);font:inherit;font-weight:600;text-decoration:none;cursor:pointer}
.b:hover{filter:brightness(1.12)}.b.fort{background:var(--a);color:#101114;font-weight:700}.b.discord{background:#5865f2;color:#fff}.b.google{background:#fff;color:#1f1f1f}.b.google:hover{filter:brightness(.94)}
.b:focus-visible,.lien:focus-visible{outline:2px solid var(--t);outline-offset:3px}
.lien{justify-self:start;padding:6px 0;border:0;background:none;color:var(--d);font:inherit;font-size:14px;text-decoration:underline;text-underline-offset:3px;cursor:pointer}.lien:hover{color:var(--t)}
.code{display:grid;grid-template-columns:repeat(4,1fr) 6px repeat(4,1fr);gap:6px;margin-bottom:10px}
.code span{display:grid;place-items:center;height:62px;border-radius:12px;background:#ffffff14;font-size:26px;font-weight:700}.code i{height:1px}
.rang{justify-self:start;padding:4px 15px;border-radius:15px;background:#5b616d;font-size:14px;font-weight:700}.rang.premium{background:#ffc857;color:#101114}.rang.booster{background:#b44cff}.rang.cocreator{background:#6f7dff;color:#101114}.rang.staff{background:#7fd0ff;color:#101114}.rang.investor{background:#2bff5b;color:#101114}.rang.streamer{background:#ff8a3d;color:#101114}.rang.ceo{background:#ff4d5e;color:#101114}
.amis{display:grid;gap:10px;padding:18px;border-radius:16px;background:#ffffff0d}.amis span{color:var(--d);font-size:14px}.amis strong{color:var(--t);letter-spacing:.12em}.amis .b{min-height:44px;background:#ffffff1a}
.amis form{display:grid;grid-template-columns:1fr auto;gap:8px}.amis label{grid-column:1/-1;color:var(--d);font-size:14px}.amis input{min-width:0;padding:0 14px;border:0;border-radius:13px;background:#0e0f12;color:var(--t);font:inherit;letter-spacing:.12em;text-transform:uppercase}.amis input:focus-visible{outline:2px solid var(--a)}
.note{margin:0;color:var(--d);font-size:14px}.note b{color:var(--t)}
#vx-msg{margin:16px 0 0;font-size:14px}#vx-msg:empty{display:none}#vx-msg.erreur{color:#ff7a7a}
@media(max-width:720px){main{grid-template-columns:1fr;min-height:0}.art{padding:32px 0 24px;gap:20px}.art svg{width:120px;height:120px}.corps{padding:28px 22px 32px}.code span{height:50px;font-size:20px;border-radius:9px}}
@media(prefers-reduced-motion:reduce){.attente .anneau{animation:none}.anneau{transition:none}}
`;

const VX_CORPS = `<main id="vx">
<div class="art"><svg viewBox="0 0 206 206" aria-hidden="true"><circle class="anneau" cx="103" cy="103" r="86"/><circle cx="103" cy="103" r="27" fill="#fff"/></svg><span id="vx-art">Un seul compte Visxeur</span></div>
<div class="corps"><h1 id="vx-titre">Chargement…</h1><p id="vx-sous">Ton compte pour Visxeur Audio et VX Optic.</p><div id="vx-contenu"></div><p id="vx-msg" role="status"></p></div>
</main>
<script>
"use strict";
var BOT_ID = "__BOT_ID__", ADRESSE = "__ADRESSE__";
var EN = !/^fr/i.test(navigator.language || "fr");
function L(fr, en) { return EN ? en : fr; }
function $(s) { return document.querySelector(s); }
if (EN) { document.documentElement.lang = "en"; document.title = "Your Visxeur account"; $("#vx-art").textContent = "One Visxeur account"; $("#vx-titre").textContent = "Loading…"; $("#vx-sous").textContent = "Your account for Visxeur Audio and VX Optic."; }
// Les réponses du site sont en français : celles qu'on peut voir ici
var ERREURS = { "Connexion refusée.": "Sign-in refused.", "Discord n'a pas validé la connexion, réessaie.": "Discord did not confirm the sign-in, try again.", "Connecte-toi d'abord.": "Sign in first.",
  "Ce code a expiré : relance la connexion depuis l'appli.": "This code has expired: start the sign-in again from the app.", "Connexion Google expirée, réessaie.": "Google sign-in expired, try again.", "Connexion Google annulée.": "Google sign-in cancelled.",
  "Google a refusé la connexion.": "Google refused the sign-in." };
function e(s) { return String(s == null ? "" : s).replace(/[&<>"']/g, function (c) { return { "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]; }); }
function msg(t, erreur) { $("#vx-msg").textContent = EN && ERREURS[t] || t || ""; $("#vx-msg").className = erreur ? "erreur" : ""; }
function api(chemin, corps) {
  return fetch(chemin, { method: corps === undefined ? "GET" : "POST", headers: { "X-Visxeur": "1", "Content-Type": "application/json" }, body: corps === undefined ? undefined : JSON.stringify(corps), credentials: "same-origin" })
    .catch(function () { throw new Error(L("Pas de connexion internet.", "No internet connection.")); })
    .then(function (r) { return r.json().then(function (d) { if (!r.ok) throw new Error(d.erreur || L("Erreur", "Error")); return d; }); });
}
// Le code de l'appli survit à l'aller-retour chez Discord ou Google ; « via » non : jamais de boucle
var q = new URLSearchParams(location.search), via = q.get("erreur") ? null : q.get("via"), fait = false;
if (/^[A-Z2-9]{8}$/.test(q.get("code") || "")) { try { sessionStorage.setItem("vx_code", q.get("code")); } catch (err) {} }
if (q.get("erreur")) msg(q.get("erreur"), true);
if (/^[A-Z2-9]{6}$/.test(q.get("parrain") || "")) { try { sessionStorage.setItem("vx_parrain", q.get("parrain")); } catch (err) {} }
if (q.get("code") || q.get("erreur") || q.get("parrain")) history.replaceState(null, "", "/visxeur");
function codeAppli() { try { return sessionStorage.getItem("vx_code"); } catch (err) { return null; } }
function codeAmi() { try { return sessionStorage.getItem("vx_parrain"); } catch (err) { return null; } }
function oublierAmi() { try { sessionStorage.removeItem("vx_parrain"); } catch (err) {} }
function oublier() { try { sessionStorage.removeItem("vx_code"); } catch (err) {} }
var DISCORD_SVG = '<svg width="24" height="24" viewBox="0 0 24 24" fill="#fff" aria-hidden="true"><path d="M20.3 4.4A19.8 19.8 0 0 0 15.4 2.9l-.6 1.3a18.3 18.3 0 0 0-5.5 0l-.6-1.3a19.7 19.7 0 0 0-5 1.5C.5 9 -.3 13.6.1 18.1a19.9 19.9 0 0 0 6 3l1.3-2a13 13 0 0 1-1.9-1l.4-.3a14.2 14.2 0 0 0 12.2 0l.4.3a12.3 12.3 0 0 1-1.9 1l1.3 2a19.8 19.8 0 0 0 6-3c.5-5.2-.8-9.7-3.6-13.7ZM8 15.3c-1.2 0-2.2-1.1-2.2-2.4s1-2.4 2.2-2.4 2.2 1.1 2.2 2.4-1 2.4-2.2 2.4Zm8 0c-1.2 0-2.2-1.1-2.2-2.4s1-2.4 2.2-2.4 2.2 1.1 2.2 2.4-1 2.4-2.2 2.4Z"/></svg>';
var GOOGLE_SVG = '<svg width="22" height="22" viewBox="0 0 48 48" aria-hidden="true"><path fill="#EA4335" d="M24 9.5c3.54 0 6.71 1.22 9.21 3.6l6.85-6.85C35.9 2.38 30.47 0 24 0 14.62 0 6.51 5.38 2.56 13.22l7.98 6.19C12.43 13.72 17.74 9.5 24 9.5Z"/><path fill="#4285F4" d="M46.98 24.55c0-1.57-.15-3.09-.38-4.55H24v9.02h12.94c-.58 2.96-2.26 5.48-4.78 7.18l7.73 6c4.51-4.18 7.09-10.36 7.09-17.65Z"/><path fill="#FBBC05" d="M10.53 28.59a14.5 14.5 0 0 1 0-9.18l-7.98-6.19a24 24 0 0 0 0 21.56l7.98-6.19Z"/><path fill="#34A853" d="M24 48c6.48 0 11.93-2.13 15.89-5.81l-7.73-6c-2.15 1.45-4.92 2.3-8.16 2.3-6.26 0-11.57-4.22-13.47-9.91l-7.98 6.19C6.51 42.62 14.62 48 24 48Z"/></svg>';
function duree(ms) { var m = Math.max(1, Math.ceil(ms / 60000)); return m < 60 ? m + " min" : Math.floor(m / 60) + " h " + String(m % 60).padStart(2, "0"); }
function lienDiscord() {
  var aleat = "vx" + Array.from(crypto.getRandomValues(new Uint8Array(16)), function (b) { return b.toString(16).padStart(2, "0"); }).join("");
  try { sessionStorage.setItem("vx_etat", aleat); } catch (err) {}
  location.href = "https://discord.com/oauth2/authorize?client_id=" + BOT_ID + "&response_type=token&scope=identify&redirect_uri=" + encodeURIComponent(ADRESSE) + "&state=" + aleat;
}
function montrer(etat, titre, sous, contenu) {
  $("#vx").className = etat; $("#vx-titre").textContent = titre; $("#vx-sous").textContent = sous; $("#vx-contenu").innerHTML = contenu;
}
function afficher(d) {
  var code = codeAppli();
  if (fait) return montrer("ferme", L("C'est bon, " + d.nom + " !", "All set, " + d.nom + "!"), L("L'appli est connectée. Tu peux fermer cette page et y retourner.", "The app is signed in. You can close this page and go back to it."), "");
  if (!d.connecte) {
    if (via === "discord") return lienDiscord();
    if (via === "google" && d.google) { location.href = "/visxeur/google"; return; }
    return montrer("", codeAmi() ? L("Un ami t’invite", "A friend invites you") : L("Connecte-toi", "Sign in"), codeAmi() ? L("Crée ton compte Visxeur avec Discord.", "Create your Visxeur account with Discord.") : code ? L("Pour activer l'appli Visxeur sur ton PC.", "To activate the Visxeur app on your PC.") : L("Un compte pour Visxeur Audio et VX Optic.", "One account for Visxeur Audio and VX Optic."),
      '<button class="b discord" data-a="discord" type="button">' + DISCORD_SVG + L("Continuer avec Discord", "Continue with Discord") + "</button>" +
      (d.google ? '<a class="b google" href="/visxeur/google">' + GOOGLE_SVG + L("Continuer avec Google", "Continue with Google") + "</a>" : ""));
  }
  var qui = '<button class="lien" data-a="sortir" type="button">' + L("Connecté : ", "Signed in: ") + e(d.nom) + L(". Changer de compte", ". Switch account") + "</button>";
  if (code) return montrer("attente", L("C'est bien ton appli ?", "Is this your app?"), L("Compare ce code avec celui affiché dans l'appli, sur ton PC.", "Compare this code with the one shown in the app, on your PC."),
    '<div class="code" aria-label="Code ' + e(code) + '"><span>' + code.slice(0, 4).split("").map(e).join("</span><span>") + "</span><i></i><span>" + code.slice(4).split("").map(e).join("</span><span>") + "</span></div>" +
    '<button class="b fort" data-a="valider" type="button">' + L("Oui, activer l’appli", "Yes, activate the app") + '</button><button class="b" data-a="refuser" type="button">' + L("Non, ce n’est pas le même", "No, it is not the same") + "</button>" + qui);
  var rang = d.essai_fin ? L("Premium offert : encore ", "Free Premium: time left ") + duree(d.essai_fin - Date.now()) : { ceo: "Creator", cocreator: "Co-Creator", staff: "Staff", investor: L("Investisseur", "Investor"), streamer: "Streamer", premium: "Premium", booster: "Booster" }[d.rang] || "Basic";
  montrer("ferme", d.nom, d.discord ? L("Discord lié : ", "Discord linked: ") + d.discord : L("Discord pas encore lié : ton grade ne peut pas être reconnu.", "Discord not linked yet: your rank cannot be recognised."),
    '<span class="rang ' + (d.rang === "basic" ? "" : d.rang) + '">' + rang + "</span>" + (d.email ? '<p class="note">' + e(d.email) + "</p>" : "") +
    (d.discord ? "" : '<button class="b discord" data-a="discord" type="button">' + DISCORD_SVG + L("Lier mon Discord", "Link my Discord") + "</button>") +
    (d.premium ? "" : '<a class="b fort" href="' + e(d.invitation) + '" target="_blank" rel="noopener">' + L("Passer Premium sur le Discord", "Get Premium on the Discord") + "</a>") +
    '<div id="vx-amis"></div><button class="b" data-a="sortir" type="button">' + L("Se déconnecter", "Sign out") + "</button>");
  if (codeAmi() && d.discord) return ACTIONS.ami(codeAmi());
  api("/visxeur/api/parrainage").then(function (a) {
    $("#vx-amis").innerHTML = '<div class="amis"><b>' + L("Invite un ami", "Invite a friend") + "</b><span>" + (a.invites ? a.invites + L(" ami", " friend") + (a.invites > 1 ? "s" : "") + L(" déjà invité" + (a.invites > 1 ? "s" : ""), " already invited") + ". " : "") +
      L("Ton code : ", "Your code: ") + "<strong>" + e(a.code) + '</strong></span><button class="b" data-a="copier" data-lien="' + e(a.lien) + '" type="button">' + L("Copier mon lien", "Copy my link") + "</button>" +
      "</div>";
  }).catch(function () {});
}
var ACTIONS = {
  discord: lienDiscord,
  refuser: function () { oublier(); msg(L("Rien n'a été activé. Relance la connexion depuis l'appli.", "Nothing was activated. Start the sign-in again from the app.")); charger(); },
  valider: function () {
    api("/visxeur/api/appareil/valider", { code: codeAppli() }).then(function () { oublier(); fait = true; msg(""); return charger(); }).catch(function (err) { msg(err.message, true); });
  },
  copier: function (b) { navigator.clipboard.writeText(b.dataset.lien).then(function () { b.textContent = L("Lien copié", "Link copied"); }, function () { msg(b.dataset.lien); }); },
  ami: function (code) {
    oublierAmi();  // une seule fois : un refus ne doit pas revenir en boucle
    api("/visxeur/api/parrainage", { code: code }).then(charger, charger);
  },
  sortir: function () { via = null; api("/visxeur/api/deconnexion", {}).then(charger).catch(function (err) { msg(err.message, true); }); }
};
document.addEventListener("click", function (ev) { var b = ev.target.closest("[data-a]"); if (b) ACTIONS[b.dataset.a](b); });
function charger() { return api("/visxeur/api/moi").then(afficher).catch(function (err) { msg(err.message, true); }); }
var p = new URLSearchParams(location.hash.slice(1));
if (p.get("state") && /^vx/.test(p.get("state"))) {
  history.replaceState(null, "", "/visxeur");
  via = null;
  var attendu = null; try { attendu = sessionStorage.getItem("vx_etat"); } catch (err) {}
  if (p.get("error")) { msg(L("Connexion Discord annulée.", "Discord sign-in cancelled.")); charger(); }
  else if (!attendu || attendu !== p.get("state")) { msg(L("Connexion expirée, réessaie.", "Sign-in expired, try again."), true); charger(); }
  else api("/visxeur/api/discord", { token: p.get("access_token") }).then(charger).catch(function (err) { msg(err.message, true); charger(); });
} else charger();
</script>`;

// ---------- Giveaways : créés depuis le panel, publiés dans #gw, tirés au sort par la tâche de chaque minute ----------
const VX_ROLE_CLIENT = "1578930908805726341"; // prévenu à chaque nouveau giveaway
const gwDejaPremium = roles => [VX_ROLE_PREMIUM, VX_ROLE_STREAMER, VX_ROLE_INVESTOR].some(r => roles.includes(r));
const gwNombre = (n, mot) => n + " " + mot + (n > 1 ? "s" : "");

// Invitations de chaque membre = les personnes qu'il a invitées et qui sont encore là (partir et revenir ne compte qu'une fois).
// Un compte Discord de moins de 7 jours ne compte pas encore : c'est le frein aux faux comptes.
// shortcut: les 1000 derniers arrivés, ajouter la pagination au-delà de 1000 membres
async function gwInvitations(env) {
  const r = await discord(env, "POST", "/guilds/" + env.GUILD_ID + "/members-search", { limit: 1000, sort: 1 }), n = {};
  if (r.ok && r.data && Array.isArray(r.data.members)) {
    const membres = {};
    for (const { member: x, inviter_id: par } of r.data.members) {
      membres[x.user.id] = x.roles || [];
      if (par && par !== x.user.id && !x.user.bot && Number(BigInt(x.user.id) >> 22n) + 1420070400000 < Date.now() - 7 * 86400000) n[par] = (n[par] || 0) + 1;
    }
    return { n, membres };
  }
  const liens = await invitationsServeur(env); // recherche indisponible : les compteurs des liens d'invitation, sans filtre
  if (!liens) return null;
  for (const [u, qui] of Object.values(liens)) if (qui) n[qui] = (n[qui] || 0) + u;
  return { n, membres: null };
}

function gwCorps(g, nb, gagnants = []) {
  const fini = g.statut !== "ouvert", s = Math.floor(g.fin / 1000);
  const etapes = (g.invitations ? ["Invite **" + gwNombre(g.invitations, "ami") + "** avec ton propre lien d'invitation (comptes Discord de plus de 7 jours)."] : [])
    .concat("Clique sur **Participer**.", "Le bot tire **" + gwNombre(g.gagnants, "gagnant") + "** au sort à la fin.").map((t, i) => "**" + (i + 1) + ".** " + t);
  return {
    allowed_mentions: { parse: [] },
    embeds: [{
      color: fini ? 0x5B616D : BLEU, title: "🎁 " + g.titre, description: [g.texte, fini ? "" : etapes.join("\n")].filter(Boolean).join("\n\n") || undefined, footer: { text: "Visxeur" },
      fields: [
        { name: fini ? "Terminé" : "Fin", value: "<t:" + s + ":f>" + (fini ? "" : "\n<t:" + s + ":R>"), inline: true },
        { name: g.gagnants > 1 ? "Gagnants" : "Gagnant", value: fini ? gagnants.map(id => "<@" + id + ">").join(", ") || "Personne" : String(g.gagnants), inline: true },
        { name: "Condition", value: g.invitations ? gwNombre(g.invitations, "invitation") : "Aucune", inline: true },
      ],
    }],
    components: [{ type: 1, components: [{ type: 2, style: fini ? 2 : 1, custom_id: "gw:" + g.id, disabled: fini, emoji: { name: "🎉" }, label: (fini ? "Terminé" : "Participer") + (nb ? " · " + nb : "") }] }],
  };
}
async function gwAfficher(env, g, gagnants) {
  const { nb } = await env.DB.prepare("SELECT COUNT(*) AS nb FROM gw_participants WHERE gw_id = ?").bind(g.id).first();
  return discord(env, "PATCH", "/channels/" + g.channel_id + "/messages/" + g.message_id, gwCorps(g, nb, gagnants));
}

// Bouton « Participer » : tout le monde peut s'inscrire, les invitations sont revérifiées au tirage
async function gwParticiper(env, it, id) {
  const g = await env.DB.prepare("SELECT * FROM gw WHERE id = ?").bind(id).first(), u = it.member.user, roles = it.member.roles || [];
  if (!g || g.statut !== "ouvert" || g.fin <= Date.now()) return repondre(env, it, "⏰ Ce giveaway est terminé.", false);
  if (vxEquipe(roles) || await estFondateur(env, it)) return repondre(env, it, "🛡️ Le staff ne participe pas.", false);
  if (g.jours && gwDejaPremium(roles)) return repondre(env, it, "👑 Tu as déjà Premium : ce lot est pour les autres.", false);
  const inv = await gwInvitations(env);
  if (!inv) return repondre(env, it, "⚠️ Je n'arrive pas à lire les invitations. Réessaie dans une minute.", false);
  const n = inv.n[u.id] || 0, manque = g.invitations - n, fin = "<t:" + Math.floor(g.fin / 1000) + ":R>";
  const neuf = await env.DB.prepare("INSERT OR IGNORE INTO gw_participants (gw_id, membre, nom, date) VALUES (?, ?, ?, ?) RETURNING membre").bind(id, u.id, texte(u.global_name || u.username, 60), Date.now()).first();
  await repondre(env, it, manque > 0
    ? "⏳ **Inscription notée**, mais il te manque **" + gwNombre(manque, "invitation") + "** (" + n + " sur " + g.invitations + ").\nCrée ton propre lien (clic droit sur le serveur, puis **Inviter**) et envoie-le à tes amis. Ils doivent encore être là au tirage, avec un compte Discord de plus de 7 jours. Fin " + fin + "."
    : "✅ **Tu participes !**" + (g.invitations ? " Tu as " + gwNombre(n, "invitation") + "." : "") + " Tirage " + fin + ".");
  if (neuf) await gwAfficher(env, g);
}

// Donne au compte Visxeur relié à ce Discord les jours de Premium gagnés. Sans compte relié, ils attendent sa première connexion.
async function gwDonner(env, discordId) {
  const r = await env.DB.batch([
    env.DB.prepare("UPDATE vx_comptes SET essai_fin = MAX(COALESCE(essai_fin, 0), ?) + (SELECT SUM(g.jours) * 86400000 FROM gw_participants p JOIN gw g ON g.id = p.gw_id WHERE p.membre = ? AND p.gagne = 1 AND p.donne = 0) " +
      "WHERE discord_id = ? AND EXISTS (SELECT 1 FROM gw_participants WHERE membre = ? AND gagne = 1 AND donne = 0)").bind(Date.now(), discordId, discordId, discordId),
    env.DB.prepare("UPDATE gw_participants SET donne = 1 WHERE membre = ? AND gagne = 1 AND donne = 0 AND EXISTS (SELECT 1 FROM vx_comptes WHERE discord_id = ?) RETURNING gw_id").bind(discordId, discordId),
  ]);
  return r[1].results.length > 0;
}

// Renvoie un message d'erreur, ou null si le tirage est fait
async function gwTirer(env, g) {
  const inv = await gwInvitations(env);
  if (!inv) return "Discord ne donne pas les invitations, réessaie dans une minute.";
  const inscrits = (await env.DB.prepare("SELECT membre FROM gw_participants WHERE gw_id = ?").bind(g.id).all()).results.map(x => x.membre);
  const bons = inscrits.filter(id => (inv.n[id] || 0) >= g.invitations && (!inv.membres || (inv.membres[id] && !(g.jours && gwDejaPremium(inv.membres[id])))));
  for (let i = bons.length - 1; i > 0; i--) { const j = crypto.getRandomValues(new Uint32Array(1))[0] % (i + 1); [bons[i], bons[j]] = [bons[j], bons[i]]; }
  const gagnants = bons.slice(0, g.gagnants);
  // En une fois : la tâche et le bouton du panel ne peuvent pas tirer tous les deux
  const [, clos] = await env.DB.batch([
    env.DB.prepare("UPDATE gw_participants SET gagne = 1 WHERE gw_id = ? AND membre IN (SELECT value FROM json_each(?)) AND EXISTS (SELECT 1 FROM gw WHERE id = ? AND statut = 'ouvert')").bind(g.id, JSON.stringify(gagnants), g.id),
    env.DB.prepare("UPDATE gw SET statut = 'fini', fin = MIN(fin, ?) WHERE id = ? AND statut = 'ouvert' RETURNING fin").bind(Date.now(), g.id),
  ]);
  if (!clos.results.length) return "Ce giveaway est déjà terminé.";
  Object.assign(g, { statut: "fini", fin: clos.results[0].fin });
  const attend = [];
  if (g.jours) for (const id of gagnants) if (!(await gwDonner(env, id))) attend.push(id);
  const citer = l => l.map(id => "<@" + id + ">").join(", ");
  await gwAfficher(env, g, gagnants);
  await discord(env, "POST", "/channels/" + g.channel_id + "/messages", {
    message_reference: { message_id: g.message_id, fail_if_not_exists: false }, allowed_mentions: { users: gagnants },
    content: !gagnants.length ? "Giveaway terminé : personne ne remplissait la condition, donc pas de gagnant cette fois."
      : "🎉 " + citer(gagnants) + (gagnants.length > 1 ? " gagnent" : " gagne") + " **" + g.titre + "** !" + (!g.jours ? "\nContacte le staff pour recevoir ton lot."
        : (attend.length < gagnants.length ? "\nLe Premium est déjà actif dans VX Optic et Visxeur Audio." : "") +
          (attend.length ? "\n" + (attend.length < gagnants.length ? citer(attend) + " : c" : "C") + "onnecte ton Discord sur <" + env.URL_BOT + "/visxeur> pour l'activer. Les jours démarrent à ce moment-là." : "")),
  });
  return null;
}
async function gwEnAttente(env, maintenant) {
  const l = await env.DB.prepare("SELECT * FROM gw WHERE statut = 'ouvert' AND fin <= ? LIMIT 2").bind(maintenant).all();
  for (const g of l.results) await gwTirer(env, g); // en cas d'échec, nouvel essai à la minute suivante
}

function gwLire(d) {
  const entier = (v, min, max) => Math.min(max, Math.max(min, Math.round(Number(v)) || 0));
  const g = { titre: texte(d.titre, 200), texte: texte(d.texte, 1500), jours: entier(d.jours, 0, 365), gagnants: entier(d.gagnants, 1, 20), invitations: entier(d.invitations, 0, 100), fin: Math.round(Number(d.fin)) || 0 };
  if (!g.titre) return { erreur: "Écris ce qu'on gagne." };
  if (g.fin < Date.now() + 60000 || g.fin > Date.now() + 366 * 86400000) return { erreur: "Choisis une date de fin dans le futur (un an maximum)." };
  return { g };
}
async function gwPanel(env, request, p) {
  await vxTables(env);
  const m = request.method, r = p.match(/^\/api\/giveaways(?:\/(\d+)(\/tirer)?)?$/);
  if (!r) return json({ erreur: "Introuvable." }, 404);
  if (!r[1] && m === "GET") {
    const l = (await env.DB.prepare("SELECT * FROM gw WHERE statut != 'retire' ORDER BY id DESC LIMIT 20").all()).results;
    const tous = (await env.DB.prepare("SELECT * FROM gw_participants WHERE gw_id IN (SELECT value FROM json_each(?)) ORDER BY gagne DESC, date, rowid").bind(JSON.stringify(l.map(g => g.id))).all()).results;
    const inv = l.some(g => g.statut === "ouvert") ? await gwInvitations(env) : null;
    for (const x of tous) x.invitations = inv ? inv.n[x.membre] || 0 : null;
    return json(l.map(g => Object.assign(g, { participants: tous.filter(x => x.gw_id === g.id) })));
  }
  const g = r[1] ? await env.DB.prepare("SELECT * FROM gw WHERE id = ? AND statut != 'retire'").bind(Number(r[1])).first() : null;
  if (r[1] && !g) return json({ erreur: "Ce giveaway n'existe plus." }, 404);
  if (g && m === "DELETE") { // la ligne reste : un gagnant pas encore connecté garde ses jours
    await discord(env, "DELETE", "/channels/" + g.channel_id + "/messages/" + g.message_id, undefined, "Giveaway retiré");
    await env.DB.prepare("UPDATE gw SET statut = 'retire' WHERE id = ?").bind(g.id).run();
    await noter(env, "Giveaway retiré : " + g.titre);
    return json({ ok: true });
  }
  if (g && g.statut !== "ouvert") return json({ erreur: "Ce giveaway est déjà terminé." }, 409);
  if (r[2] && m === "POST") {
    const err = await gwTirer(env, g);
    if (!err) await noter(env, "Giveaway tiré au sort : " + g.titre);
    return err ? json({ erreur: err }, 400) : json({ ok: true });
  }
  if (m !== (g ? "PUT" : "POST")) return json({ erreur: "Introuvable." }, 404);
  const d = gwLire(await request.json().catch(() => ({}))), n = d.g;
  if (d.erreur) return json({ erreur: d.erreur }, 400);
  if (g) {
    const e = await gwAfficher(env, Object.assign(g, n));
    if (!e.ok) return json({ erreur: "Discord a refusé la modification (" + e.code + ")." }, 400);
    await env.DB.prepare("UPDATE gw SET titre = ?, texte = ?, jours = ?, gagnants = ?, invitations = ?, fin = ? WHERE id = ?").bind(n.titre, n.texte, n.jours, n.gagnants, n.invitations, n.fin, g.id).run();
    await noter(env, "Giveaway modifié : " + n.titre);
    return json({ ok: true, id: g.id });
  }
  const sid = await salonId(env, "gw");
  if (!sid) return json({ erreur: "Salon #gw introuvable sur le Discord." }, 400);
  const { id } = await env.DB.prepare("INSERT INTO gw (titre, texte, jours, gagnants, invitations, fin, cree) VALUES (?, ?, ?, ?, ?, ?, ?) RETURNING id").bind(n.titre, n.texte, n.jours, n.gagnants, n.invitations, n.fin, Date.now()).first();
  const e = await discord(env, "POST", "/channels/" + sid + "/messages", { ...gwCorps(Object.assign(n, { id, statut: "ouvert" }), 0), content: "<@&" + VX_ROLE_CLIENT + ">", allowed_mentions: { roles: [VX_ROLE_CLIENT] } });
  if (!e.ok) {
    await env.DB.prepare("DELETE FROM gw WHERE id = ?").bind(id).run();
    if (e.code === 404) await env.DB.prepare("DELETE FROM config WHERE cle = 'salon_gw'").run();
    return json({ erreur: "Discord a refusé (" + e.code + ")." }, 400);
  }
  await env.DB.prepare("UPDATE gw SET message_id = ?, channel_id = ? WHERE id = ?").bind(e.data.id, sid, id).run();
  await noter(env, "Giveaway publié : " + n.titre);
  return json({ ok: true, id });
}

// ---------- Invitations : classement tenu à jour, Premium à gagner, /moncompte ----------
const INV_PALIERS = [[3, 0.5], [10, 3]]; // [amis invités, jours de Premium]
const invJours = n => [n >= 1 && gwNombre(Math.floor(n), "jour"), n % 1 && n % 1 * 24 + " h"].filter(Boolean).join(" et ");

function invCorps(top) {
  return {
    allowed_mentions: { parse: [] },
    embeds: [{
      color: 0xFFC857, title: "🏆 Classement des invitations", footer: { text: "Se met à jour tout seul" },
      description: top.map(([id, n], i) => (["🥇", "🥈", "🥉"][i] || "**" + (i + 1) + ".**") + " <@" + id + "> · **" + gwNombre(n, "ami") + "**").join("\n") || "Personne pour l'instant. La première place est à prendre !",
      fields: [
        { name: "À gagner", value: INV_PALIERS.map(([n, j]) => "**" + n + " amis** : " + invJours(j) + " de Premium").join("\n") },
        { name: "Comment faire", value: "Clic droit sur le serveur, puis **Inviter**, et envoie ton lien. Un ami compte s'il est encore là et si son compte Discord a plus de 7 jours." },
      ],
    }],
    components: [{ type: 1, components: [{ type: 2, style: 1, custom_id: "moncompte", emoji: { name: "📨" }, label: "Mes invitations" }] }],
  };
}

// Toutes les 10 minutes : donne les paliers atteints, puis corrige le message du classement s'il a changé
async function invPasser(env, maintenant) {
  if (Math.floor(maintenant / 60000) % 10 || await coupe(env, "invitations")) return;
  await vxTables(env);
  const inv = await gwInvitations(env);
  if (!inv || !inv.membres) return;
  const chef = id => id === VX_CEO || id === env.PROPRIO, roles = id => inv.membres[id];
  const classes = Object.entries(inv.n).filter(([id]) => roles(id) && !chef(id) && !vxEquipe(roles(id))).sort((a, b) => b[1] - a[1] || (a[0] < b[0] ? -1 : 1));
  // Un palier est un giveaway caché (numéro négatif, statut 'retire') que chacun gagne une seule fois : gwDonner donne ses jours tout de suite, ou à la première connexion
  await env.DB.batch(INV_PALIERS.map(([n, j]) => env.DB.prepare("INSERT INTO gw (id, titre, jours, statut) VALUES (?, ?, ?, 'retire') ON CONFLICT (id) DO UPDATE SET jours = excluded.jours").bind(-n, n + " amis invités", j)));
  let reste = 5; // au plus 5 récompenses par passage : le nombre d'appels d'un passage est limité
  for (const [id, n] of classes) for (const [amis, j] of INV_PALIERS) {
    if (n < amis || reste < 1 || gwDejaPremium(roles(id))) continue; // déjà Premium : il le gagnera s'il ne l'est plus
    if (!(await env.DB.prepare("INSERT OR IGNORE INTO gw_participants (gw_id, membre, nom, date, gagne) VALUES (?, ?, '', ?, 1) RETURNING membre").bind(-amis, id, maintenant).first())) continue;
    reste--;
    const actif = await gwDonner(env, id), mp = await discord(env, "POST", "/users/@me/channels", { recipient_id: id });
    if (mp.ok) await discord(env, "POST", "/channels/" + mp.data.id + "/messages", { content: "🎁 Tu as invité **" + amis + " amis** sur le Discord Visxeur : **" + invJours(j) + " de Premium** pour toi, merci !\n" +
      (actif ? "C'est déjà actif dans VX Optic et Visxeur Audio." : "Connecte ton Discord sur <" + env.URL_BOT + "/visxeur> pour l'activer. Ça démarre à ce moment-là.") });
  }
  const corps = invCorps(classes.slice(0, 10)), vu = JSON.parse((await lire(env, "classement")) || "{}"), texteCorps = JSON.stringify(corps);
  if (vu.corps === texteCorps) return;
  const salon = await salonId(env, "invitations");
  if (!salon) return;
  let r = vu.message ? await discord(env, "PATCH", "/channels/" + salon + "/messages/" + vu.message, corps) : { code: 404 };
  if (r.code === 404) r = await discord(env, "POST", "/channels/" + salon + "/messages", corps);
  if (r.ok) await ecrire(env, "classement", JSON.stringify({ message: r.data.id, corps: texteCorps }));
}

// /moncompte et le bouton « Mes invitations » : réponse visible seulement par la personne
async function moncompte(env, it) {
  await vxTables(env);
  const u = it.member.user, roles = it.member.roles || [];
  const [c, inv, attente] = [await env.DB.prepare("SELECT * FROM vx_comptes WHERE discord_id = ?").bind(u.id).first(), await gwInvitations(env),
    await env.DB.prepare("SELECT COALESCE(SUM(g.jours), 0) AS j FROM gw_participants p JOIN gw g ON g.id = p.gw_id WHERE p.membre = ? AND p.gagne = 1 AND p.donne = 0").bind(u.id).first()];
  const moi = c && await vxMoi(env, c);
  const rang = moi ? moi.rang : vxEstCeo(env, { discord_id: u.id }) ? "ceo" : vxDesRoles(roles).rang;
  const [, , , , nom, couleur] = vxGrade(rang);
  const n = inv ? inv.n[u.id] || 0 : null, suivant = INV_PALIERS.find(([a]) => a > n), fin = moi && moi.essai_fin && Math.floor(moi.essai_fin / 1000);
  const champs = [{ name: "Grade", value: nom + (fin && rang === "premium" ? " offert, jusqu'au <t:" + fin + ":f> (<t:" + fin + ":R>)" : "") }];
  champs.push({ name: "Invitations", value: n === null ? "Discord ne les donne pas pour l'instant. Réessaie dans une minute." : "**" + gwNombre(n, "ami") + "**" + (suivant ? ". Encore " + (suivant[0] - n) + " pour gagner " + invJours(suivant[1]) + " de Premium." : ". Tu as tout débloqué, merci !") });
  if (attente.j) champs.push({ name: "En attente", value: "**" + invJours(attente.j) + " de Premium** à activer : relie ton compte ci-dessous." });
  champs.push({ name: "Tes applis", value: "VX Optic et Visxeur Audio : " + env.URL_BOT + "/visxeur/telecharger" });
  champs.push({ name: "Compte Visxeur", value: c ? "Relié à ton Discord ✅" : "Pas encore relié. Connecte-toi avec Discord pour retrouver ton grade dans les applis." });
  await discord(env, "PATCH", "/webhooks/" + it.application_id + "/" + it.token + "/messages/@original", { allowed_mentions: { parse: [] },
    embeds: [{ color: couleur, title: texte(u.global_name || u.username, 60), fields: champs }],
    components: [{ type: 1, components: [{ type: 2, style: 5, url: env.URL_BOT + "/visxeur", label: c ? "Ouvrir mon compte" : "Relier mon compte" }] }] });
}

// ---------- #content-média : chaque nouveau TikTok, avec son image ----------
const TIKTOK = "vssstick";
const tiktokDate = id => Number(BigInt(id) >> 32n) * 1000; // la date de sortie est dans le numéro de la vidéo

// Vérifie la vidéo auprès de TikTok (oEmbed, officiel) puis la publie. Renvoie null si c'est fait, sinon le code d'erreur
async function tiktokPublier(env, id) {
  const lien = "https://www.tiktok.com/@" + TIKTOK + "/video/" + id;
  const o = await fetch("https://www.tiktok.com/oembed?url=" + encodeURIComponent(lien), { signal: AbortSignal.timeout(8000) }).catch(() => ({ status: 503 })), v = o.ok ? await o.json().catch(() => null) : null;
  if (!v || !new RegExp("/@" + TIKTOK + "/?$", "i").test(v.author_url || "")) return o.ok ? 404 : o.status;
  const salon = await salonId(env, "content-média");
  if (!salon) return 500;
  // L'image est jointe au message : l'adresse que donne TikTok expire
  const image = /^https:/.test(v.thumbnail_url || "") ? await fetch(v.thumbnail_url, { signal: AbortSignal.timeout(8000) }).then(r => r.ok ? r.blob() : null).catch(() => null) : null;
  const corps = { allowed_mentions: { parse: [] },
    embeds: [{ color: 0xFF8A3D, author: { name: "@" + TIKTOK + " sur TikTok", url: "https://www.tiktok.com/@" + TIKTOK }, title: texte(v.title, 250) || "Nouveau TikTok", url: lien, timestamp: new Date(tiktokDate(id)).toISOString(), image: image ? { url: "attachment://tiktok.jpg" } : undefined }],
    components: [{ type: 1, components: [{ type: 2, style: 5, url: lien, emoji: { name: "🎬" }, label: "Voir sur TikTok" }] }] };
  const f = new FormData();
  f.append("payload_json", JSON.stringify(corps));
  if (image) f.append("files[0]", image, "tiktok.jpg");
  const r = await fetch(API + "/channels/" + salon + "/messages", { method: "POST", headers: { Authorization: "Bot " + env.BOT_TOKEN, "User-Agent": "DiscordBot (https://visstick, 1.0)" }, body: f });
  if (r.status === 404) await ecrire(env, "salon_content-média", ""); // salon supprimé : cherché de nouveau
  if (!r.ok) return 500;
  const dernier = await lire(env, "tiktok_dernier");
  if (!dernier || BigInt(id) > BigInt(dernier)) await ecrire(env, "tiktok_dernier", id);
  return null;
}

// Toutes les 5 minutes.
// shortcut: la page d'intégration publique du profil (celle des blogs), que TikTok peut changer ou refuser ; sinon l'API officielle, qui demande une appli validée par TikTok
async function tiktokPasser(env, maintenant) {
  if (Math.floor(maintenant / 60000) % 5 || await coupe(env, "tiktok")) return;
  const p = await fetch("https://www.tiktok.com/embed/@" + TIKTOK, { signal: AbortSignal.timeout(8000) }).catch(() => ({ status: 503 })), page = p.ok ? await p.text() : "";
  const vus = [...new Set([...page.matchAll(/(?:"id":\s*"|\/video\/)(7\d{18})\b/g)].map(m => m[1]))].filter(id => tiktokDate(id) < maintenant + 3600000).sort();
  const etat = JSON.stringify({ etat: vus.length ? "ok" : p.ok ? "liste vide" : "erreur " + p.status, derniere: vus.length ? tiktokDate(vus.at(-1)) : 0 });
  if (etat !== await lire(env, "tiktok_etat")) await ecrire(env, "tiktok_etat", etat);
  const dernier = await lire(env, "tiktok_dernier");
  if (!dernier) return ecrire(env, "tiktok_dernier", vus.at(-1) || String(BigInt(Math.floor(maintenant / 1000)) << 32n)); // seulement ce qui sort à partir de maintenant
  for (const id of vus.filter(x => BigInt(x) > BigInt(dernier)).slice(0, 3)) {
    const err = await tiktokPublier(env, id);
    if (err === 400 || err === 404) await ecrire(env, "tiktok_dernier", id); // un numéro qui n'est pas une vidéo du compte (un son, par exemple)
    else if (err) return; // TikTok ou Discord indisponible : nouvel essai dans 5 minutes
  }
}

async function tiktokPanel(env, request) {
  if (request.method === "GET") return json(Object.assign({ compte: TIKTOK }, JSON.parse((await lire(env, "tiktok_etat")) || "{}")));
  let lien = texte((await request.json().catch(() => ({}))).lien, 300);
  // Le lien court du bouton « Partager » : on lit où il mène
  if (/^https:\/\/(vm|vt)\.tiktok\.com\/\w+\/?$/.test(lien) || /^https:\/\/www\.tiktok\.com\/t\/\w+\/?$/.test(lien)) lien = (await fetch(lien, { redirect: "manual" }).catch(() => null))?.headers.get("Location") || "";
  const m = lien.match(/^https:\/\/(?:www\.|m\.)?tiktok\.com\/@[\w.]+\/(?:video|photo)\/(\d{19})/);
  if (!m) return json({ erreur: "Colle le lien d'une vidéo TikTok." }, 400);
  const err = await tiktokPublier(env, m[1]);
  if (err) return json({ erreur: err === 500 ? "Discord a refusé le message." : err < 500 ? "TikTok ne trouve pas cette vidéo sur @" + TIKTOK + "." : "TikTok ne répond pas, réessaie plus tard." }, 400);
  await noter(env, "TikTok envoyé dans #content-média");
  return json({ ok: true });
}

// ---------- Salons de logs, réservés au staff (le reste va dans #logs) ----------
const LOG_TICKETS = "1585340442734624979", LOG_INVITATIONS = "1585340444290715888", LOG_COMPTES = "1585340445540749472", LOG_SANCTIONS = "1585340446610039014";

async function posterFichiers(env, salon, corps, fichiers) {
  const f = new FormData();
  f.append("payload_json", JSON.stringify(Object.assign({ attachments: fichiers.map(([filename], id) => ({ id, filename })) }, corps)));
  for (const [i, [nom, blob]] of fichiers.entries()) f.append("files[" + i + "]", blob, nom);
  const r = await fetch(API + "/channels/" + salon + "/messages", { method: "POST", headers: { Authorization: "Bot " + env.BOT_TOKEN, "User-Agent": "DiscordBot (https://visstick, 1.0)" }, body: f });
  const data = await r.json().catch(() => null);
  if (!r.ok) throw new Error("Discord a refusé (" + r.status + ") " + JSON.stringify(data).slice(0, 200));
  return data;
}

// Les sanctions faites à la main dans Discord, lues dans son journal. Celles du bot et du panel sont notées au moment où elles sont faites.
async function sanctions(env) {
  const vu = await lire(env, "audit_vu"), noms = { 20: "👢 **Expulsion**", 22: "🔨 **Ban**", 23: "♻️ **Déban**" };
  const r = await discord(env, "GET", "/guilds/" + env.GUILD_ID + "/audit-logs?limit=100" + (vu ? "&after=" + vu : ""));
  if (!r.ok) throw new Error("journal Discord illisible (" + r.code + ")");
  const l = r.data.audit_log_entries.sort((a, b) => (BigInt(a.id) < BigInt(b.id) ? -1 : 1)), lignes = [];
  if (!l.length) return;
  await ecrire(env, "audit_vu", l.at(-1).id);
  if (!vu) return; // premier passage : seulement ce qui arrive à partir de maintenant
  for (const e of l) {
    const muet = e.action_type === 24 && (e.changes || []).find(c => c.key === "communication_disabled_until"), fin = muet && Date.parse(muet.new_value || "");
    const quoi = e.action_type === 145 ? "🔇 **Mute automatique** (" + ((e.options || {}).auto_moderation_rule_name || "AutoMod") + ")" : muet ? (fin > Date.now() ? "🔇 **Mute** jusqu'au <t:" + Math.floor(fin / 1000) + ":f>" : "🔊 **Démute**") : noms[e.action_type];
    const id = e.target_id || e.user_id;
    if (quoi && e.user_id !== env.BOT_ID) lignes.push(quoi + " : <@" + id + "> (`" + id + "`)" + (e.action_type === 145 ? "" : " par <@" + e.user_id + ">") + (e.reason && e.action_type !== 145 ? "\nRaison : " + e.reason : ""));
  }
  for (let i = 0; i < lignes.length; i += 6) await log(env, lignes.slice(i, i + 6).join("\n\n"), undefined, LOG_SANCTIONS); // une raison peut faire 512 caractères
}

// ---------- Boutons du bot : tickets, patch-notes ----------
const VX_SALON_SUPPORT = "1578930924823777320";
const editer = (env, it, content, components = []) => discord(env, "PATCH", "/webhooks/" + it.application_id + "/" + it.token + "/messages/@original", { content, components, allowed_mentions: { parse: [] } });

// Renvoie la réponse à donner tout de suite à Discord, ou null si le bouton n'est pas d'ici
// ---------- Commandes du bot : /premium, /avertir, /sanctions, /invitations, /clip, /review ----------
const estIdDiscord = s => /^\d{17,20}$/.test(String(s || ""));

// /invitations [membre] : nombre d'invitations et rang (tout le monde)
async function vxInvitationsCmd(env, it, o) {
  const inv = await gwInvitations(env);
  if (!inv) return repondre(env, it, "⚠️ Discord ne donne pas les invitations pour l'instant. Réessaie dans une minute.", false);
  const id = estIdDiscord(o.membre) ? o.membre : it.member.user.id;
  const n = inv.n[id] || 0, tous = Object.values(inv.n).filter(x => x > 0);
  const rang = tous.filter(x => x > n).length + 1, suivant = INV_PALIERS.find(([a]) => a > n);
  return repondre(env, it, "📨 <@" + id + "> : **" + gwNombre(n, "invitation") + "**" + (n ? " — " + rang + (rang === 1 ? "ᵉʳ" : "ᵉ") + " sur " + tous.length : "") + ".\n" +
    (suivant ? "Encore **" + (suivant[0] - n) + "** pour gagner " + invJours(suivant[1]) + " de Premium." : n ? "Tout débloqué, merci !" : "Invite des amis avec ton lien pour gagner du Premium."));
}

// /premium @membre <jours> : le Staff offre du Premium (compte relié à Discord)
async function vxPremiumCmd(env, it, o) {
  const id = o.membre, jours = Math.round(Number(o.jours));
  if (!estIdDiscord(id)) return repondre(env, it, "⚠️ Choisis un membre.", false);
  if (!(jours >= 1 && jours <= 365)) return repondre(env, it, "⚠️ Entre 1 et 365 jours.", false);
  const c = await env.DB.prepare("UPDATE vx_comptes SET essai_fin = MAX(COALESCE(essai_fin, 0), ?) + ? WHERE discord_id = ? RETURNING essai_fin").bind(Date.now(), jours * 86400000, id).first();
  if (!c) return repondre(env, it, "⚠️ <@" + id + "> n'a pas encore relié son Discord. Dis-lui de se connecter sur " + env.URL_BOT + "/visxeur, puis réessaie.", false);
  await log(env, "✨ **Premium** : " + gwNombre(jours, "jour") + " à <@" + id + "> par <@" + it.member.user.id + ">", 0x5EE6A8);
  return repondre(env, it, "✅ **" + gwNombre(jours, "jour") + " de Premium** pour <@" + id + "> (jusqu'au <t:" + Math.floor(c.essai_fin / 1000) + ":D>). Actif dans VX Optic et Visxeur Audio.");
}

// /avertir @membre <raison> : le Staff note un avertissement (dans les logs sanctions)
async function vxAvertirCmd(env, it, o) {
  const id = o.membre, raison = texte(o.raison, 400);
  if (!estIdDiscord(id)) return repondre(env, it, "⚠️ Choisis un membre.", false);
  if (!raison) return repondre(env, it, "⚠️ Donne une raison.", false);
  await env.DB.prepare("INSERT INTO vx_avertissements (membre, par, raison, date) VALUES (?, ?, ?, ?)").bind(id, it.member.user.id, raison, Date.now()).run();
  const n = (await env.DB.prepare("SELECT COUNT(*) AS n FROM vx_avertissements WHERE membre = ?").bind(id).first()).n;
  await log(env, "⚠️ **Avertissement** n°" + n + " : <@" + id + "> (`" + id + "`) par <@" + it.member.user.id + ">\nRaison : " + raison, 0xFFC857, LOG_SANCTIONS);
  const dm = await discord(env, "POST", "/users/@me/channels", { recipient_id: id }).catch(() => null);
  if (dm && dm.ok) await discord(env, "POST", "/channels/" + dm.data.id + "/messages", { content: "⚠️ Tu as reçu un **avertissement** sur le Discord Visxeur :\n> " + raison }).catch(() => {});
  return repondre(env, it, "✅ <@" + id + "> averti (n°" + n + "). Noté dans les logs.");
}

// /sanctions @membre : liste des avertissements (Staff)
async function vxSanctionsCmd(env, it, o) {
  const id = o.membre;
  if (!estIdDiscord(id)) return repondre(env, it, "⚠️ Choisis un membre.", false);
  const l = (await env.DB.prepare("SELECT raison, par, date FROM vx_avertissements WHERE membre = ? ORDER BY date DESC, id DESC LIMIT 15").bind(id).all()).results;
  if (!l.length) return repondre(env, it, "✅ <@" + id + "> n'a aucun avertissement.");
  return repondre(env, it, "📋 **" + gwNombre(l.length, "avertissement") + "** pour <@" + id + "> :\n" +
    l.map((x, i) => "**" + (i + 1) + ".** <t:" + Math.floor(x.date / 1000) + ":d> — " + texte(x.raison, 200) + " _(par <@" + x.par + ">)_").join("\n"));
}

// /clip <lien> : partage un clip dans #clips (tout compte relié), court délai anti-spam
async function vxClipCmd(env, it, o) {
  const lien = texte(o.lien, 300), u = it.member.user, now = Date.now();
  if (!/^https:\/\/\S+$/i.test(lien)) return repondre(env, it, "⚠️ Donne un lien qui commence par https://", false);
  if (!(await env.DB.prepare("SELECT 1 AS x FROM vx_comptes WHERE discord_id = ?").bind(u.id).first())) return repondre(env, it, "⚠️ Relie d'abord ton compte sur " + env.URL_BOT + "/visxeur.", false);
  (MEMOIRE.clip ||= {});
  if (now - (MEMOIRE.clip[u.id] || 0) < 30000) return repondre(env, it, "⏳ Attends un peu avant de repartager un clip.", false);
  const salon = await salonId(env, "clips");
  if (!salon) return repondre(env, it, "⚠️ Le salon des clips est introuvable.", false);
  const r = await discord(env, "POST", "/channels/" + salon + "/messages", { content: "🎬 **" + texte(u.global_name || u.username, 60) + "** a partagé un clip :\n" + lien, allowed_mentions: { parse: [] } });
  if (!r.ok) return repondre(env, it, "⚠️ Envoi impossible (" + r.code + ").", false);
  MEMOIRE.clip[u.id] = now;
  return repondre(env, it, "✅ Ton clip est dans <#" + salon + "> !");
}

// /review <note> <avis> : l'avis d'un acheteur dans #avis-clients, où personne n'écrit. Un seul par personne : le refaire remplace l'ancien
const VX_ROLE_ACHETEUR = "1578937198676541520", VX_SALON_REVIEW = "1578930917093806191";
async function vxReviewCmd(env, it, o) {
  const id = it.member.user.id, note = Number(o.note), mot = texte(o.avis, 1000), cle = "review:" + id, lieu = "/channels/" + VX_SALON_REVIEW + "/messages";
  if (!(it.member.roles || []).includes(VX_ROLE_ACHETEUR) && !(await estFondateur(env, it))) return repondre(env, it, "⛔ Réservé aux acheteurs de Visstick Bot.", false);
  if (!Number.isInteger(note) || note < 1 || note > 5 || !mot) return repondre(env, it, "⚠️ Donne une note de 1 à 5 et ton avis.", false);
  const deja = await lire(env, cle), corps = avisCorps(note, mot, "<@" + id + ">", "Visstick Bot");
  let r = deja && await discord(env, "PATCH", lieu + "/" + deja, corps);
  if (!r || r.code === 404) r = await discord(env, "POST", lieu, corps); // jamais donné, ou effacé depuis
  if (!r.ok) return repondre(env, it, "⚠️ Envoi impossible (" + r.code + "). Réessaie dans une minute.", false);
  await ecrire(env, cle, r.data.id);
  return repondre(env, it, "✅ Merci ! Ton avis est dans <#" + VX_SALON_REVIEW + ">. Refais /review pour le changer.");
}

function botClic(env, it, ctx) {
  const id = String(((it.type === 3 || it.type === 5) && it.data && it.data.custom_id) || ""), m = it.member; // 5 : formulaire envoyé
  const faire = (p, type) => {
    ctx.waitUntil(p.catch(err => repondre(env, it, "⚠️ Erreur : " + String(err && err.message || err).slice(0, 300), false)));
    return Response.json(type === 6 ? { type } : { type: 5, data: { flags: 64 } }); // 6 : le message cliqué est modifié ; 5 : réponse privée
  };
  const pn = id.match(/^pn(_date|_non)?:(.+)$/);
  if (pn && (it.user || m.user).id === env.PROPRIO) return pn[1] === "_date" && it.type === 3 ? Response.json(pnFormulaire(pn[2])) : faire(pnClic(env, it, pn[1], pn[2]), 6);
  if (!m) return null; // le reste ne se clique que sur le serveur
  if (id === "ticket") return Response.json({ type: 4, data: { flags: 64, content: "Ton ticket parle de quoi ?", components: [{ type: 1, components: [{ type: 3, custom_id: "ticket_sujet", placeholder: "Choisis le sujet",
    options: Object.entries(TICKET_SUJETS).map(([value, [emoji, label, description]]) => ({ value, label, description, emoji: { name: emoji } })) }] }] } });
  if (id === "ticket_sujet") return faire(ticketOuvrir(env, it, it.data.values[0]), 6);
  if (/^ticket_fermer:\d+$/.test(id)) return faire(ticketFermer(env, it, Number(id.slice(14))));
  return null;
}

// Un ticket est un fil privé de #support : seuls la personne et le staff le voient. Fermé, sa copie part dans #logs-tickets et le fil est supprimé.
const TICKET_SUJETS = {
  optic: ["🖥️", "VX Optic", "Filtre, clips, réticule, performance"], audio: ["🎙️", "Visxeur Audio", "Micro, voix, soundboard"],
  premium: ["👑", "Premium", "Obtenir un grade, ou grade non reconnu"], bot: ["🤖", "Bot sur mesure", "Un bot pour ton serveur, une démo, un devis"],
};
const TICKETS_PAR_JOUR = 5;

async function ticketOuvrir(env, it, sujet) {
  if (!Object.hasOwn(TICKET_SUJETS, sujet)) return editer(env, it, "Ce sujet n'existe pas.");
  if (await coupe(env, "tickets")) return editer(env, it, "Les tickets sont fermés pour le moment. Réessaie plus tard.");
  await vxTables(env);
  const u = it.member.user, [emoji, nom] = TICKET_SUJETS[sujet], maintenant = Date.now();
  const deja = await env.DB.prepare("SELECT * FROM tickets WHERE membre = ? AND statut = 'ouvert'").bind(u.id).first();
  if (deja) {
    if (deja.salon ? (await discord(env, "GET", "/channels/" + deja.salon)).code !== 404 : maintenant - deja.cree < 60000) return editer(env, it, "Tu as déjà un ticket ouvert" + (deja.salon ? " : <#" + deja.salon + ">" : ", il arrive."));
    await env.DB.prepare("UPDATE tickets SET statut = 'ferme' WHERE id = ?").bind(deja.id).run(); // fil supprimé à la main, ou jamais créé
  }
  // Une seule requête : la place est prise avant de créer le fil, deux clics en même temps n'ouvrent qu'un ticket
  const t = await env.DB.prepare("INSERT INTO tickets (membre, sujet, cree) SELECT ?, ?, ? WHERE NOT EXISTS (SELECT 1 FROM tickets WHERE membre = ? AND statut = 'ouvert') AND (SELECT COUNT(*) FROM tickets WHERE membre = ? AND cree > ?) < ? RETURNING id")
    .bind(u.id, sujet, maintenant, u.id, u.id, maintenant - 86400000, TICKETS_PAR_JOUR).first();
  if (!t) return editer(env, it, "Un seul ticket à la fois, et " + TICKETS_PAR_JOUR + " par jour.");
  const f = await discord(env, "POST", "/channels/" + VX_SALON_SUPPORT + "/threads", { name: emoji + " " + nom + " · " + texte(u.global_name || u.username, 60), type: 12, invitable: false, auto_archive_duration: 10080 }, "Ticket " + t.id);
  // Citer quelqu'un dans un fil privé l'y fait entrer : la personne et le staff sont prévenus par ce premier message
  const m = f.ok ? await discord(env, "POST", "/channels/" + f.data.id + "/messages", { content: "<@" + u.id + "> <@&" + VX_ROLE_STAFF + "> <@&" + VX_ROLE_COCREATOR + "> <@&" + VX_ROLE_CREATOR + ">", allowed_mentions: { users: [u.id], roles: [VX_ROLE_STAFF, VX_ROLE_COCREATOR, VX_ROLE_CREATOR] },
    embeds: [{ color: BLEU, title: emoji + " " + nom, description: "Explique ce qu'il te faut, avec une capture d'écran si tu peux. Le Staff te répond ici.\n\nSeuls toi et le Staff voyez ce fil. À la fermeture, il est supprimé et le Staff garde une copie de la conversation.", footer: { text: "Ticket " + t.id } }],
    components: [{ type: 1, components: [{ type: 2, style: 2, custom_id: "ticket_fermer:" + t.id, emoji: { name: "🔒" }, label: "Fermer le ticket" }] }] }) : f;
  if (!m.ok) {
    if (f.ok) await discord(env, "DELETE", "/channels/" + f.data.id, undefined, "Ticket impossible à ouvrir");
    await env.DB.prepare("DELETE FROM tickets WHERE id = ?").bind(t.id).run();
    return editer(env, it, "⚠️ Discord refuse d'ouvrir le ticket (" + m.code + "). Réessaie dans une minute.");
  }
  await env.DB.prepare("UPDATE tickets SET salon = ? WHERE id = ?").bind(f.data.id, t.id).run();
  await editer(env, it, "✅ Ton ticket est ouvert : <#" + f.data.id + ">");
}

async function ticketFermer(env, it, id) {
  await vxTables(env);
  const t = await env.DB.prepare("SELECT * FROM tickets WHERE id = ?").bind(id).first(), u = it.member.user;
  if (!t || t.statut !== "ouvert") return repondre(env, it, "Ce ticket est déjà fermé.", false);
  if (u.id !== t.membre && !vxEquipe(it.member.roles || []) && !(await estFondateur(env, it))) return repondre(env, it, "Seuls la personne du ticket et le Staff peuvent le fermer.", false);
  const err = await ticketClore(env, t, u.id, () => repondre(env, it, "🔒 Je garde une copie de la conversation, puis ce fil disparaît.", true));
  if (err) await repondre(env, it, "⚠️ Ticket pas fermé : " + err + ". Réessaie.", false);
}
// Renvoie un message d'erreur, ou null si le ticket est fermé
async function ticketClore(env, t, par, prevenir) {
  if (!(await env.DB.prepare("UPDATE tickets SET statut = 'ferme' WHERE id = ? AND statut = 'ouvert' RETURNING id").bind(t.id).first())) return "il est déjà fermé";
  if (prevenir) await prevenir();
  const err = await ticketRanger(env, t, par).then(() => null, e => e.message);
  if (err) await env.DB.prepare("UPDATE tickets SET statut = 'ouvert' WHERE id = ?").bind(t.id).run();
  return err;
}

// Le fil n'est supprimé qu'une fois sa copie arrivée dans #logs-tickets : le texte dans un fichier, et les images jointes
// shortcut: les 3000 derniers messages et 9 fichiers pour 9 Mo en tout (limite d'un envoi Discord) ; le nombre de fichiers perdus est écrit
async function ticketRanger(env, t, par) {
  let l = [], avant = "";
  for (let page = 0; page < 30; page++) {
    const r = await discord(env, "GET", "/channels/" + t.salon + "/messages?limit=100" + avant);
    if (!r.ok) throw new Error("conversation illisible (" + r.code + ")");
    l = l.concat(r.data);
    if (r.data.length < 100) break;
    avant = "&before=" + r.data.at(-1).id;
  }
  l = l.reverse().filter(m => !m.author.bot && (m.content || (m.attachments || []).length));
  const nom = u => u.global_name || u.username, fichiers = [];
  let octets = 0, perdus = 0;
  const lignes = l.map(m => "[" + new Date(m.timestamp).toLocaleString("fr-FR", { timeZone: "Europe/Paris" }) + "] " + nom(m.author) + " : " +
    [m.content.replace(/<@!?(\d+)>/g, (x, id) => { const u = (m.mentions || []).find(y => y.id === id); return u ? "@" + nom(u) : x; })].concat((m.attachments || []).map(a => "[fichier : " + a.filename + "]")).filter(Boolean).join(" "));
  if (lignes.length) fichiers.push(["ticket-" + t.id + ".txt", new Blob([lignes.join("\n")], { type: "text/plain; charset=utf-8" })]);
  for (const a of l.flatMap(m => m.attachments || [])) {
    const r = fichiers.length < 10 && octets + a.size <= 9e6 ? await fetch(a.url, { signal: AbortSignal.timeout(8000) }).catch(() => null) : null;
    if (r && r.ok) { fichiers.push([fichiers.length + "-" + a.filename, await r.blob()]); octets += a.size; } else perdus++;
  }
  const s = x => "<t:" + Math.floor(x / 1000) + ":f>";
  await posterFichiers(env, LOG_TICKETS, { allowed_mentions: { parse: [] }, embeds: [{ color: BLEU, title: "🎫 Ticket " + t.id + " · " + TICKET_SUJETS[t.sujet][1], description: "De <@" + t.membre + ">, fermé par <@" + par + ">.",
    fields: [{ name: "Ouvert", value: s(t.cree), inline: true }, { name: "Fermé", value: s(Date.now()), inline: true }, { name: "Messages", value: String(l.length) + (perdus ? "\n" + gwNombre(perdus, "fichier") + " trop lourd" + (perdus > 1 ? "s" : "") + " ou illisible" + (perdus > 1 ? "s" : "") + ", pas gardé" + (perdus > 1 ? "s" : "") : ""), inline: true }] }] }, fichiers);
  const r = await discord(env, "DELETE", "/channels/" + t.salon, undefined, "Ticket " + t.id + " fermé");
  if (!r.ok && r.code !== 404) throw new Error("la copie est gardée, mais Discord refuse de supprimer le fil (" + r.code + ")");
}

// Merci à chaque boost, avec ce que Booster débloque. Appelée avec la liste des membres déjà lue pour le rôle d'arrivée : aucun appel de plus.
// shortcut: Discord ne donne que la date du premier boost de chacun, un deuxième boost de la même personne ne se voit pas
async function boosts(env, membres) {
  const dates = {};
  for (const m of membres) if (m.premium_since) dates[m.user.id] = m.premium_since;
  const vus = JSON.stringify(dates);
  if (MEMOIRE.boosts === vus) return;
  const avant = JSON.parse((await lire(env, "boosts")) || "null");
  await ecrire(env, "boosts", JSON.stringify(Object.assign({}, avant, dates))); // avant d'écrire à la personne : jamais deux fois merci
  MEMOIRE.boosts = vus;
  const salon = avant && !(await coupe(env, "boosts")) && await salonId(env, "discussion"); // premier passage : ceux qui boostent déjà sont seulement notés
  if (salon) for (const id in dates) if (avant[id] !== dates[id]) await discord(env, "POST", "/channels/" + salon + "/messages", { content: "<@" + id + ">", allowed_mentions: { users: [id] },
    embeds: [{ color: 0xB44CFF, title: "💜 Merci pour le boost !", description: "Tu passes **Booster**. Dans les applis, ça t'ouvre :\n\n**VX Optic**\n- Saturation et vibrance jusqu'à 62\n- Clips de 3 minutes\n- Thème Galaxie et curseur Étoile\n- Formes Carré et Losange pour le réticule\n\n**Visxeur Audio**\n- 5 sons dans la soundboard\n- Voix UHQ\n- Compresseur\n- Thème Galaxie" }],
    components: [{ type: 1, components: [{ type: 2, style: 5, url: env.URL_BOT + "/visxeur", label: "Activer mon grade" }] }] });
}

// Patch-notes : le texte est dans le dépôt. Dès que la version est téléchargeable, le bot l'envoie en privé au Creator, qui le publie d'un clic.
const PN_DOSSIER = "https://raw.githubusercontent.com/" + VX_DEPOT + "/claude/install-3-skills-ac5f0i/visxeur-discord/", PN_SALON = "1581029739085176944";

// Limites d'un message Discord : 4000 signes et 40 éléments, en-tête et fin compris
const PN_LOGOS = { "VX Optic": "logo-optic.png", "Visxeur Audio": "logo-audio.png" }, PN_SIGNES = 3500, PN_PARTIES = 14;
const pnAppli = t => (t.match(/^## (VX Optic|Visxeur Audio)\b/) || [])[1];

// Plusieurs patch-notes en un, le plus récent d'abord : une partie par appli, sous le titre de sa dernière version
function pnReunir(notes) {
  const parties = new Map();
  for (const n of notes) {
    let cle = n.id;
    for (let t of n.textes) {
      if (t.startsWith("## ")) {
        cle = pnAppli(t) || t.split("\n")[0];
        if (parties.has(cle)) t = t.split("\n").slice(1).join("\n").trim();
      }
      if (t) parties.set(cle, (parties.get(cle) || []).concat(t));
    }
  }
  return [...parties.values()].flat();
}

async function pnEnvoyer(env, salon, n, ping) {
  const dit = content => ({ type: 10, content }), trait = { type: 14, divider: true, spacing: 2 };
  const logos = n.textes.map((t, i) => PN_LOGOS[pnAppli(t)] || (!i && n.logo)), partie = (t, i) => logos[i] ? { type: 9, components: [dit(t)], accessory: { type: 11, media: { url: "attachment://" + logos[i] } } } : dit(t);
  const images = await Promise.all([...new Set(["patch-notes.jpg", ...logos.filter(Boolean)])].map(async nom => {
    const r = await fetch(PN_DOSSIER + "images/" + nom, { signal: AbortSignal.timeout(8000) });
    if (!r.ok) throw new Error(nom + " : " + r.status);
    return [nom, await r.blob()];
  }));
  return posterFichiers(env, salon, {
    flags: 32768, allowed_mentions: { roles: ping ? [VX_ROLE_CLIENT] : [] },
    components: (ping ? [dit("<@&" + VX_ROLE_CLIENT + ">")] : []).concat({ type: 17, accent_color: BLEU, components: [
      { type: 12, items: [{ media: { url: "attachment://patch-notes.jpg" } }] }, ...n.textes.flatMap((t, i) => [partie(t, i), trait]),
      dit("**Déjà installé ?** Clique sur **↻** en haut de l'appli.\n**Nouveau ?** C'est par ici : <#1581094400451285182>"),
    ] }),
  }, images);
}

// Chaque minute : ce qui est programmé. Toutes les 10 minutes : les nouvelles versions
async function pnPasser(env, maintenant) {
  for (const { id, publier_a } of (await env.DB.prepare("SELECT id, publier_a FROM patch_notes WHERE statut = 'brouillon' AND publier_a <= ?").bind(maintenant).all()).results) {
    const err = await pnPublier(env, id);
    if (err && err.refus && maintenant - publier_a < 15 * 60000) continue; // rien n'est parti : nouvel essai à la minute suivante
    if (err) await env.DB.prepare("UPDATE patch_notes SET publier_a = NULL WHERE id = ?").bind(id).run();
    await pnAfficher(env, id, err && err.message);
    if (err) await mpProprio(env, "⚠️ Le patch-notes programmé n'est pas parti : " + err.message);
  }
  if (Math.floor(maintenant / 60000) % 10 !== 5) return;
  await vxTables(env);
  const r = await fetch(PN_DOSSIER + "patch-notes.json", { signal: AbortSignal.timeout(8000) }), mp = await lire(env, "mp_proprio");
  if (!r.ok || !mp) throw new Error(mp ? "patch-notes.json : " + r.status : "pas de salon privé avec le Creator");
  for (const n of (await r.json()).reverse()) { // la plus ancienne d'abord : la suivante la reprend
    if (await env.DB.prepare("SELECT 1 AS x FROM patch_notes WHERE id = ?").bind(n.id).first()) continue;
    // GitHub redirige (302) vers le fichier s'il existe : la version est vraiment en ligne
    if ((await fetch("https://github.com/" + VX_DEPOT + "/releases/download/" + n.fichier, { method: "HEAD", redirect: "manual", signal: AbortSignal.timeout(8000) })).status !== 302) continue;
    // Ce qui n'est ni parti ni programmé rejoint cette version : un seul patch-notes à relire. Trop long pour un message, il garde le sien
    const avec = [];
    for (const a of (await env.DB.prepare("SELECT id, note FROM patch_notes WHERE statut = 'brouillon' AND publier_a IS NULL ORDER BY cree DESC").all()).results) {
      const ancien = { id: a.id, textes: JSON.parse(a.note).textes }, textes = pnReunir([n, ...avec, ancien]);
      if (textes.length <= PN_PARTIES && textes.join("").length <= PN_SIGNES) avec.push(ancien);
    }
    n.textes = pnReunir([n, ...avec]);
    await pnEnvoyer(env, mp, n, false);
    const b = await discord(env, "POST", "/channels/" + mp + "/messages", pnBoutons({ id: n.id }));
    if (!b.ok) throw new Error("bouton refusé (" + b.code + ")");
    await env.DB.batch([
      env.DB.prepare("INSERT INTO patch_notes (id, note, cree, mp) VALUES (?, ?, ?, ?)").bind(n.id, JSON.stringify(n), maintenant, b.data.id),
      ...avec.map(a => env.DB.prepare("UPDATE patch_notes SET statut = 'reuni' WHERE id = ? AND statut = 'brouillon'").bind(a.id)),
    ]);
    for (const a of avec) await pnAfficher(env, a.id);
    return; // un seul par passage
  }
}

// Le message privé sous le brouillon, selon où en est le patch-notes
function pnBoutons({ id, statut, publier_a }, err) {
  const bouton = (style, custom_id, label) => ({ type: 2, style, custom_id, label }), t = "<t:" + Math.floor(publier_a / 1000);
  const fini = { publie: "✅ Publié dans <#" + PN_SALON + ">, avec le ping Client.", reuni: "➕ Ajouté au patch-notes suivant, plus bas : un seul à publier.", ecarte: "🗑️ Écarté : il ne partira pas." }[statut];
  if (fini) return { content: fini, components: [] };
  return {
    content: (err ? "⚠️ " + texte(err, 300) + "\n" : "") + (publier_a ? "🗓️ Part tout seul le **" + t + ":F>** (" + t + ":R>) dans <#" + PN_SALON + ">, avec le ping Client."
      : "☝️ Voilà ce qui partira dans <#" + PN_SALON + ">, avec le ping Client. Rien n'est publié tant que tu n'as pas cliqué."),
    components: [{ type: 1, components: [bouton(3, "pn:" + id, publier_a ? "Publier maintenant" : "Publier"), bouton(1, "pn_date:" + id, publier_a ? "Changer la date" : "Programmer une publication")]
      .concat(publier_a ? bouton(2, "pn_non:" + id, "Annuler la programmation") : []) }],
  };
}
async function pnAfficher(env, id, err) {
  const p = await env.DB.prepare("SELECT * FROM patch_notes WHERE id = ?").bind(id).first(), mp = await lire(env, "mp_proprio");
  if (p && p.mp && mp) await discord(env, "PATCH", "/channels/" + mp + "/messages/" + p.mp, pnBoutons(p, err));
}

// Heure de Paris, l'été comme l'hiver
const parisIso = ms => new Date(ms).toLocaleDateString("sv-SE", { timeZone: "Europe/Paris" });
function parisMs(jour, heure, minute) {
  const t = Date.parse(jour + "T" + heure + ":" + minute + ":00Z"), ecart = ms => Date.parse(new Date(ms).toLocaleString("sv-SE", { timeZone: "Europe/Paris" }).replace(" ", "T") + "Z") - ms;
  return t - ecart(t - ecart(t));
}
function pnFormulaire(id) {
  const midi = Date.parse(parisIso(Date.now()) + "T12:00:00Z"), deux = n => String(n).padStart(2, "0"), suite = (n, f) => Array.from({ length: n }, (_, i) => f(i));
  const menu = (custom_id, label, placeholder, options) => ({ type: 18, label, component: { type: 3, custom_id, placeholder, options } });
  return { type: 9, data: { custom_id: "pn_date:" + id, title: "Programmer une publication", components: [
    menu("jour", "Jour et date", "Choisis le jour", suite(25, i => { const d = new Date(midi + i * 86400000); return { value: d.toISOString().slice(0, 10), label: (["Aujourd'hui, ", "Demain, "][i] || "") + d.toLocaleDateString("fr-FR", { weekday: "long", day: "numeric", month: "long", timeZone: "UTC" }) }; })),
    menu("heure", "Heure (Paris)", "Choisis l'heure", suite(24, i => ({ value: deux(i), label: i + " h" }))),
    menu("minute", "Minutes", "Choisis les minutes", suite(12, i => ({ value: deux(i * 5), label: deux(i * 5), default: !i }))),
  ] } };
}

// Le clic du Creator, en privé
async function pnClic(env, it, quoi, id) {
  await vxTables(env);
  await env.DB.prepare("UPDATE patch_notes SET mp = ? WHERE id = ?").bind(it.message.id, id).run();
  let err = null;
  if (!quoi) err = (await pnPublier(env, id) || {}).message;
  else {
    const v = Object.fromEntries((it.data.components || []).map(l => [l.component.custom_id, l.component.values[0]]));
    err = await pnProgrammer(env, id, quoi === "_date" ? parisMs(v.jour, v.heure, v.minute) : null);
  }
  await pnAfficher(env, id, err);
}
// quand : l'heure, ou null pour annuler. Renvoie un message d'erreur, ou null
async function pnProgrammer(env, id, quand) {
  if (quand !== null && !(quand > Date.now() && quand < Date.now() + 366 * 86400000)) return "Cette heure est déjà passée. Choisis-en une plus tard.";
  return (await env.DB.prepare("UPDATE patch_notes SET publier_a = ? WHERE id = ? AND statut = 'brouillon' RETURNING id").bind(quand, id).first()) ? null : "Ce patch-notes est déjà publié.";
}
// Publie exactement le texte relu, une seule fois. Renvoie l'erreur, ou null (refus : on est sûr que rien n'est parti)
async function pnPublier(env, id) {
  const p = await env.DB.prepare("UPDATE patch_notes SET statut = 'publie' WHERE id = ? AND statut = 'brouillon' RETURNING note").bind(id).first();
  if (!p) return null;
  let m;
  try { m = await pnEnvoyer(env, PN_SALON, JSON.parse(p.note), true); }
  catch (err) {
    await env.DB.prepare("UPDATE patch_notes SET statut = 'brouillon' WHERE id = ?").bind(id).run();
    return { message: "Pas publié : " + texte(err.message, 250), refus: / : \d+$|^Discord a refusé/.test(err.message) };
  }
  await aimer(env, "/channels/" + PN_SALON + "/messages", m);
  return null;
}

// ---------- Panel : ce qui attend, patch-notes, tickets, avis, forum, écrire avec le bot, automatismes ----------
const AUTOMATISMES = {
  tickets: ["Tickets", "Les membres ouvrent un ticket depuis #support."],
  liens: ["Anti-spam", "Deux liens en moins de 30 secondes : ban définitif."],
  invitations: ["Classement des invitations", "Le classement se met à jour et le Premium à gagner est donné."],
  tiktok: ["TikTok", "Chaque nouvelle vidéo part dans #content-média."],
  boosts: ["Merci aux boosts", "Un message de remerciement à chaque nouveau booster."],
};
const coupes = async env => JSON.parse((await lire(env, "automatismes_coupes")) || "[]");
const coupe = async (env, cle) => (await coupes(env)).includes(cle);

// Tout ce qui demande une action, en une seule lecture de la base
async function accueilPanel(env) {
  await vxTables(env);
  const m = Date.now(), semaine = m - 7 * 86400000, vu = JSON.parse((await lire(env, "panel_vu")) || "{}");
  const q = (sql, ...v) => env.DB.prepare(sql).bind(...v);
  const [tickets, notes, annonces, crashs, avis, moyenne, gw, comptes, visites, soucis] = (await env.DB.batch([
    q("SELECT id, sujet, cree FROM tickets WHERE statut = 'ouvert' ORDER BY cree"),
    q("SELECT id, publier_a FROM patch_notes WHERE statut = 'brouillon' ORDER BY cree DESC"),
    q("SELECT id, titre, publie, programme, erreur FROM annonces WHERE publie <= 0 ORDER BY id DESC LIMIT 20"),
    q("SELECT app, COUNT(*) AS n, MAX(cree) AS cree FROM vx_crashs WHERE cree > ? GROUP BY app", vu.crashs || semaine),
    q("SELECT COUNT(*) AS n, COALESCE(SUM(note <= 3), 0) AS bas, MAX(cree) AS cree FROM vx_avis WHERE cree > ?", vu.avis || semaine),
    q("SELECT ROUND(AVG(note), 1) AS note, COUNT(*) AS n FROM vx_avis"),
    q("SELECT id, titre, fin, (SELECT COUNT(*) FROM gw_participants WHERE gw_id = gw.id) AS inscrits FROM gw WHERE statut = 'ouvert' ORDER BY fin"),
    q("SELECT COUNT(*) AS total, COALESCE(SUM(cree > ?), 0) AS nouveaux, COALESCE(SUM(vu > ?), 0) AS actifs FROM vx_comptes", semaine, semaine),
    q("SELECT jour, type, n FROM vx_visites WHERE jour >= ?", vxJour(m - 13 * 86400000)),
    q("SELECT cle, valeur FROM config WHERE cle LIKE 'erreur\\_%' ESCAPE '\\' OR cle = 'derniere_erreur'"),
  ])).map(r => r.results);
  const jours = [];
  for (let i = 13; i >= 0; i--) jours.push({ jour: vxJour(m - i * 86400000), vue: 0, audio: 0, optic: 0 });
  for (const v of visites) { const j = jours.find(x => x.jour === v.jour); if (j && v.type in j) j[v.type] = v.n; }
  return { tickets, notes, annonces, crashs, avis: avis[0], moyenne: moyenne[0], giveaways: gw, comptes: comptes[0], visites: jours,
    soucis: soucis.map(x => ({ cle: x.cle, date: Date.parse(x.valeur.slice(0, 24)), texte: texte(x.valeur.slice(25), 200) })).filter(x => x.date > m - 86400000) };
}

const TICKET_DE = /^\/api\/tickets\/(\d+)$/, PN_DE = /^\/api\/patch-notes\/([a-z0-9.-]{3,60})$/;
// Les pages du panel ajoutées ici ; null si l'adresse n'est pas une des leurs. panelApi a déjà vérifié la session et l'en-tête.
async function panelOutils(env, request, p) {
  const m = request.method, d = m === "GET" || m === "DELETE" ? {} : await request.json().catch(() => ({})), non = (erreur, code = 400) => json({ erreur }, code);
  const dire = async (salon, corps) => { const r = await discord(env, "POST", "/channels/" + salon + "/messages", corps); return r.ok ? json({ ok: true, id: r.data.id }) : non("Discord a refusé (" + r.code + ")."); };
  let r;
  await vxTables(env);
  if (p === "/api/accueil" && m === "GET") return json(await accueilPanel(env));
  if (p === "/api/vu" && m === "POST") {
    if (!["crashs", "avis"].includes(d.quoi)) return non("Inconnu.");
    await ecrire(env, "panel_vu", JSON.stringify(Object.assign(JSON.parse((await lire(env, "panel_vu")) || "{}"), { [d.quoi]: Date.now() })));
    return json({ ok: true });
  }

  if (p === "/api/patch-notes" && m === "GET")
    return json((await env.DB.prepare("SELECT * FROM patch_notes ORDER BY cree DESC LIMIT 30").all()).results.map(x => ({ id: x.id, statut: x.statut, cree: x.cree, publier_a: x.publier_a, textes: JSON.parse(x.note).textes || [] })));
  if ((r = p.match(PN_DE))) {
    const n = await env.DB.prepare("SELECT * FROM patch_notes WHERE id = ?").bind(r[1]).first();
    if (!n) return non("Ce patch-notes n'existe plus.", 404);
    if (n.statut !== "brouillon") return non(n.statut === "reuni" ? "Ce patch-notes a rejoint le suivant : recharge la page." : "Ce patch-notes est déjà publié.", 409);
    let err = null, fait;
    if (m === "PUT") {
      const textes = (Array.isArray(d.textes) ? d.textes : []).map(t => texte(t, PN_SIGNES)).filter(Boolean);
      if (textes.length > PN_PARTIES) return non("Pas plus de " + PN_PARTIES + " parties.");
      if (!textes.length || textes.join("").length > PN_SIGNES) return non("Le texte doit faire entre 1 et 3500 caractères.");
      await env.DB.prepare("UPDATE patch_notes SET note = ? WHERE id = ? AND statut = 'brouillon'").bind(JSON.stringify(Object.assign(JSON.parse(n.note), { textes })), n.id).run();
      fait = "modifié";
    } else if (m === "DELETE") { await env.DB.prepare("UPDATE patch_notes SET statut = 'ecarte', publier_a = NULL WHERE id = ? AND statut = 'brouillon'").bind(n.id).run(); fait = "écarté"; }
    else if (m === "POST" && "quand" in d) { err = await pnProgrammer(env, n.id, d.quand === null ? null : Math.round(Number(d.quand))); fait = d.quand === null ? "déprogrammé" : "programmé"; }
    else if (m === "POST") { err = (await pnPublier(env, n.id) || {}).message; fait = "publié"; }
    else return null;
    await pnAfficher(env, n.id, err);
    if (err) return non(err);
    await noter(env, "Patch-notes " + fait + " : " + n.id);
    return json({ ok: true });
  }

  if (p === "/api/tickets" && m === "GET") {
    const l = (await env.DB.prepare("SELECT * FROM tickets ORDER BY statut = 'ouvert' DESC, cree DESC LIMIT 25").all()).results;
    const noms = Object.fromEntries((await env.DB.prepare("SELECT discord_id, discord_nom FROM vx_comptes WHERE discord_id IN (SELECT value FROM json_each(?))").bind(JSON.stringify(l.map(t => t.membre))).all()).results.map(c => [c.discord_id, c.discord_nom]));
    await Promise.all([...new Set(l.filter(t => t.statut === "ouvert" && !noms[t.membre]).map(t => t.membre))].slice(0, 15).map(async id => { const u = await discord(env, "GET", "/users/" + id); if (u.ok) noms[id] = u.data.global_name || u.data.username; }));
    return json(l.map(t => ({ id: t.id, sujet: (TICKET_SUJETS[t.sujet] || ["", t.sujet]).slice(0, 2).join(" "), nom: noms[t.membre] || t.membre, salon: t.salon, cree: t.cree, ouvert: t.statut === "ouvert" })));
  }
  if ((r = p.match(TICKET_DE))) {
    const t = await env.DB.prepare("SELECT * FROM tickets WHERE id = ? AND statut = 'ouvert'").bind(Number(r[1])).first();
    if (!t || !t.salon) return non("Ce ticket est fermé.", 404);
    if (m === "GET") {
      const l = await discord(env, "GET", "/channels/" + t.salon + "/messages?limit=100");
      if (!l.ok) return non(l.code === 404 ? "Ce fil n'existe plus sur Discord." : "Discord ne répond pas (" + l.code + ").");
      const nom = u => u.global_name || u.username;
      return json(l.data.reverse().slice(l.data.length < 100 ? 1 : 0).map(x => ({ id: x.id, nom: nom(x.author), moi: x.author.id === env.BOT_ID || x.author.id === env.PROPRIO, membre: x.author.id === t.membre, date: Date.parse(x.timestamp), // le premier est le mode d'emploi du bot
        avatar: x.author.avatar ? "https://cdn.discordapp.com/avatars/" + x.author.id + "/" + x.author.avatar + ".png?size=64" : null,
        texte: x.content.replace(/<@!?(\d+)>/g, (y, id) => { const u = (x.mentions || []).find(z => z.id === id); return u ? "@" + nom(u) : y; }),
        fichiers: (x.attachments || []).map(a => ({ nom: a.filename, url: a.url, image: /^image\//.test(a.content_type || "") })) })));
    }
    if (m === "POST") {
      const message = texte(d.texte, 1800);
      return message ? dire(t.salon, { content: "<@" + t.membre + "> " + message, allowed_mentions: { users: [t.membre] } }) : non("Écris ta réponse.");
    }
    if (m === "DELETE") {
      const err = await ticketClore(env, t, env.PROPRIO);
      if (err) return non("Ticket pas fermé : " + err + ".");
      await noter(env, "Ticket " + t.id + " fermé");
      return json({ ok: true });
    }
  }

  if (p === "/api/avis" && m === "GET") return json((await env.DB.prepare("SELECT a.id, a.app, a.version, a.note, a.texte, a.cree, c.nom FROM vx_avis a LEFT JOIN vx_comptes c ON c.id = a.compte_id ORDER BY a.id DESC LIMIT 200").all()).results);
  if (p === "/api/forum" && m === "GET") return json((await env.DB.prepare("SELECT f.id, f.titre, COALESCE(f.type, 'config') AS type, f.cree, f.installs, c.nom, (SELECT COUNT(*) FROM vx_likes l WHERE l.config_id = f.id) AS likes FROM vx_configs f JOIN vx_comptes c ON c.id = f.compte_id ORDER BY f.id DESC LIMIT 200").all()).results);
  if ((r = p.match(/^\/api\/forum\/(\d+)$/)) && m === "DELETE") {
    const f = await env.DB.prepare("SELECT titre FROM vx_configs WHERE id = ?").bind(Number(r[1])).first();
    if (!f) return non("Déjà retiré.", 404);
    const x = await vxPublicationSupprimer(env, Number(r[1]));
    if (x.ok) await noter(env, "Retiré du forum : " + f.titre);
    return x;
  }
  if (p === "/api/visxeur/essai" && m === "GET") { const h = await lire(env, "vx_essai_heures"); return json({ heures: Number(h) }); }
  if (p === "/api/visxeur/essai" && m === "POST") {
    const h = Number(d.heures);
    if (!(h >= 0 && h <= 720)) return non("Entre 0 et 720 heures (0 = pas d'essai).");
    await ecrire(env, "vx_essai_heures", String(h));
    return json({ ok: true, heures: h });
  }
  if (p === "/api/visxeur/offrir" && m === "POST") {
    const jours = Math.round(Number(d.jours));
    if (!(jours >= 1 && jours <= 365)) return non("Entre 1 et 365 jours.");
    const c = await env.DB.prepare("UPDATE vx_comptes SET essai_fin = MAX(COALESCE(essai_fin, 0), ?) + ? WHERE id = ? RETURNING nom, essai_fin").bind(Date.now(), jours * 86400000, Number(d.id) || 0).first();
    if (!c) return non("Compte introuvable.", 404);
    await noter(env, gwNombre(jours, "jour") + " de Premium offert" + (jours > 1 ? "s" : "") + " à " + (c.nom || "un compte"));
    return json({ ok: true, fin: c.essai_fin });
  }

  if (p === "/api/salons" && m === "GET") {
    const l = await discord(env, "GET", "/guilds/" + env.GUILD_ID + "/channels");
    return l.ok ? json(l.data.filter(x => x.type === 0 || x.type === 5).sort((a, b) => a.position - b.position).map(x => ({ id: x.id, nom: x.name }))) : non("Discord ne répond pas (" + l.code + ").");
  }
  if (p === "/api/message" && m === "POST") {
    const message = texte(d.texte, 2000);
    if (!/^\d{17,20}$/.test(d.salon || "") || !message) return non("Choisis un salon et écris ton message.");
    const x = await dire(d.salon, { content: message, allowed_mentions: { parse: ["users"] } }); // jamais @everyone ni un rôle par erreur : les annonces sont là pour ça
    if (x.ok) await noter(env, "Message du bot : " + message.slice(0, 80));
    return x;
  }
  if (p === "/api/bans" && m === "GET") {
    const l = await discord(env, "GET", "/guilds/" + env.GUILD_ID + "/bans?limit=200");
    return l.ok ? json(l.data.map(b => ({ id: b.user.id, nom: b.user.global_name || b.user.username, raison: b.reason || "" })).reverse()) : non("Discord ne répond pas (" + l.code + ").");
  }
  if (p === "/api/automatismes") {
    let c = await coupes(env);
    if (m === "POST") {
      if (!Object.hasOwn(AUTOMATISMES, d.cle)) return non("Inconnu.");
      c = c.filter(x => x !== d.cle).concat(d.actif ? [] : [d.cle]);
      await ecrire(env, "automatismes_coupes", JSON.stringify(c));
      await noter(env, AUTOMATISMES[d.cle][0] + (d.actif ? " : activé" : " : coupé"));
    }
    return json(Object.entries(AUTOMATISMES).map(([cle, [nom, detail]]) => ({ cle, nom, detail, actif: !c.includes(cle) })));
  }
  return null;
}
