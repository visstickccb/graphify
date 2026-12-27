// ---------- Défi du jour : /visxeur/defi, /visxeur/challenge (public, sans compte ni cookie) ----------
// Survivre à cinq nuits, puis situer cinq bruits de pas. Le même tirage pour tout le monde chaque jour.
const VX_DEFI_JEUX = { nuit: 100000, oreille: 1000 };  // jeu → score le plus haut accepté
async function vxDefi(env, request, url) {
  if (url.pathname === "/visxeur/defi/score" && request.method === "POST") {
    if (request.headers.get("X-Visxeur") !== "1") return json({ erreur: "Requête refusée." }, 403);
    const d = await request.json().catch(() => ({})), score = d.score;
    if (!Object.hasOwn(VX_DEFI_JEUX, d.jeu) || !Number.isInteger(score) || score < 0 || score > VX_DEFI_JEUX[d.jeu]) return json({ erreur: "Score illisible." }, 400);
    await vxTables(env);
    const jour = vxJour(Date.now());
    // shortcut: le score vient du navigateur, sans contrôle ; à revoir le jour où il fait gagner quelque chose
    if (d.premier === true) await env.DB.prepare("INSERT INTO vx_defis (jour, jeu, score, n) VALUES (?, ?, ?, 1) ON CONFLICT(jour, jeu, score) DO UPDATE SET n = n + 1").bind(jour, d.jeu, score).run();
    const r = await env.DB.prepare("SELECT COALESCE(SUM(n), 0) AS joueurs, COALESCE(SUM(CASE WHEN score < ? THEN n END), 0) AS battus FROM vx_defis WHERE jour = ? AND jeu = ?").bind(score, jour, d.jeu).first();
    return json({ joueurs: r.joueurs, battus: r.battus });
  }
  if (url.pathname === "/visxeur/defi/duel" && request.method === "POST") return vxDuel(env, request);
  const en = url.pathname === "/visxeur/challenge" ? 1 : 0;
  if (request.method !== "GET" || (!en && url.pathname !== "/visxeur/defi")) return new Response("Introuvable", { status: 404 });
  if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "defi");
  const contre = /^\d{1,6}$/.test(url.searchParams.get("contre") || "") && Number(url.searchParams.get("contre")) <= VX_DEFI_JEUX.nuit ? Number(url.searchParams.get("contre")) : null;
  const duel = /^[A-Z0-9]{5}$/.test(url.searchParams.get("duel") || "") ? url.searchParams.get("duel") : null;
  const jour = vxJour(Date.now()), fete = /-(12-31|01-01)$/.test(jour), adresses = ["defi", "challenge"].map(p => env.URL_BOT + "/visxeur/" + p);  // le Nouvel An : des feux d'artifice éclairent la partie
  const reglages = { jour, fete, contre, duel, video: url.searchParams.has("video") && (url.searchParams.get("video") === "oreille" ? "oreille" : "nuit"), adresse: adresses[en], appli: env.URL_BOT + "/visxeur/" + ["telecharger", "download"][en], court: VX_COURT + ["defi", "challenge"][en] };
  const x = en ? { titre: "Find who’s aiming at you · Visxeur daily challenge", survis: "Survive 5 nights. They move, they hide, they shoot.", fete: "New Year’s Eve: fireworks light up your enemies. Survive 5 nights.",
      apercu: duel ? "Live duel: I’m waiting for you." : contre === null ? "Someone’s aiming at you. See him?" : "I scored " + contre + ". Can you beat it?",
      resume: duel ? "The same night, at the same time. Last one standing wins. Free, no account, on phone or PC." : "They move, they hide, they shoot. The same challenge for everyone today, free, no account." }
    : { titre: "Trouve celui qui te vise · Défi du jour Visxeur", survis: "Survis à 5 nuits. Ils bougent, ils se cachent, ils tirent.", fete: "Nuit du Nouvel An : les feux d'artifice éclairent tes ennemis. Survis à 5 nuits.",
      apercu: duel ? "Duel en direct : je t'attends." : contre === null ? "Quelqu'un te vise. Tu le vois ?" : "J'ai fait " + contre + " points. Tu fais mieux ?",
      resume: duel ? "La même nuit, en même temps. Le dernier debout gagne. Gratuit, sans compte, sur téléphone ou PC." : "Survis à 5 nuits : ils bougent, ils se cachent, ils tirent. Le même défi pour tout le monde aujourd'hui, gratuit et sans compte." };
  const textes = [VX_CSS_DEFI, VX_CORPS_DEFI, String(vxDefiPage)], [css, corps, code] = en ? vxDefiAnglais(textes.join("\0")).split("\0") : textes;
  return new Response("<!doctype html>\n<html lang=\"" + ["fr", "en"][en] + "\"><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1,viewport-fit=cover\">" +
    "<title>" + x.titre + "</title>" + vxApercu(x.apercu, fete && !duel ? x.fete : x.resume, adresses[en]) +
    '<link rel="canonical" href="' + adresses[en] + '"><link rel="alternate" hreflang="fr" href="' + adresses[0] + '"><link rel="alternate" hreflang="en" href="' + adresses[1] + '">' +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700;800&display=swap" rel="stylesheet">' +
    "<style>" + css + "</style></head><body>" + (fete ? corps.replace(x.survis, x.fete) : corps) + "<script>(" + code + ")(" + JSON.stringify(reglages) + ")</script></body></html>",
  { headers: Object.assign({}, VX_ENTETES_DL, { "Content-Security-Policy": VX_ENTETES_DL["Content-Security-Policy"] + "; media-src blob:" }) });
}
// Duel en direct : deux joueurs, la même nuit en même temps. Le serveur garde l'état de chacun et dit qui tombe le premier.
// shortcut: un aller-retour toutes les 2 s par joueur, d'où le plafond par jour ; passer à un Durable Object s'il est atteint
const VX_DUELS_JOUR = 150, VX_DUEL_ABSENT = 15000;
const vxDuelPlein = async env => (await env.DB.prepare("SELECT COUNT(*) AS n FROM vx_duels WHERE cree > ?").bind(Date.now() - VX_JOUR_MS).first()).n >= VX_DUELS_JOUR;
async function vxDuel(env, request) {
  if (request.headers.get("X-Visxeur") !== "1") return json({ erreur: "Requête refusée." }, 403);
  const d = await request.json().catch(() => ({})), maintenant = Date.now(), tirer = n => Array.from(crypto.getRandomValues(new Uint8Array(n)), b => VX_LETTRES[b % VX_LETTRES.length]).join("");
  const mot = x => typeof x === "string" && /^[A-Z0-9]{5,20}$/.test(x) ? x : "";
  const dire = (fr, en) => request.url.endsWith("?en") ? en : fr;
  await vxTables(env);
  if (d.action === "creer") {
    await env.DB.prepare("DELETE FROM vx_duels WHERE cree < ?").bind(maintenant - VX_JOUR_MS).run();
    if (await vxDuelPlein(env)) return json({ erreur: dire("Trop de duels aujourd'hui, réessaie demain.", "Too many duels today, try again tomorrow.") }, 429);
    const code = tirer(5), cle = tirer(20), graine = 1 + crypto.getRandomValues(new Uint32Array(1))[0] % 1e8;
    if (mot(d.revanche)) { // les deux peuvent demander la revanche en même temps : le premier la crée, l'autre la rejoint
      const mis = await env.DB.prepare("UPDATE vx_duels SET suite = COALESCE(suite, ?) WHERE code = ? AND (cle_a = ? OR cle_b = ?) RETURNING suite").bind(code, mot(d.revanche), mot(d.cle), mot(d.cle)).first();
      if (mis && mis.suite !== code) return json({ suite: mis.suite });
    }
    await env.DB.prepare("INSERT INTO vx_duels (code, graine, cree, cle_a, vu_a) VALUES (?, ?, ?, ?, ?)").bind(code, graine, maintenant, cle, maintenant).run();
    return json({ code, cle, graine });
  }
  const code = mot(d.code);
  if (d.action === "rejoindre") {
    // Une place est libre si personne ne l'a prise, ou si celui qui l'avait est parti avant le départ (page rechargée, lien rouvert ailleurs).
    // Celle de « a » n'est à prendre que dans un duel lancé par /duel ; sinon elle est à celui qui a envoyé le lien
    const cle = tirer(20), prendre = (x, libre) => env.DB.prepare("UPDATE vx_duels SET cle_" + x + " = ?, vu_" + x + " = ? WHERE code = ? AND depart IS NULL AND cree > ? AND (cle_" + x + " IS NULL" + libre + ") RETURNING graine").bind(cle, maintenant, code, maintenant - 36e5).first();
    const r = await prendre("b", " OR vu_b < " + (maintenant - 20000)) || await prendre("a", "");
    return r ? json({ code, cle, graine: r.graine }) : json({ erreur: dire("Ce duel est déjà pris ou terminé.", "This duel is already taken or over.") }, 409);
  }
  const r = await env.DB.prepare("SELECT * FROM vx_duels WHERE code = ?").bind(code).first(), cle = mot(d.cle), moi = r && cle && (cle === r.cle_a ? "a" : cle === r.cle_b ? "b" : ""), entier = x => Number.isInteger(x) && x >= 0 && x <= 1e6;
  if (d.action !== "etat" || !moi) return json({ erreur: dire("Duel introuvable.", "Duel not found.") }, 404);
  const e = d.etat || {}, champs = [e.score, e.vies, e.nuit, e.envois];
  if (!champs.every(entier)) return json({ erreur: "État illisible." }, 400);
  const autre = moi === "a" ? "b" : "a", silence = maintenant - (r["vu_" + autre] || 0);
  // Le départ attend que les deux soient devant la page : celui qui a envoyé le lien est souvent encore dans ses messages
  const depart = r.depart || (r.cle_b && silence < 5000 ? maintenant + 5000 : null), parti = r.depart && maintenant > r.depart;
  const gagnant = !parti ? null : e.vies === 0 ? autre : silence > VX_DUEL_ABSENT && maintenant > r.depart + VX_DUEL_ABSENT ? moi : null;
  const f = await env.DB.prepare("UPDATE vx_duels SET etat_" + moi + " = ?, vu_" + moi + " = ?, depart = COALESCE(depart, ?), gagnant = COALESCE(gagnant, ?) WHERE code = ? RETURNING depart, gagnant, suite").bind(JSON.stringify(champs), maintenant, depart, gagnant, code).first();
  const [score, vies, nuit, envois] = JSON.parse(r["etat_" + autre] || "[0,3,0,0]");
  return json({ dans: f.depart ? f.depart - maintenant : null, autre: { score, vies, nuit, envois }, gagne: f.gagnant ? f.gagnant === moi : null, suite: f.suite });
}

// /duel sur Discord : les deux premiers qui cliquent jouent. Tant qu'une place reste libre, la commande redonne le même duel
async function vxDuelCmd(env, it) {
  const dire = (fr, en) => /^fr/.test(it.locale || "fr") ? fr : en;
  await vxTables(env);
  const ouvert = await env.DB.prepare("SELECT code FROM vx_duels WHERE cle_a IS NULL AND cree > ? ORDER BY cree DESC LIMIT 1").bind(Date.now() - 6e5).first();
  if (!ouvert && await vxDuelPlein(env)) return repondre(env, it, dire("Trop de duels aujourd'hui, réessaie demain.", "Too many duels today, try again tomorrow."), false);
  const code = ouvert ? ouvert.code : Array.from(crypto.getRandomValues(new Uint8Array(5)), b => VX_LETTRES[b % VX_LETTRES.length]).join("");
  if (!ouvert) await env.DB.prepare("INSERT INTO vx_duels (code, graine, cree) VALUES (?, ?, ?)").bind(code, 1 + crypto.getRandomValues(new Uint32Array(1))[0] % 1e8, Date.now()).run();
  return discord(env, "PATCH", "/webhooks/" + it.application_id + "/" + it.token + "/messages/@original", { allowed_mentions: { parse: [] },
    embeds: [{ color: 0xFF7AC0, title: ouvert ? dire("Un duel attend déjà un joueur", "A duel is already waiting for a player") : dire("Duel en direct", "Live duel"), description: "<@" + (it.user || it.member.user).id + "> " + dire("cherche un adversaire.\nLes deux premiers qui cliquent jouent la même nuit, en même temps. Le dernier debout gagne.", "wants an opponent.\nThe first two to click play the same night, at the same time. Last one standing wins."), footer: { text: dire("Gratuit, sans compte, sur téléphone ou PC", "Free, no account, on phone or PC") } }],
    components: [{ type: 1, components: [{ type: 2, style: 5, label: dire("Prendre une place", "Take a spot"), url: env.URL_BOT + "/visxeur/" + dire("defi", "challenge") + "?duel=" + code }] }] });
}

const VX_CSS_DEFI = `
:root{--fond:#0b0c0f;--carte:#17191e;--t:#f4f5f7;--d:#a3a9b5;--a:#8ea6ff;--son:#ff7ac0;--oui:#5ee6a8;--non:#ff6b6b}
*{box-sizing:border-box}html{background:var(--fond)}[hidden]{display:none!important}
body{margin:0;color:var(--t);font:16px/1.5 Inter,system-ui,Segoe UI,sans-serif;-webkit-tap-highlight-color:transparent}
.b{display:inline-flex;align-items:center;justify-content:center;min-height:52px;padding:12px 26px;border:0;border-radius:14px;background:#24272e;color:var(--t);font:inherit;font-weight:700;text-decoration:none;cursor:pointer}
.b:hover{filter:brightness(1.1)}.b:disabled{opacity:.55;cursor:default}.b.fort{background:var(--a);color:#101114}.b.son,.b.duel{background:var(--son);color:#101114}
.b:focus-visible,input:focus-visible{outline:3px solid var(--t);outline-offset:3px}
#jeu{height:100vh;height:100dvh;display:grid;place-items:center;overflow:hidden}
#scene{position:relative;height:100%;aspect-ratio:9/16;max-width:100vw;overflow:hidden;background:#05060a;touch-action:none;user-select:none;-webkit-user-select:none;-webkit-touch-callout:none}
@media(max-aspect-ratio:9/16){#scene{height:auto;width:100vw}}
@media(min-width:700px){#scene{height:calc(100% - 32px);border-radius:26px}}
#scene canvas{position:absolute;inset:0;width:100%;height:100%}
#clair{clip-path:inset(0 100% 0 0)}#clair.montre{clip-path:inset(0);transition:clip-path .55s cubic-bezier(.3,0,.1,1)}
.barres{position:absolute;inset:14px 14px auto;display:flex;gap:6px;z-index:3}.barres i{flex:1;height:4px;border-radius:2px;background:#ffffff30;overflow:hidden}.barres i::after{content:"";display:block;height:100%;background:#fff;transform:scaleX(var(--p,0));transform-origin:left}
.barres .oui::after{background:var(--oui)}.barres .non::after{background:var(--non)}
#cercle{position:absolute;border:3px solid var(--oui);border-radius:50%;transform:translate(-50%,-50%);z-index:2;animation:pose .35s cubic-bezier(.2,.9,.3,1)}#cercle.non{border-color:var(--non)}
@keyframes pose{from{transform:translate(-50%,-50%) scale(1.9);opacity:0}}
.rate{position:absolute;z-index:2;transform:translate(-50%,-50%);color:var(--non);font-weight:700;pointer-events:none;animation:part .8s forwards}@keyframes part{to{transform:translate(-50%,-180%);opacity:0}}
.voile{position:absolute;inset:0;z-index:4;display:flex;flex-direction:column;gap:14px;padding:34px 24px calc(24px + env(safe-area-inset-bottom));background:linear-gradient(#0b0c0fb0,#0b0c0f00 40%,#0b0c0f00 66%,#0b0c0fe6 84%)}.voile p{margin-top:auto!important}
.voile h1{margin:0;font-size:clamp(34px,10vw,46px);line-height:1.04;letter-spacing:-.035em;font-weight:800}.voile p{margin:0;color:#d5d9e2}.voile small{color:var(--d);text-align:center;font-size:14px}.voile small a{color:inherit}
#appel{align-self:flex-start;padding:7px 14px;border-radius:12px;background:var(--a);color:#101114;font-weight:700}
#titre-manche{position:absolute;inset:0;z-index:4;display:grid;place-items:center;background:#05060a;font-size:30px;font-weight:800;letter-spacing:-.02em}
@media (max-height:480px) and (pointer:coarse){#jeu::after{content:"Tourne ton téléphone";position:fixed;inset:0;z-index:9;display:grid;place-items:center;background:#0b0c10;font-size:24px;font-weight:800}}
#hud{position:absolute;inset:0;z-index:3;pointer-events:none;font-weight:700}#hud>*{position:absolute}#pts{left:18px;top:14px;font-size:26px;letter-spacing:-.02em;font-weight:800}#reste{top:20px;left:0;right:0;text-align:center;font-size:15px;color:#d5d9e2}#rival{top:42px;left:0;right:0;text-align:center;font-size:14px;color:var(--son)}#suite{left:18px;top:46px;font-style:normal;color:var(--oui)}
#vies{right:18px;top:23px;display:flex;gap:5px}#vies i{width:18px;height:18px;border-radius:6px;background:var(--non)}#hud .vide{background:#ffffff2e}
#hud button{pointer-events:auto;touch-action:none;bottom:calc(20px + env(safe-area-inset-bottom));height:72px;border:0;border-radius:20px;background:#1a1d24e0;color:var(--t);font:inherit;cursor:pointer;overflow:hidden}
#vision{left:18px;width:46%}#vision::before{content:"";position:absolute;inset:0;background:var(--a);transform:scaleX(var(--p,1));transform-origin:left}#vision span{position:relative;color:#101114;font-size:18px}#vision.vide span{color:var(--d)}#vision:active::before{filter:brightness(1.2)}
#recharger{right:18px;width:38%}#balles{display:flex;flex-wrap:wrap;justify-content:center;gap:5px;padding:0 12px}#balles i{width:7px;height:22px;border-radius:4px 4px 2px 2px;background:#ffc857}
#carte{position:absolute;inset:0;z-index:4;display:flex;flex-direction:column;justify-content:flex-end;gap:12px;padding:24px 22px calc(26px + env(safe-area-inset-bottom));background:linear-gradient(#05060a66,#05060af0 52%)}#carte small{color:var(--a);font-weight:700;font-size:15px}#carte h2{margin:0;font-size:36px;line-height:1.05;font-weight:800;letter-spacing:-.03em}#carte p{margin:0;color:#d5d9e2}#carte dl{display:grid;grid-template-columns:auto 1fr;gap:6px 14px;margin:4px 0 8px}#carte dt{font-weight:700}#carte dd{margin:0;color:#d5d9e2}
.bonus{display:grid;justify-items:start;justify-content:start;gap:0;padding:12px 18px;text-align:left}.bonus span{font-weight:500;color:var(--d);font-size:15px}
#dit{position:absolute;z-index:3;left:0;right:0;bottom:8%;text-align:center;font-size:24px;font-weight:800;text-shadow:0 2px 14px #000c}#dit small{display:block;font-size:14px;font-weight:600;color:#dfe3ec}
#radar{position:absolute;z-index:3;inset:auto 0 0;padding:0 14px calc(22px + env(safe-area-inset-bottom));display:grid;justify-items:center;gap:16px;text-align:center}
#radar svg{width:100%;max-width:440px;height:auto;overflow:visible}#radar p{margin:0;font-size:21px;font-weight:700;min-height:64px;display:grid;place-items:center}
.zone{fill:#ffffff1f;stroke:#0b0c0f;stroke-width:4;cursor:pointer;transition:fill .15s}.zone:hover{fill:#ffffff38}.zone.oui{fill:var(--oui)}.zone.non{fill:var(--non)}.zone:focus{outline:none}.zone:focus-visible{stroke:#fff;stroke-width:7}#radar.fini .zone{cursor:default}
.page{max-width:1040px;margin:0 auto;padding:36px 22px 64px;display:grid;gap:44px}
.haut{display:grid;gap:26px;align-content:start}
.score{margin:0;font-size:clamp(76px,24vw,128px);line-height:.95;font-weight:800;letter-spacing:-.06em}.fin{margin:-12px 0 0;font-size:27px;line-height:1.15;letter-spacing:-.025em}.score span{margin-left:.35em;font-size:.24em;letter-spacing:-.01em;color:var(--d);font-weight:600}
.rang{margin:0;font-size:21px;font-weight:600;text-wrap:balance}.rang small{display:block;margin-top:4px;color:var(--d);font-size:15px;font-weight:500}
.nuits{display:grid;grid-template-columns:repeat(5,1fr);gap:8px;margin:0;padding:0;list-style:none;text-align:center;font-size:14px;font-weight:600}.nuits .non{color:var(--non)}.soirs li{padding:10px 4px;border-radius:12px;background:var(--carte);border-top:4px solid var(--oui)}.soirs small{display:block;color:var(--d);font-weight:500}.soirs .touche{border-color:#ffc857}.soirs .non{border-color:var(--non)}
.bilan{display:grid;grid-template-columns:1fr 1fr;gap:14px 20px;margin:0}.bilan dt{color:var(--d);font-size:15px}.bilan dd{margin:0;font-size:24px;font-weight:800;letter-spacing:-.02em}
.actions{display:grid;gap:10px}
.avant{position:relative;aspect-ratio:4/5;border-radius:22px;overflow:hidden;touch-action:pan-y;cursor:ew-resize;background:#05060a}.avant canvas{position:absolute;inset:0;width:100%;height:100%}.avant .dessus{clip-path:inset(0 0 0 var(--x,50%))}
.avant::after{content:"";position:absolute;inset:0 auto 0 var(--x,50%);width:3px;margin-left:-1.5px;background:#fff}.avant b{position:absolute;bottom:14px;padding:5px 11px;border-radius:10px;background:#0b0c0fc9;font-size:13px}.avant b:first-of-type{left:14px}.avant b:last-of-type{right:14px}
.avant input{position:absolute;inset:0;width:100%;height:100%;margin:0;opacity:0;cursor:ew-resize}.avant:focus-within{outline:3px solid var(--t);outline-offset:3px}
h2{margin:0 0 8px;font-size:27px;line-height:1.15;letter-spacing:-.025em}.page p.dit{margin:0 0 16px;color:var(--d)}
.bloc{background:var(--carte);border-radius:22px;padding:26px 24px}
.duo{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-bottom:12px}
#atelier{text-align:center}#atelier canvas{display:block;height:min(66vh,680px);aspect-ratio:9/16;margin:0 auto 22px;border-radius:22px;background:#05060a}#atelier .actions{max-width:420px;margin:0 auto}#atelier .duo{margin:0}#atelier [aria-current]{outline:2px solid var(--t);outline-offset:-2px}
@media(min-width:900px){.page.deux{grid-template-columns:1fr 1fr;align-items:start;padding-top:64px}}
@media(prefers-reduced-motion:reduce){#clair.montre{transition:none}#cercle,.rate{animation-duration:.01s}}
`;

const VX_CORPS_DEFI = `
<div id="jeu"><div id="scene">
  <canvas id="sombre" aria-hidden="true"></canvas><canvas id="clair" aria-hidden="true"></canvas>
  <div class="barres" id="barres" hidden></div><div id="cercle" hidden></div><div id="dit" role="status"></div>
  <div class="voile" id="accueil"><span id="appel" hidden></span><h1>Quelqu'un te vise. Trouve-le.</h1><p>Survis à 5 nuits. Ils bougent, ils se cachent, ils tirent.</p><button class="b fort" id="jouer">Jouer le défi du jour</button><button class="b duel" id="duel">Duel en direct avec un pote</button><button class="b" id="survie">M'entraîner d'abord</button><small>Un seul essai par jour. Monte la luminosité, mets ton casque. <a href="/visxeur/challenge" hreflang="en">English</a></small></div>
  <div id="hud" hidden><b id="pts"></b><span id="reste"></span><span id="rival"></span><span id="vies" role="img" aria-label="Vies"></span><em id="suite"></em><button id="vision"><span>Vision</span></button><button id="recharger" aria-label="Recharger"><span id="balles"></span></button></div>
  <div id="carte" hidden></div>
  <div id="titre-manche" hidden></div>
  <div id="radar" hidden><p id="radar-dit" role="status"></p><svg viewBox="0 0 400 212" role="group" aria-label="D'où viennent les pas ?"></svg><button class="b" id="reecouter">Réécouter</button></div>
</div></div>
<main id="resultat" class="page deux" hidden></main>
<main id="atelier" class="page" hidden><canvas id="film" width="1080" height="1920"></canvas><div class="actions"><nav class="duo" aria-label="Modèle de vidéo"><a class="b" href="?video">Trouve le joueur</a><a class="b" href="?video=oreille">Écoute les pas</a></nav><button class="b fort" id="filmer">Créer la vidéo</button><a class="b fort" id="garder" hidden>Enregistrer la vidéo</a><button class="b" id="autre">Changer</button><button class="b" id="copier-texte">Copier la description</button><p class="dit" id="film-dit" role="status">Avec le son, au format TikTok. Garde cette page ouverte pendant la création.</p></div></main>
`;

// Tourne dans le navigateur du joueur : rien ici ne peut lire ce qui est au-dessus
function vxDefiPage(R) {
  "use strict";
  const $ = s => document.querySelector(s), W = 1080, H = 1920;
  const hasard = g => () => { g = g + 0x6D2B79F5 | 0; let t = Math.imul(g ^ g >>> 15, 1 | g); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
  const doux = x => { x = Math.min(1, Math.max(0, x)); return x * x * (3 - 2 * x); };
  const graineDuJour = Number(R.jour.replace(/-/g, ""));
  const telephone = /Android|iPhone|iPad|Mobile/i.test(navigator.userAgent) || (navigator.maxTouchPoints > 1 && /Mac/.test(navigator.platform));
  const virgule = (x, n) => x.toFixed(n).replace(".", ",");

  // ----- Ce que le navigateur retient : le score du jour et la série -----
  const memoire = (() => { try { return JSON.parse(localStorage.getItem("vxdefi")) || {}; } catch (e) { return {}; } })();
  const retenir = () => { try { localStorage.setItem("vxdefi", JSON.stringify(memoire)); } catch (e) { /* navigation privée */ } };
  const duJour = jeu => memoire[jeu] && memoire[jeu].jour === R.jour ? memoire[jeu] : null;

  // ----- Les nuits (dessin repris du Test de vision de VX Optic) -----
  // Un joueur de 1 de haut, pieds en 0,0 : il vise, marche ou se met à genoux
  const POSES = [
    [[[[0, -.80], [-.02, -.50]], .17], [[[-.03, -.48], [-.07, -.25], [-.10, -.04]], .085], [[[0, -.48], [.06, -.26], [.07, -.04]], .085], [[[.03, -.76], [.12, -.66], [.22, -.72]], .055], [[[0, -.72], [.44, -.765]], .034], [[[.17, -.74], [.19, -.67]], .03], [[[-.12, -.78], [-.12, -.60]], .11], [[[.02, -.915], [.025, -.915]], .125]],
    [[[[.01, -.80], [-.02, -.50]], .17], [[[-.01, -.48], [.10, -.27], [.12, -.04]], .085], [[[-.02, -.48], [-.07, -.26], [-.18, -.07]], .085], [[[.03, -.76], [.05, -.60], [.16, -.58]], .055], [[[-.06, -.55], [.35, -.63]], .034], [[[-.12, -.78], [-.12, -.60]], .11], [[[.035, -.92], [.04, -.92]], .125]],
    [[[[.02, -.55], [-.06, -.28]], .17], [[[-.04, -.26], [.13, -.27], [.11, -.04]], .085], [[[-.06, -.26], [-.05, -.05], [-.22, -.04]], .08], [[[.05, -.51], [.14, -.42], [.22, -.46]], .055], [[[.02, -.46], [.46, -.50]], .034], [[[-.11, -.52], [-.14, -.36]], .11], [[[.06, -.655], [.065, -.655]], .125]],
  ];
  // De plus en plus sombre, de plus en plus loin
  const NUITS = [{ jour: .30, haut: 158 }, { jour: .23, haut: 142 }, { jour: .18, haut: 128 }, { jour: .145, haut: 116 }, { jour: .115, haut: 106 }];
  const TEINTES = [[.86, .97, 1.14], [.84, 1.05, .98], [1.02, .95, 1.02], [.8, .95, 1.2]];

  const toile = (l, h, lire) => { const c = document.createElement("canvas"); c.width = l; c.height = h; return c.getContext("2d", { willReadFrequently: !!lire }); };
  // Le paysage en deux couches : fond (derrière les joueurs) et devant (ce qui peut les cacher). ciel : "", brouillard, pluie, orage ou noir
  function decor(graine, niveau, largeur, monde, ciel) {
    const r = hasard(graine), entre = (a, b) => a + r() * (b - a), k = largeur / W, U = 1500, fois = n => Math.round(n * monde / W), nuages = ciel === "pluie" || ciel === "orage";
    const couche = () => { const g = toile(Math.round(monde * k), Math.round(H * k), true); g.scale(k, k); g.lineCap = g.lineJoin = "round"; return g; };
    const fond = couche(), devant = couche(); let g = fond;
    const fondu = (y0, y1, a, b) => { const d = g.createLinearGradient(0, y0, 0, y1); d.addColorStop(0, a); d.addColorStop(1, b); return d; };
    g.fillStyle = fondu(0, H * .5, "#4c5974", "#aebcd4"); g.fillRect(0, 0, monde, H);
    if (!nuages) for (let i = 0; i < fois(190); i++) { const y = entre(0, H * .42), d = entre(1.4, 4); g.fillStyle = "rgba(255,255,255," + entre(.25, .9) * (1 - y / (H * .52)) + ")"; g.beginPath(); g.arc(entre(0, monde), y, d / 2, 0, 7); g.fill(); }
    if (!nuages && ciel !== "noir") { const x = entre(.15, .85) * monde, y = entre(.13, .24) * H, halo = g.createRadialGradient(x, y, 20, x, y, 420); halo.addColorStop(0, "rgba(235,240,255,.55)"); halo.addColorStop(1, "rgba(235,240,255,0)"); g.fillStyle = halo; g.fillRect(0, 0, monde, H * .6); g.fillStyle = "#e9eefb"; g.beginPath(); g.arc(x, y, 46, 0, 7); g.fill(); }
    const crete = (base, relief) => { const o = [0, 1, 2].map(i => [relief * U * entre(.6, 1) / (i * i + 1), entre(2, 4) * (i * 2 + 1) / W, entre(0, 6.28)]); return x => base * H + o.reduce((s, q) => s + q[0] * Math.sin(q[1] * x + q[2]), 0); };
    const terre = (q, base, haut, bas) => { g.beginPath(); g.moveTo(0, H); for (let x = 0; x <= monde + 12; x += 12) g.lineTo(x, q(x)); g.lineTo(monde + 12, H); g.closePath(); g.fillStyle = fondu(base * H - 80, base * H + 460, haut, bas); g.fill(); };
    const brume = (y, force) => { const d = g.createLinearGradient(0, y - 130, 0, y + 150); d.addColorStop(0, "rgba(174,188,212,0)"); d.addColorStop(.5, "rgba(174,188,212," + force + ")"); d.addColorStop(1, "rgba(174,188,212,0)"); g.fillStyle = d; g.fillRect(0, y - 130, monde, 280); };
    const sapin = (x, y, t, couleur) => {
      g.fillStyle = couleur; g.beginPath(); g.moveTo(x, y - t);
      const cote = s => { const p = []; for (let i = 1; i <= 7; i++) { const l = t * .23 * i / 7 * entre(.8, 1.15), h = y - t + t * .94 * i / 7; p.push([x + s * l, h], [x + s * l * .45, h - t * .035]); } return p; };
      cote(1).forEach(p => g.lineTo(p[0], p[1])); g.lineTo(x + t * .02, y); g.lineTo(x - t * .02, y); cote(-1).reverse().forEach(p => g.lineTo(p[0], p[1])); g.closePath(); g.fill();
    };
    const loin = crete(.40, .06), milieu = crete(.53, .038), pres = crete(.77, .03), pris = [], lampes = [];
    terre(loin, .40, "#8b99b2", "#a3b1c8");
    { const x = entre(.1, .9) * monde, y = loin(x), t = 250; g.strokeStyle = "#6d7a93"; g.lineWidth = 3; g.beginPath(); g.moveTo(x - 18, y + 8); g.lineTo(x, y - t); g.lineTo(x + 18, y + 8); for (let i = 1; i < 9; i++) { const f = i / 9, l = 18 * (1 - f); g.moveTo(x - l, y - t * f); g.lineTo(x + l, y - t * f); } g.stroke(); }
    brume(H * .5, .5);
    terre(milieu, .53, "#71809a", "#626f86");
    // pris : ce qui est planté là, [x, haut, bas, demi-largeur]
    for (let i = 0; i < fois(15); i++) { const x = entre(0, monde), v = Math.round(entre(66, 82)), y = milieu(x) + entre(4, 46), t = entre(110, 230); sapin(x, y, t, "rgb(" + (v - 4) + "," + (v + 8) + "," + (v + 28) + ")"); pris.push([x, y - t, y, t * .26]); }
    for (let b = 0; b < fois(1); b++) { // Une base en pierre, avec parfois une fenêtre allumée qui attire l'œil
      const x = b * W + entre(.1, .66) * W, a = 92, y = milieu(x + a) + 105, tours = [[0, 1], [1, 2], [2, 1]].slice(0, r() < .5 ? 2 : 3);
      tours.forEach(([i, h]) => { for (let e = 0; e < h; e++) { g.fillStyle = (i + e) % 2 ? "#4a5468" : "#505b70"; g.fillRect(x + i * a, y - (e + 1) * a, a - 3, a - 3); } g.fillStyle = "#3e4757"; g.fillRect(x + i * a - 5, y - h * a - 12, a + 8, 14); pris.push([x + i * a + a / 2, y - h * a - 12, y, a / 2 + 8]); });
      g.fillStyle = "#39414f"; g.fillRect(x + 28, y - 66, 36, 63);
      if (niveau > 1 || r() < .3) lampes.push([x + a * 1.5, y - a * 1.5]);
    }
    // Des souches et des poteaux qui trompent
    for (let i = 0; i < fois(2 + niveau); i++) { const x = entre(0, monde), y = milieu(x) + entre(60, 330), h = entre(40, 84); g.fillStyle = "#4b566a"; g.beginPath(); g.moveTo(x - 13, y); g.lineTo(x - 9, y - h); g.lineTo(x + 8, y - h * entre(.8, 1)); g.lineTo(x + 15, y); g.fill(); pris.push([x, y - h, y, 16]); }
    g = devant;
    brume(H * .76, .22);
    if (ciel === "brouillard") { brume(H * .6, .5); brume(H * .69, .45); }
    terre(pres, .77, "#4a5565", "#39424f");
    for (let i = 0; i < fois(8); i++) {
      const p = entre(0, monde);
      if (i < fois(3)) { const y = pres(p) + entre(16, 80), t = entre(300, 480); sapin(p, y, t, "#2f3742"); pris.push([p, y - t, y, t * .26]); }
      else { const m = entre(30, 66), s = pres(p); g.fillStyle = "#343c48"; g.beginPath(); g.moveTo(p - m * 1.4, s + m * 1.5); g.quadraticCurveTo(p - m * 1.1, s + m * .2, p - m * .3, s + m * .1); g.quadraticCurveTo(p + m, s - m * .1, p + m * 1.5, s + m * 1.5); g.fill(); pris.push([p, s, s + m * 1.5, m * 1.5]); }
    }
    g.fillStyle = "#232932"; g.beginPath(); for (let p = -6; p < monde + 6; p += entre(4, 10)) { const h = entre(26, 84), l = entre(-14, 14); g.moveTo(p - 4, H); g.lineTo(p + 4, H); g.lineTo(p + l, H - h); } g.fill();
    return { r, entre, k, fond, devant, milieu, pres, pris, lampes, teinte: TEINTES[Math.floor(r() * TEINTES.length)].map(t => t * NUITS[niveau].jour) };
  }
  // Comme un jeu la montre de nuit : presque noir, avec un léger grain pour que les tons sombres ne fassent pas de bandes
  function assombrir(g, teinte, graine) {
    const im = g.getImageData(0, 0, g.canvas.width, g.canvas.height), px = im.data;
    let s = graine | 1;
    for (let i = 0; i < px.length; i += 4) { if (!px[i + 3]) continue; s ^= s << 13; s ^= s >>> 17; s ^= s << 5; const grain = (s >>> 0) / 4294967296 * 1.8 - .4; for (let j = 0; j < 3; j++) px[i + j] = px[i + j] * teinte[j] + grain; }
    g.putImageData(im, 0, 0);
    return px;
  }
  function allumer(g, lampes) { lampes.forEach(([lx, ly]) => { g.globalCompositeOperation = "lighter"; const d = g.createRadialGradient(lx, ly, 4, lx, ly, 170); [.34, .2, .105, .045, .012, 0].forEach((f, i) => d.addColorStop(i / 5, "rgba(255,172,82," + f + ")")); g.fillStyle = d; g.fillRect(lx - 170, ly - 170, 340, 340); g.fillStyle = "rgba(255,196,110,.8)"; g.fillRect(lx - 15, ly - 17, 30, 32); g.globalCompositeOperation = "source-over"; }); }
  // marche : les jambes d'un marcheur bougent avec cette phase ; gros : épaisseur des traits
  function silhouette(g, pose, x, y, sens, haut, couleur, marche, gros) {
    let traits = POSES[pose];
    if (marche !== undefined) traits = traits.map((m, i) => { if (i !== 1 && i !== 2) return m; const [hx, hy] = m[0][0], p = marche + i * Math.PI, a = Math.sin(p) * .5, b = a - .55 * Math.max(0, Math.cos(p)), gx = hx + .22 * Math.sin(a), gy = hy + .22 * Math.cos(a); return [[m[0][0], [gx, gy], [gx + .22 * Math.sin(b), gy + .22 * Math.cos(b)]], m[1]]; });
    g.save(); g.translate(x, y); g.scale(sens * haut, haut); g.strokeStyle = couleur; g.lineCap = g.lineJoin = "round";
    traits.forEach(m => { g.lineWidth = m[1] * (gros || 1); g.beginPath(); m[0].forEach((p, i) => i ? g.lineTo(p[0], p[1]) : g.moveTo(p[0], p[1])); g.stroke(); });
    g.restore();
  }

  // ----- La nuit du Nouvel An : une fusée monte, éclate et éclaire tout -----
  const MONTEE = .9, COULEURS = ["255,200,87", "94,200,255", "255,110,190", "120,235,150", "200,160,255", "255,130,90"];
  const fusee = (r, t, x0) => ({ t, x: x0 + (.12 + .76 * r()) * W, y: (.19 + .11 * r()) * H, r: 200 + 130 * r(), c: COULEURS[Math.floor(r() * COULEURS.length)] });
  function feux(g, fusees, t) {
    g.save(); g.globalCompositeOperation = "lighter"; g.lineCap = "round";
    fusees.forEach(f => {
      const p = t - f.t - MONTEE;
      if (p < 0) { const y = H * .46 + (f.y - H * .46) * (1 - (p / MONTEE) ** 2); g.strokeStyle = "rgba(255,225,170,.7)"; g.lineWidth = 5; g.beginPath(); g.moveTo(f.x, y); g.lineTo(f.x, y - 90 * p / MONTEE); g.stroke(); return; }
      if (p > 2) return;
      const vie = 1 - p / 2, halo = g.createRadialGradient(f.x, f.y, 0, f.x, f.y, 900); halo.addColorStop(0, "rgba(" + f.c + "," + .42 * vie * vie + ")"); halo.addColorStop(1, "rgba(" + f.c + ",0)"); g.fillStyle = halo; g.fillRect(f.x - 900, f.y - 900, 1800, 1800);
      const loin = q => 1 - Math.exp(-3.4 * Math.max(0, q));
      g.globalCompositeOperation = "source-over"; g.strokeStyle = "rgba(" + f.c + "," + vie + ")"; g.lineWidth = 2 + 5 * vie; g.beginPath();
      for (let i = 0; i < 48; i++) { const a = i * 2.39996, l = f.r * (.35 + .65 * (i % 12) / 11); [p, p - .13].forEach((q, n) => g[n ? "lineTo" : "moveTo"](f.x + Math.cos(a) * l * loin(q), f.y + Math.sin(a) * l * loin(q) + 45 * q * q)); }
      g.stroke(); g.globalCompositeOperation = "lighter";
    });
    g.restore();
  }

  // Une nuit figée, avec un seul joueur : l'accueil, le avant / après et la vidéo
  function nuit(graine, niveau, largeur, bords, force) {
    const d = decor(graine, niveau, largeur, W, ""), { r, entre, k, milieu, pres, pris } = d, n = NUITS[niveau];
    // Le joueur : sur la colline ou juste devant, jamais caché
    const proche = !bords && r() < .35, q = proche ? pres : milieu, haut = n.haut * (proche ? 1.2 : 1), pose = Math.floor(r() * 3), sens = r() < .5 ? 1 : -1;
    const gene = () => pris.some(p => Math.abs(p[0] - x) < haut * .5 + p[3] && p[2] > y - haut * 1.12 && p[1] < y + 6);
    let x = 0, y = 0;
    for (let i = 0; i < 400; i++) {
      x = entre(bords ? bords[0] : .1, bords ? bords[1] : .9) * W;
      const de = q(x) + haut * 1.05, a = Math.min(bords ? bords[2] * H : H, proche ? .95 * H : pres(x) - 16);
      y = de < a ? entre(de, a) : de;
      if (de < a && !gene()) break;
    }
    const g = toile(largeur, Math.round(H * k), true), c = g.canvas, joueur = couleur => { g.save(); g.scale(k, k); silhouette(g, pose, x, y, sens, haut, couleur); g.restore(); };
    g.drawImage(d.fond.canvas, 0, 0); if (!proche) joueur("#353d4b");
    g.drawImage(d.devant.canvas, 0, 0); if (proche) joueur("#1f242d");
    assombrir(g, d.teinte, graine); g.scale(k, k); allumer(g, d.lampes);
    return { sombre: c, clair: eclairer(c, courbe(c, force || .5)), gene: gene(), x, y: y - haut * (pose === 2 ? .36 : .5), rayon: haut * .72 };
  }

  // Vision auto de VX Optic, mêmes formules que l'appli (Auto.h et Filter.h). À 50 % : ce que tout compte gratuit peut régler
  function courbe(source, force) {
    const d = source.getContext("2d").getImageData(0, 0, source.width, source.height).data, L = source.width * 4, niveaux = new Uint32Array(256); let tout = 0;
    for (let i = 0; i < 18; i++) for (let p = Math.floor(source.height * (.1 + .8 * (i + .5) / 18)) * L, fin = p + L; p < fin; p += 4) { niveaux[(54 * d[p] + 183 * d[p + 1] + 19 * d[p + 2]) >> 8]++; tout++; }
    let somme = 0, moyen = -1, fort = 255;
    for (let i = 0; i < 256; i++) { somme += niveaux[i]; if (moyen < 0 && somme * 2 >= tout) moyen = i; if (somme * 100 >= tout * 85) { fort = i; break; } }
    const f = (moyen >= 72 ? 0 : doux(Math.log2(80 / (moyen + 8)) / 2.5) * (1 - .6 * doux((fort - 120) / 100))) * force;
    return Uint8ClampedArray.from({ length: 256 }, (_, i) => { let x = i / 255; x += .6 * f * x * (1 - x) ** 2; x += 2 * f * x * (1 - x) ** 4; return Math.round(255 * Math.min(1, x) ** (1 / (1 + .25 * f))); });
  }
  function eclairer(source, table) {
    const g = toile(source.width, source.height), px = source.getContext("2d").getImageData(0, 0, source.width, source.height), d = px.data;
    for (let i = 0; i < d.length; i += 4) { d[i] = table[d[i]]; d[i + 1] = table[d[i + 1]]; d[i + 2] = table[d[i + 2]]; }
    g.putImageData(px, 0, 0);
    return g.canvas;
  }

  // ----- Le son : tout est fabriqué ici, aucun fichier -----
  let contexte;
  const son = () => { contexte = contexte || new (window.AudioContext || window.webkitAudioContext)(); if (contexte.state === "suspended") contexte.resume(); return contexte; };
  const souffles = new WeakMap();
  function souffle(c) { if (!souffles.has(c)) { const b = c.createBuffer(1, c.sampleRate * 2, c.sampleRate), d = b.getChannelData(0), r = hasard(7); for (let i = 0; i < d.length; i++) d[i] = r() * 2 - 1; souffles.set(c, b); } return souffles.get(c); }
  function bruit(c, vers, quand, duree, type, hz, q, force, monte) {
    const s = c.createBufferSource(), f = c.createBiquadFilter(), g = c.createGain();
    s.buffer = souffle(c); s.loop = true; f.type = type; f.frequency.value = hz; f.Q.value = q;
    g.gain.setValueAtTime(.0001, quand); g.gain.exponentialRampToValueAtTime(force, quand + (monte || .004)); g.gain.exponentialRampToValueAtTime(.0001, quand + duree);
    s.connect(f).connect(g).connect(vers); s.start(quand, (quand * 7.3) % 1.7); s.stop(quand + duree + .02);
    return s;
  }
  function note(c, vers, quand, duree, hz, force, type) { const o = c.createOscillator(), g = c.createGain(); o.type = type || "sine"; o.frequency.setValueAtTime(hz, quand); g.gain.setValueAtTime(.0001, quand); g.gain.exponentialRampToValueAtTime(force, quand + .008); g.gain.exponentialRampToValueAtTime(.0001, quand + duree); o.connect(g).connect(vers); o.start(quand); o.stop(quand + duree + .02); return o; }
  // Un pas sur du gravier, à cet angle (0 devant, + à droite) et à cette distance
  function foulee(c, vers, angle, loin, quand, r) {
    const a = angle * Math.PI / 180, p = c.createPanner();
    p.panningModel = "HRTF"; p.refDistance = 4; p.setPosition(Math.sin(a) * loin, 0, -Math.cos(a) * loin); p.connect(vers);
    return [bruit(c, p, quand, .11, "bandpass", 190 + r() * 40, 1.1, 1.5), bruit(c, p, quand + .012, .13, "bandpass", 2300 + r() * 900, .8, .62), bruit(c, p, quand + .07, .09, "bandpass", 3600 + r() * 900, 1, .3)];
  }
  const PAS_DUREE = 3.4;
  // Quelqu'un approche à cet angle, dans le vent et les explosions au loin
  function pas(c, vers, graine, angle, niveau, quand) {
    const r = hasard(graine), t0 = (quand === undefined ? c.currentTime : quand) + .12, joues = [], fort = c.createGain();
    fort.gain.value = 2.2; fort.connect(vers); vers = fort;
    joues.push(bruit(c, vers, t0, PAS_DUREE, "lowpass", 260, .4, .05 + .045 * niveau, .5));
    for (let i = 0; i < niveau; i++) { const p = c.createStereoPanner(); p.pan.value = r() * 1.6 - .8; p.connect(vers); joues.push(bruit(c, p, t0 + .5 + r() * 2, .9, "lowpass", 130, .7, .3 + .1 * niveau, .012)); }
    for (let i = 0; i < 7; i++) joues.push(...foulee(c, vers, angle, 9 - i * .6, t0 + .25 + i * .41 + r() * .03, r));
    return () => joues.forEach(s => { try { s.stop(); } catch (e) { /* déjà finie */ } });
  }
  // « Entendre les pas » de Visxeur Audio : les mêmes 13 bandes que l'appli (GameSound.h)
  function egaliseur(c, vers) {
    const hz = [10, 21, 42, 83, 166, 333, 577, 1000, 2000, 4000, 8000, 16000, 20000], db = [-10, -10, -9, -7, -2, 1, 0, 1, 5, 5, 1, -2, -4], entree = c.createGain();
    entree.gain.value = 10 ** (-7 / 20);
    hz.reduce((avant, f, i) => { const b = c.createBiquadFilter(); b.type = "peaking"; b.frequency.value = f; b.Q.value = 1; b.gain.value = db[i]; avant.connect(b); return b; }, entree).connect(vers);
    return entree;
  }
  const trouve = c => { note(c, c.destination, c.currentTime, .16, 660, .16); note(c, c.destination, c.currentTime + .08, .3, 990, .16); };
  const perdu = c => note(c, c.destination, c.currentTime, .4, 150, .22, "triangle");

  // ----- L'affichage -----
  const scene = $("#scene"), sombre = $("#sombre"), clair = $("#clair"), barres = $("#barres"), dit = $("#dit"), cercle = $("#cercle");
  const poser = (toile, source) => { toile.width = source.width; toile.height = source.height; toile.getContext("2d").drawImage(source, 0, 0); };
  function montrer(n) { clair.classList.remove("montre"); cercle.hidden = true; dit.textContent = ""; poser(sombre, n.sombre); poser(clair, n.clair); void clair.offsetWidth; }
  function reveler(n, gagne) { clair.classList.add("montre"); cercle.className = gagne ? "" : "non"; cercle.style.cssText = "left:" + n.x / W * 100 + "%;top:" + n.y / H * 100 + "%;width:" + n.rayon * 2.4 / W * 100 + "%;aspect-ratio:1"; cercle.hidden = false; }
  const attendre = ms => new Promise(f => setTimeout(f, ms));
  const remplir = (i, p) => barres.children[i].style.setProperty("--p", p);
  function preparerBarres() { barres.innerHTML = "<i></i>".repeat(5); barres.hidden = false; }
  async function annoncer(texte) { const t = $("#titre-manche"); t.textContent = texte; t.hidden = false; await attendre(750); t.hidden = true; }
  const LARGEUR = Math.min(1080, Math.max(540, Math.round(scene.clientWidth * Math.min(2, window.devicePixelRatio || 1))));

  // Une image de fond pour l'accueil : la lumière passe et montre quelqu'un, puis la nuit revient
  let vitrine = 0;
  function accueillir() {
    const n = nuit(graineDuJour * 31 + 7, 1, LARGEUR, [.2, .8, .66]);
    montrer(n); clair.classList.add("montre");
    if (matchMedia("(prefers-reduced-motion:reduce)").matches) return;
    let allume = false;
    clair.classList.remove("montre");
    if (R.fete) {
      const debut = performance.now(), r = hasard(7), k = sombre.width / W; let f = [fusee(r, .3, 0)], finLueur = 0;
      const peindre = (toile, source, t) => { const g = toile.getContext("2d"); g.setTransform(1, 0, 0, 1, 0, 0); g.drawImage(source, 0, 0); g.scale(k, k); feux(g, f, t); };
      vitrine = setInterval(() => {
        const t = (performance.now() - debut) / 1000, d = f[f.length - 1];
        if (!d.vu && t > d.t + MONTEE) { d.vu = true; reveler(n, true); finLueur = t + .9; }
        if (finLueur && t > finLueur) { finLueur = 0; clair.classList.remove("montre"); cercle.hidden = true; }
        if (t > d.t + 2.4) { f = f.slice(-1); f.push(fusee(r, t, 0)); }
        peindre(sombre, n.sombre, t); peindre(clair, n.clair, t);
      }, 33);
      return;
    }
    vitrine = setInterval(() => { allume = !allume; if (allume) { reveler(n, true); } else { clair.classList.remove("montre"); cercle.hidden = true; } }, 2100);
  }

  // ----- Jeu 1 : tenir jusqu'à l'aube -----
  const MONDE = 2600, NET = Math.min(800, LARGEUR), SOURIS = matchMedia("(hover:hover) and (pointer:fine)").matches;
  // Les ennemis : r rôdeur, b casque lourd (la tête ou deux balles), s sniper, f fonceur. Puis : potes, secondes avant leur tir, combien à la fois
  const SOIRS = [
    { nom: "Ils te cherchent", dit: "Quand l'un d'eux s'arrête, il te vise. Tire avant lui.", ciel: "", troupe: "rr", potes: 0, vise: 5.5, ensemble: 1 },
    { nom: "Brouillard", dit: "Écoute leurs pas. Les traits blancs en haut montrent d'où ils viennent.", ciel: "brouillard", troupe: "rrr", potes: 0, vise: 4.5, ensemble: 2 },
    { nom: "Pluie", dit: "Elle couvre leurs pas. Lampe verte : c'est un pote, ne tire pas. Casque lourd : la tête, ou deux balles.", ciel: "pluie", troupe: "rrbr", potes: 1, vise: 4, ensemble: 3 },
    { nom: "Orage", dit: "Un sniper ne bouge pas. Guette le reflet de sa lunette et profite des éclairs.", ciel: "orage", troupe: "srrbs", potes: 1, vise: 3.6, ensemble: 3 },
    { nom: "Sans lune", dit: "C'est le raid. Certains foncent sur toi : garde des balles.", ciel: "noir", troupe: "rfsrbfr", potes: 2, vise: 3.2, ensemble: 4 },
  ];
  function soiree(n, r) {
    if (SOIRS[n]) return SOIRS[n];
    const troupe = Array.from({ length: Math.min(14, n + 3) }, () => "rrbsf"[Math.floor(r() * 5)]).join("");
    return { nom: "Toujours pas d'aube", dit: troupe.length + " ennemis, et ils visent plus vite.", ciel: SOIRS[1 + Math.floor(r() * 4)].ciel, troupe, potes: 2, vise: Math.max(2.2, 3.2 - .12 * (n - 4)), ensemble: Math.min(6, 4 + (n - 4 >> 1)) };
  }
  // Un bonus au choix entre deux nuits ; true : on peut le reprendre
  const BONUS = {
    chargeur: ["Grand chargeur", "3 balles de plus", true, j => { j.chargeur += 3; }],
    batterie: ["Grosse batterie", "3 secondes de Vision en plus", true, j => { j.batterieMax += 3; }],
    gilet: ["Gilet", "Une vie de plus", true, j => { j.vies++; }],
    main: ["Main rapide", "Recharge deux fois plus vite", false, j => { j.recharge = .8; }],
    calme: ["Sang-froid", "Ils visent plus longtemps avant de tirer", false, j => { j.calme = 1.3; }],
    perce: ["Balles perforantes", "Tes tirs traversent les arbres", false, j => { j.perce = true; }],
    lynx: ["Œil de lynx", "Chaque tête rend une balle et 1 seconde de Vision", false, j => { j.lynx = true; }],
  };
  const points = n => n.toLocaleString("fr-FR");

  function preparer(graine, n, ciel) {
    const d = decor(graine, Math.min(4, n), NET, MONDE, ciel), l = d.devant.canvas.width;
    assombrir(d.fond, d.teinte, graine); allumer(d.fond, d.lampes);
    const px = assombrir(d.devant, d.teinte, graine + 1), plein = new Uint8Array(px.length / 4), table = courbe(d.fond.canvas, 1);
    for (let i = 0; i < plein.length; i++) plein[i] = px[i * 4 + 3];
    const copie = g => { const c = toile(l, g.canvas.height); c.drawImage(g.canvas, 0, 0); return c.canvas; };
    const couches = { fond: [copie(d.fond), eclairer(d.fond.canvas, table)], devant: [copie(d.devant), eclairer(d.devant.canvas, table)] };
    d.fond.canvas.width = d.devant.canvas.width = 0;  // iPhone : une toile gardée compte dans la mémoire permise
    const nuance = b => { const s = b.map((v, i) => v * d.teinte[i] + .5); return lumiere => "rgb(" + s.map(v => v + (table[Math.round(v)] - v) * lumiere).join(",") + ")"; };
    return Object.assign(d, { couches, k: d.k, cache: (x, y) => plein[Math.floor(y * d.k) * l + Math.floor(x * d.k)] > 200, corps: nuance([53, 61, 75]), corpsPres: nuance([31, 36, 45]) });
  }

  // Le carton avant chaque nuit : la règle nouvelle et le bonus au choix. Rend la nuit prête à jouer
  function annoncerNuit(n, soir, j, r, graine) {
    return new Promise(fini => {
      const el = $("#carte"), libres = Object.keys(BONUS).filter(b => BONUS[b][2] || !j.bonus.includes(b)), choix = [];
      const limite = j.duel && (n ? performance.now() + 9000 : j.duel.depart);
      while (n && choix.length < 3) choix.push(libres.splice(Math.floor(r() * libres.length), 1)[0]);
      const gestes = SOURIS ? [["Souris", "regarder autour"], ["Clic", "tirer"], ["Clic droit", "lunette"], ["Espace", "Vision"], ["R", "recharger"]] : [["Glisse", "regarder autour"], ["Touche", "tirer"], ["Reste appuyé", "lunette, lâche pour tirer"], ["Bouton Vision", "éclairer, garde-le appuyé"]];
      el.innerHTML = "<small>Nuit " + (n + 1) + (j.sansFin ? "" : " sur 5") + "</small><h2>" + soir.nom + "</h2><p>" + soir.dit + (R.fete && !n ? " Ce soir, chaque feu d'artifice éclaire tes ennemis : profites-en." : "") + "</p>" +
        (n ? "<p><b>Choisis un bonus</b> <b id=\"compte\"></b></p>" + choix.map(b => '<button class="b bonus" data-b="' + b + '"><b>' + BONUS[b][0] + "</b><span>" + BONUS[b][1] + "</span></button>").join("")
          : "<dl>" + gestes.map(x => "<dt>" + x[0] + "</dt><dd>" + x[1] + "</dd>").join("") + '</dl><button class="b fort" id="compte">C\'est parti</button>');
      el.hidden = false; $("#hud").hidden = true;
      const pret = attendre(40).then(() => { const s = preparer(graine, n, soir.ciel), g = sombre.getContext("2d"); sombre.width = NET; sombre.height = Math.round(H * s.k); [s.couches.fond[0], s.couches.devant[0]].forEach(c => g.drawImage(c, (MONDE - W) / 2 * s.k, 0, NET, sombre.height, 0, 0, NET, sombre.height)); return s; });
      let choisi = false;
      const boutons = el.querySelectorAll("button"), choisir = b => { if (choisi) return; choisi = true; if (b.dataset.b) { j.bonus.push(b.dataset.b); BONUS[b.dataset.b][3](j); } boutons.forEach(x => { x.disabled = true; }); pret.then(s => { el.hidden = true; fini(s); }); };
      boutons.forEach(b => { b.onclick = () => choisir(b); });
      if (limite) { // en duel, l'autre n'attend pas : départ ensemble, puis 9 secondes pour choisir
        if (!n) boutons[0].disabled = true;
        (function compter() { const reste = Math.ceil((limite - performance.now()) / 1000); if (choisi) return; if (reste <= 0) return choisir(boutons[0]); $("#compte").textContent = n ? reste : "Départ dans " + reste; setTimeout(compter, 100); })();
      }
    });
  }

  // Une nuit : rend { survecu, degats }
  function passerNuit(j, soir, s, r) {
    const c = son(), g = sombre.getContext("2d"), k = sombre.width / W, { milieu, pres, couches, cache } = s, pluie = soir.ciel === "pluie" || soir.ciel === "orage", calme = matchMedia("(prefers-reduced-motion:reduce)").matches;
    const sortie = c.createDynamicsCompressor(); sortie.connect(c.destination);
    const ambiance = [bruit(c, sortie, c.currentTime, 900, "lowpass", 260, .4, .06, .5)];
    if (pluie) ambiance.push(bruit(c, sortie, c.currentTime, 900, "highpass", 1700, .3, .05, .5));
    const gens = [], textes = [], traits = [], impacts = [], hf = hasard(graineDuJour * 10 + j.nuit);  // les mêmes fusées pour tout le monde
    let fusees = [], feu = R.fete ? 1 : Infinity;
    let t = 0, cam = (MONDE - W) / 2, vers = cam, vision = 0, eclair = 0, lueur = 0, secousse = 0, rouge = 0, abri = 0, recharge = 0, prochain = .6, renfort = 1, orage = 3, fin = 0, degats = 0, mort = false, appui = false, lunette = null, avant = 0, battement = 0;
    j.balles = j.chargeur; j.batterie = j.batterieMax;

    // ----- Les gens -----
    const sol = (x, f) => { const a = milieu(x) + 40; return a + (Math.max(a, pres(x) - 16) - a) * f; };
    const vivant = e => !e.mort && !e.parti, ennemis = () => gens.filter(e => e.type !== "p" && vivant(e));
    // Un endroit d'où viser : jamais caché par ce qui passe devant
    function poste(haut, pres_) {
      let p;
      for (let i = 0; i < 300; i++) {
        const x = pres_ === undefined ? 90 + r() * (MONDE - 180) : Math.min(MONDE - 90, Math.max(90, pres_ + (r() < .5 ? -1 : 1) * (260 + r() * 420))), f = .15 + r() * .85, y = sol(x, f);
        p = { x, f };
        if (pres(x) - 16 - milieu(x) > haut * 1.1 && y - haut > milieu(x) - haut * .5 && ![.15, .5, .9].some(m => cache(x, y - haut * m) || cache(x + haut * .2, y - haut * m) || cache(x - haut * .2, y - haut * m))) break;
      }
      return p;
    }
    const nouveau = type => {
      const haut = NUITS[Math.min(4, j.nuit)].haut * (type === "s" ? .85 : 1), a = poste(haut), e = { type, haut, pv: type === "b" ? 2 : 1, x: a.x, f: a.f, postes: [a], i: 0, etat: "marche", t: 0, age: 0, phase: r() * 6, sens: 1, v: 105 + 9 * j.nuit, tangue: r() * 6 };
      for (let i = 0; i < 4; i++) e.postes.push(poste(haut, e.postes[i].x));
      if (type === "s") e.etat = "vise"; else if (type === "f") { e.f = 0; e.x0 = Math.min(MONDE - 300, Math.max(300, a.x)); } else { const b = poste(haut, a.x); e.x = b.x; e.f = b.f; }
      return e;
    }, attente = Array.from(soir.troupe, nouveau), duel = j.duel;
    for (let i = 0; i < soir.potes; i++) { const g_ = r() < .5; gens.push({ type: "p", haut: NUITS[Math.min(4, j.nuit)].haut, pv: 1, x: g_ ? -60 : MONDE + 60, f: .3 + r() * .5, postes: [{ x: g_ ? MONDE + 80 : -80, f: .3 + r() * .5 }], i: 0, etat: "marche", t: 0, age: -(4 + 7 * i + r() * 3), phase: 0, sens: 1, v: 150 }); }

    const angle = x => Math.max(-90, Math.min(90, (x - cam - W / 2) / W * 80));
    const cote = x => { const p = c.createStereoPanner(); p.pan.value = angle(x) / 90; p.connect(sortie); return p; };
    function marcher(e, dt, cadence) {
      const p = Math.floor(e.phase / Math.PI); e.phase += dt * cadence * Math.PI;
      if (Math.floor(e.phase / Math.PI) === p) return;
      const course = e.type === "f";
      foulee(c, sortie, angle(e.x), pluie ? 14 : course ? Math.max(2, 8 - e.t * 1.2) : 8 - 3 * e.f, c.currentTime, Math.random);
      if (!pluie) traits.push({ x: e.x, t, c: "#fff" });
    }
    function blesser(x) {
      traits.push({ x, t, c: "#ff6b6b", long: true });
      if (abri > 0 || mort || fin) return;
      abri = 1.6; degats++; j.vies--; j.combo = 0; rouge = secousse = 1;
      note(c, sortie, c.currentTime, .5, 70, .6); if (navigator.vibrate) navigator.vibrate(90);
      if (j.vies <= 0) { mort = true; fin = t + 1.4; }
      if (duel) duel.dire();
    }
    function bouger(e, dt) {
      e.age += dt; if (e.age < 0) return;
      e.t += dt; if (!vivant(e)) return;
      if (e.type === "f") {
        const p = e.t / 5.4; e.x = e.x0 + Math.sin(e.tangue + e.t * 2.3) * 150; e.y = sol(e.x, 0) + 30 + (H * .93 - sol(e.x, 0)) * p * p; e.h = e.haut * (.9 + 2.1 * p * p); e.devant = e.y > pres(e.x) + 10;
        marcher(e, dt, 2.9); if (p >= 1) { e.parti = true; blesser(e.x); }
        return;
      }
      if (e.etat === "marche") {
        const q = e.postes[e.i], d = q.x - e.x, a = e.v * dt; e.sens = d < 0 ? -1 : 1;
        if (Math.abs(d) > a) { e.f += (q.f - e.f) * a / Math.abs(d); e.x += e.sens * a; marcher(e, dt, 1.7); }
        else if (e.type === "p") e.parti = true;
        else { e.x = q.x; e.f = q.f; e.etat = "vise"; e.t = 0; const p = cote(e.x); bruit(c, p, c.currentTime, .05, "bandpass", 2400, 3, .5); bruit(c, p, c.currentTime + .11, .06, "bandpass", 1700, 3, .5); }
      } else if (e.etat === "vise") {
        if (e.t > soir.vise * j.calme * (e.type === "s" ? 1.35 : 1)) {
          e.etat = "tire"; e.t = 0; const p = cote(e.x);
          bruit(c, p, c.currentTime, .22, "lowpass", 2600, .5, .9); bruit(c, p, c.currentTime + .05, 1.1, "lowpass", 500, .5, .35, .03); note(c, p, c.currentTime, .16, 85, .6);
          blesser(e.x);
        }
      } else if (e.t > .8) { e.t = 0; if (e.type === "s") e.etat = "vise"; else { e.i = (e.i + 1) % e.postes.length; e.etat = "marche"; } }
      e.y = sol(e.x, e.f); e.h = e.haut * (.9 + .35 * e.f);
    }
    const pose = e => e.etat === "marche" ? 1 : e.type === "s" ? 2 : 0;
    const tete = e => pose(e) === 2 ? [e.x + e.sens * .06 * e.h, e.y - .655 * e.h] : [e.x + e.sens * .03 * e.h, e.y - .918 * e.h], canon = e => pose(e) === 2 ? [e.x + e.sens * .46 * e.h, e.y - .5 * e.h] : [e.x + e.sens * .44 * e.h, e.y - .765 * e.h];

    // ----- Le joueur -----
    function recharger() { if (recharge > 0 || j.balles >= j.chargeur || fin) return; recharge = j.recharge; bruit(c, sortie, c.currentTime, .07, "bandpass", 1500, 2, .5); bruit(c, sortie, c.currentTime + j.recharge - .12, .06, "bandpass", 2300, 2, .6); }
    function tirer(x, y, marge) {
      if (fin || recharge > 0) return;
      if (!j.balles) return recharger();
      j.balles--; j.tirs++; lueur = .45;
      bruit(c, sortie, c.currentTime, .16, "lowpass", 3200, .4, .5); note(c, sortie, c.currentTime, .12, 110, .5);
      let texte = "", couleur = "#fff";
      const e = gens.filter(e => vivant(e) && e.age > 0 && !e.fuit).sort((a, b) => b.h - a.h).find(e => { const [tx, ty] = tete(e); e.enTete = Math.hypot(x - tx, y - ty) < e.h * .085 + marge * .35; return e.enTete || (Math.abs(x - e.x) < e.h * .2 + marge && y > e.y - e.h * (pose(e) === 2 ? .75 : 1) - marge && y < e.y + marge); });
      if (e && !e.devant && !j.perce && cache(x, y) && cache(e.x, e.y - e.h * .5)) { texte = "Bloqué"; j.combo = 0; }
      else if (!e) { j.combo = 0; impacts.push({ x, y, t }); }
      else if (e.type === "p") { e.fuit = true; e.v *= 2.2; j.combo = 0; const perdus = Math.min(200, j.score); j.score -= perdus; j.erreurs++; texte = "C'est un pote ! −" + perdus; couleur = "#ff6b6b"; note(c, sortie, c.currentTime + .05, .35, 160, .3, "square"); }
      else {
        j.touches++; e.pv -= e.enTete ? 2 : 1;
        if (e.pv > 0) { e.t = Math.max(0, e.t - 1.2); texte = "Casque lourd"; note(c, sortie, c.currentTime + .03, .12, 1500, .2); }
        else {
          j.combo++; j.meilleur = Math.max(j.meilleur, j.combo); j.temps += e.age; j.tues++; if (e.enTete) j.tetes++;
          const gain = Math.round((100 + 100 * Math.max(0, 1 - e.age / 10)) * (e.enTete ? 2 : 1) * (1 + .1 * Math.min(10, j.combo - 1)) / 10) * 10;
          j.score += gain; e.mort = true; e.t = 0; texte = (e.enTete ? "Tête +" : "+") + gain; couleur = e.enTete ? "#ffc857" : "#5ee6a8";
          if (j.lynx && e.enTete) { j.balles++; j.batterie = Math.min(j.batterieMax, j.batterie + 1); }
          if (duel && j.combo % 3 === 0) { duel.envois++; duel.dire(); textes.push({ x: cam + W / 2, y: H * .3, t, texte: "Fonceur envoyé à ton pote", couleur: "#ff7ac0" }); }
          note(c, sortie, c.currentTime + .03, .16, e.enTete ? 990 : 660, .22); if (e.enTete) note(c, sortie, c.currentTime + .1, .3, 1480, .2);
        }
      }
      if (texte) textes.push({ x, y: y - 60, t, texte, couleur });
      if (!j.balles) recharger();
    }

    // ----- Les gestes : doigts, souris et clavier -----
    const doigts = new Map(), touches = {}, borne = x => Math.max(0, Math.min(MONDE - W, x)), menus = new AbortController(), ecoute = { signal: menus.signal };
    const lieu = e => { const b = scene.getBoundingClientRect(); return [(e.clientX - b.left) / b.width * W, (e.clientY - b.top) / b.height * H, W / b.width]; };
    const viser = (x, y, haut) => { lunette = { x: cam + x, y, ex: Math.max(270, Math.min(W - 270, x)), ey: Math.max(480, y - haut) }; };
    // Un deuxième bouton pressé pendant que le premier est tenu n'envoie qu'un pointermove
    const cliquer = e => { const [x, y, u] = lieu(e); if (e.button === 2) { if (e.buttons & 2) viser(x, y, 0); else lunette = null; } else if (e.button === 0 && e.buttons & 1) lunette ? tirer(lunette.x, lunette.y, 4) : tirer(cam + x, y, 8 * u); };
    scene.addEventListener("pointerdown", e => {
      if (e.target.closest("button")) return;
      if (e.pointerType === "mouse") return cliquer(e);
      const [x, y] = lieu(e);
      const d = { x, y, x0: x, y0: y, glisse: false }; doigts.set(e.pointerId, d); scene.setPointerCapture(e.pointerId);
      d.minuteur = setTimeout(() => { if (!d.glisse && !lunette) { d.lunette = true; viser(d.x, d.y, 330); } }, 230);
    }, ecoute);
    addEventListener("pointermove", e => {
      const [x, y, u] = lieu(e);
      if (e.pointerType === "mouse") { if (e.button >= 0) cliquer(e); if (lunette) { lunette.x += e.movementX * u * .4; lunette.y += e.movementY * u * .4; } else vers = borne((x / W - .08) / .84 * (MONDE - W)); return; }
      const d = doigts.get(e.pointerId); if (!d) return;
      if (d.lunette && lunette) { lunette.x += (x - d.x) * .45; lunette.y += (y - d.y) * .45; }
      else if (d.glisse || Math.hypot(x - d.x0, y - d.y0) > 9 * u) { d.glisse = true; cam = vers = borne(cam - (x - d.x) * 1.7); }
      d.x = x; d.y = y;
    }, ecoute);
    const lacher = e => {
      if (e.pointerType === "mouse") { if (e.button === 2) lunette = null; return; }
      const d = doigts.get(e.pointerId); if (!d) return;
      doigts.delete(e.pointerId); clearTimeout(d.minuteur);
      if (d.lunette) { if (lunette && e.type === "pointerup") tirer(lunette.x, lunette.y, 4); lunette = null; }
      else if (!d.glisse && e.type === "pointerup") tirer(cam + d.x, d.y, 18 * W / scene.clientWidth);
    };
    addEventListener("pointerup", lacher, ecoute); addEventListener("pointercancel", lacher, ecoute);
    scene.addEventListener("contextmenu", e => e.preventDefault(), ecoute);
    const bVision = $("#vision"), bBalles = $("#recharger");
    bVision.addEventListener("pointerdown", e => { appui = true; bVision.setPointerCapture(e.pointerId); }, ecoute);
    ["pointerup", "pointercancel"].forEach(x => bVision.addEventListener(x, () => { appui = false; }, ecoute));
    bBalles.addEventListener("click", recharger, ecoute);
    addEventListener("keydown", e => { if (e.key === " ") { appui = true; e.preventDefault(); } else if (e.key.toLowerCase() === "r" && !e.ctrlKey && !e.metaKey) recharger(); else touches[e.key] = true; }, ecoute);
    addEventListener("keyup", e => { if (e.key === " ") appui = false; delete touches[e.key]; }, ecoute);
    document.addEventListener("visibilitychange", () => { if (document.hidden) { appui = false; c.suspend(); } else c.resume(); }, ecoute);

    function lancer() {
      const f = fusee(hf, t, cam), p = cote(f.x); feu = t + 2.8 + 2 * hf(); fusees = fusees.filter(x => t < x.t + 3); fusees.push(f);
      note(c, p, c.currentTime, MONTEE, 700, .05).frequency.exponentialRampToValueAtTime(1900, c.currentTime + MONTEE);
      bruit(c, p, c.currentTime + MONTEE + .2, 1.3, "lowpass", 240, .6, .6, .01); for (let i = 0; i < 9; i++) bruit(c, p, c.currentTime + MONTEE + .5 + i * .09, .05, "highpass", 3200, .7, .09);
    }

    // ----- L'image -----
    function tableau(x0, l, lumiere) {
      const couche = p => { const s0 = x0 * s.k, s1 = l * s.k; g.drawImage(p[0], s0, 0, s1, p[0].height, x0, 0, l, H); if (lumiere > .01) { g.globalAlpha = lumiere; g.drawImage(p[1], s0, 0, s1, p[1].height, x0, 0, l, H); g.globalAlpha = 1; } };
      const personne = e => {
        if (e.age < 0 || (e.parti && !e.mort) || e.x < x0 - 200 || e.x > x0 + l + 200) return;
        const teinte = (e.devant ? s.corpsPres : s.corps)(lumiere);
        g.globalAlpha = Math.min(1, e.age / .7) * (e.mort ? Math.max(.55, 1 - e.t) : 1);
        if (e.mort) { g.save(); g.translate(e.x, e.y); g.rotate(-e.sens * Math.min(1, e.t / .35) ** 2 * 1.5); silhouette(g, 0, 0, 0, e.sens, e.h, teinte); g.restore(); }
        else silhouette(g, pose(e), e.x, e.y, e.sens, e.h, teinte, e.etat === "marche" ? e.phase : undefined, e.type === "b" ? 1.4 : 1);
        g.globalAlpha = 1; if (e.mort) return;
        const eclat = (x, y, taille, couleur) => { const d = g.createRadialGradient(x, y, 0, x, y, taille); d.addColorStop(0, couleur); d.addColorStop(1, "rgba(0,0,0,0)"); g.globalCompositeOperation = "lighter"; g.fillStyle = d; g.fillRect(x - taille, y - taille, taille * 2, taille * 2); g.globalCompositeOperation = "source-over"; };
        if (e.type === "p" && e.age % 1.5 < .75) eclat(...tete(e), 34, "rgba(94,230,120,.95)");
        if (e.etat === "tire" && e.t < .13) eclat(...canon(e), 190, "rgba(255,214,150,1)");
        // Le reflet de la lunette : le sniper tout le temps, les autres juste avant de tirer
        const reste = soir.vise * j.calme * (e.type === "s" ? 1.35 : 1) - e.t;
        if (e.etat === "vise" && (e.type === "s" || reste < 1.3) && e.t % 1.15 < .2) eclat(...canon(e), 40, "rgba(230,240,255,.95)");
      };
      couche(couches.fond); feux(g, fusees, t); gens.forEach(e => e.devant || personne(e)); couche(couches.devant); gens.forEach(e => e.devant && personne(e));
      impacts.forEach(i => { const p = (t - i.t) / .4; if (p < 1) { g.globalAlpha = (1 - p) * .5; g.fillStyle = "#c9d2e4"; g.beginPath(); g.arc(i.x, i.y, 8 + 26 * p, 0, 7); g.fill(); g.globalAlpha = 1; } });
    }
    function dessiner() {
      const lumiere = Math.max(vision, eclair, lueur), x0 = cam + (calme ? 0 : Math.sin(t * 70) * secousse * 14);
      g.setTransform(k, 0, 0, k, 0, 0); g.fillStyle = "#05060a"; g.fillRect(0, 0, W, H);
      g.save(); g.translate(-x0, 0); tableau(borne(x0), W, lumiere); g.restore();
      if (pluie) { g.strokeStyle = "rgba(190,205,230,.16)"; g.lineWidth = 2; g.beginPath(); for (let i = 0; i < 90; i++) { const x = (i * 397 + t * 260) % (W + 80) - 40, y = (i * 811 + t * (2300 + i % 7 * 90)) % (H + 120) - 120; g.moveTo(x, y); g.lineTo(x + 9, y + 74); } g.stroke(); }
      if (lunette) {
        const z = 2.7, R0 = 262, l = lunette, sx = l.x + Math.sin(t * 1.6) * 5, sy = l.y + Math.cos(t * 1.15) * 5, a = Math.max(0, sx - R0 / z), b = Math.min(MONDE, sx + R0 / z);
        g.save(); g.beginPath(); g.arc(l.ex, l.ey, R0, 0, 7); g.clip(); g.fillStyle = "#05060a"; g.fillRect(l.ex - R0, l.ey - R0, R0 * 2, R0 * 2);
        g.translate(l.ex, l.ey); g.scale(z, z); g.translate(-sx, -sy); if (b > a) tableau(a, b - a, Math.max(lumiere, .4)); g.restore();
        g.strokeStyle = "#dfe6f5"; g.lineWidth = 6; g.beginPath(); g.arc(l.ex, l.ey, R0, 0, 7); g.stroke();
        g.lineWidth = 2.5; g.beginPath(); g.moveTo(l.ex - R0, l.ey); g.lineTo(l.ex - 22, l.ey); g.moveTo(l.ex + 22, l.ey); g.lineTo(l.ex + R0, l.ey); g.moveTo(l.ex, l.ey - R0); g.lineTo(l.ex, l.ey - 22); g.moveTo(l.ex, l.ey + 22); g.lineTo(l.ex, l.ey + R0); g.stroke();
        g.fillStyle = "#ff6b6b"; g.beginPath(); g.arc(l.ex, l.ey, 4, 0, 7); g.fill();
      }
      textes.forEach(x => { const p = (t - x.t) / 1.1; if (p < 1) { g.globalAlpha = 1 - p * p; g.font = "800 46px Inter, system-ui, sans-serif"; g.textAlign = "center"; g.shadowColor = "#000"; g.shadowBlur = 16; g.fillStyle = x.couleur; g.fillText(x.texte, Math.max(220, Math.min(W - 220, x.x - cam)), x.y - 70 * p); g.shadowBlur = 0; g.globalAlpha = 1; } });
      // La boussole : tout le paysage, ce qu'on en voit, et d'où viennent les pas et les tirs
      const bx = 150, bl = W - 300, by = 226, ici = x => bx + Math.max(0, Math.min(1, x / MONDE)) * bl;
      g.lineCap = "round"; g.lineWidth = 7; g.strokeStyle = "rgba(255,255,255,.2)"; g.beginPath(); g.moveTo(bx, by); g.lineTo(bx + bl, by); g.stroke(); g.strokeStyle = "rgba(255,255,255,.75)"; g.beginPath(); g.moveTo(ici(cam), by); g.lineTo(ici(cam + W), by); g.stroke();
      traits.forEach(x => { const p = (t - x.t) / (x.long ? 2.4 : .7); if (p < 1) { g.globalAlpha = 1 - p; g.strokeStyle = x.c; g.lineWidth = x.long ? 12 : 6; g.beginPath(); g.moveTo(ici(x.x), by - (x.long ? 34 : 22)); g.lineTo(ici(x.x), by + (x.long ? 34 : 22)); g.stroke(); g.globalAlpha = 1; } });
      if (rouge > .01) { const d = g.createRadialGradient(W / 2, H / 2, H * .22, W / 2, H / 2, H * .62); d.addColorStop(0, "rgba(255,40,40,0)"); d.addColorStop(1, "rgba(255,40,40," + rouge * .75 + ")"); g.fillStyle = d; g.fillRect(0, 0, W, H); }
      if (mort) { g.fillStyle = "rgba(5,6,10," + Math.min(1, 1 - (fin - t) / 1.4) + ")"; g.fillRect(0, 0, W, H); }
    }
    const affiche = {}, ecrireHud = (q, v) => { if (affiche[q] !== v) { affiche[q] = v; $(q).innerHTML = v; } };
    function hud() {
      const n = attente.length + ennemis().length;
      if (duel) ecrireHud("#rival", duel.gagne ? "Ton pote est tombé" : "Ton pote " + points(duel.autre.score) + " · " + duel.autre.vies + (duel.autre.vies > 1 ? " vies" : " vie"));
      ecrireHud("#pts", points(j.score)); ecrireHud("#suite", j.combo > 1 ? "×" + virgule(1 + .1 * Math.min(10, j.combo - 1), 1) : "");
      ecrireHud("#reste", n + (n > 1 ? " ennemis" : " ennemi")); ecrireHud("#vies", j.vies > 4 ? j.vies + " <i></i>" : "<i></i>".repeat(Math.max(0, j.vies)) + '<i class="vide"></i>'.repeat(Math.max(0, 3 - j.vies)));
      ecrireHud("#balles", recharge > 0 ? "Recharge…" : "<i></i>".repeat(j.balles) + '<i class="vide"></i>'.repeat(Math.max(0, j.chargeur - j.balles)));
      const b = Math.round(j.batterie / j.batterieMax * 100); if (affiche.b !== b) { affiche.b = b; bVision.style.setProperty("--p", b / 100); bVision.classList.toggle("vide", b <= 0); }
    }
    $("#hud").hidden = false;

    return new Promise(fini => {
      requestAnimationFrame(function battre(maintenant) {
        const dt = Math.min(.05, avant ? (maintenant - avant) / 1000 : 0); avant = maintenant; t += dt;
        const lent = v => 1 - Math.exp(-dt * v);
        if (touches.ArrowLeft || touches.q || touches.a) vers = borne(vers - 1500 * dt); if (touches.ArrowRight || touches.d) vers = borne(vers + 1500 * dt);
        if (lunette) { lunette.x = Math.max(0, Math.min(MONDE, lunette.x)); lunette.y = Math.max(0, Math.min(H, lunette.y)); } else cam += (vers - cam) * lent(18);
        const voit = appui && j.batterie > 0 && !fin; if (voit) j.batterie = Math.max(0, j.batterie - dt);
        vision += ((voit ? 1 : 0) - vision) * lent(16); lueur *= 1 - lent(14); eclair *= 1 - lent(2.6); rouge *= 1 - lent(2.2); secousse *= 1 - lent(7); abri -= dt;
        if (recharge > 0 && (recharge -= dt) <= 0) j.balles = j.chargeur;
        if (soir.ciel === "orage" && t > orage && !fin) { orage = t + 4.5 + r() * 4; eclair = calme ? .4 : .9; bruit(c, sortie, c.currentTime + .7, 2.6, "lowpass", 150, .6, .7, .08); }
        if (t > feu && !fin) lancer();
        fusees.forEach(f => { if (!f.vu && t > f.t + MONTEE) { f.vu = true; eclair = Math.max(eclair, calme ? .4 : .85); } });
        if (j.vies === 1 && !fin && t > battement) { battement = t + .95; note(c, sortie, c.currentTime, .16, 52, .4); note(c, sortie, c.currentTime + .17, .16, 46, .28); }
        if (attente.length && t > prochain && ennemis().length < soir.ensemble) { gens.push(attente.shift()); prochain = t + .7 + r() * 1.2; }
        if (duel && duel.recus < duel.autre.envois && t > renfort && !fin) { duel.recus++; renfort = t + 1.5; const e = nouveau("f"); gens.push(e); traits.push({ x: e.x0, t, c: "#ff7ac0", long: true }); textes.push({ x: cam + W / 2, y: H * .36, t, texte: "Ton pote t'envoie un fonceur", couleur: "#ff7ac0" }); }
        if (duel && duel.gagne !== null && !fin) fin = t + 1.4;
        gens.forEach(e => bouger(e, dt));
        if (!fin && !attente.length && !ennemis().length) fin = t + 1.2;
        dessiner(); hud();
        if (!fin || t < fin) return requestAnimationFrame(battre);
        menus.abort(); doigts.forEach(d => clearTimeout(d.minuteur)); ambiance.forEach(x => x.stop());
        Object.values(couches).flat().forEach(x => { x.width = 0; });
        fini({ survecu: !mort, degats });
      });
    });
  }

  // ----- Duel en direct : la même nuit au même moment, le dernier debout gagne -----
  const demander = corps => fetch("/visxeur/defi/duel", { method: "POST", headers: { "X-Visxeur": "1", "Content-Type": "application/json" }, body: JSON.stringify(corps) }).then(async r => { const d = await r.json(); if (!r.ok) throw Object.assign(new Error(d.erreur), { dit: true }); return d; });
  let duelActif = null;
  function salon(titre, texte, boutons) { // un carton avec ses boutons : [texte, classe, action]
    const el = $("#carte"); clearInterval(vitrine); ["#accueil", "#resultat", "#radar", "#hud"].forEach(q => { $(q).hidden = true; }); $("#jeu").hidden = false; scrollTo(0, 0);
    el.innerHTML = "<small>Duel en direct</small><h2>" + titre + '</h2><p id="salon-dit">' + texte + "</p>" + boutons.map(b => '<button class="b ' + b[1] + '">' + b[0] + "</button>").join("");
    el.querySelectorAll("button").forEach((b, i) => { b.onclick = () => boutons[i][2](b); }); el.hidden = false;
  }
  function quitter() { duelActif = null; $("#carte").hidden = true; const fait = duJour("nuit"); if (fait) resultat("nuit", graineDuJour, fait.score, fait.manches, true, false, fait.bilan); else { $("#accueil").hidden = false; accueillir(); } }
  async function defierEnDirect(rejoint, revanche) {
    son(); duelActif = null;
    salon("Un instant…", "Je prépare la nuit.", [["Annuler", "", quitter]]);
    let d;
    try {
      d = await demander(rejoint ? { action: "rejoindre", code: rejoint } : { action: "creer", revanche: revanche && revanche.code, cle: revanche && revanche.cle });
      if (d.suite) { rejoint = d.suite; d = await demander({ action: "rejoindre", code: d.suite }); }
    } catch (e) { return salon("Pas de duel ici", e.dit ? e.message : "Vérifie ta connexion, puis réessaie.", [["Créer mon duel", "duel", () => defierEnDirect()], ["Retour", "", quitter]]); }
    const lien = R.adresse + "?duel=" + d.code;
    const duel = duelActif = Object.assign(d, { envois: 0, recus: 0, autre: { score: 0, vies: 3, nuit: 0, envois: 0 }, gagne: null, depart: null, j: null, dire: () => duel.reveil && duel.reveil() });
    if (rejoint || revanche) salon("Prêt ?", "On attend ton pote. S'il est encore dans ses messages, dis-lui de revenir sur la page du duel.", [["Annuler", "", quitter]]);
    else salon("Appelle ton pote", "Envoie-lui ce lien, puis reviens ici. La partie démarre dès que vous êtes là tous les deux. Le dernier debout gagne.", [["Envoyer le lien", "duel", b => partager(b, "Duel en direct, là, maintenant. Le dernier debout gagne.", lien)], ["Annuler", "", quitter]]);
    // Toutes les 2 secondes, ou tout de suite s'il se passe quelque chose. Page cachée : on se tait, et 15 secondes d'absence en pleine partie font perdre
    let restants = 300;
    while (duelActif === duel && restants > 0) {
      if (document.hidden) { await attendre(500); continue; }
      restants = duel.termine ? Math.min(45, restants - 1) : duel.j ? 300 : restants - 1;  // 10 minutes d'attente, puis 90 secondes pour une revanche
      try {
        const j = duel.j, r = await demander({ action: "etat", code: d.code, cle: d.cle, etat: { score: j ? j.score : 0, vies: j ? Math.max(0, j.vies) : 3, nuit: j ? j.nuit : 0, envois: duel.envois } });
        if (duelActif !== duel) return;
        duel.autre = r.autre; if (duel.gagne === null && r.gagne !== null) { duel.gagne = r.gagne; if (duel.fini) duel.fini(); }
        if (r.dans !== null && duel.depart === null) { duel.depart = performance.now() + r.dans; jouerNuit(d.graine, false, duel); }
        if (r.suite && $("#revanche")) $("#revanche").textContent = "Ton pote veut sa revanche. Accepter";
      } catch (e) { // une coupure passagère : on redemande au tour suivant ; un refus du site avant le départ : la place est à un autre
        if (e.dit && !duel.j && duelActif === duel) return salon("Ta place est prise", "Tu es parti trop longtemps, quelqu'un d'autre joue ce duel.", [["Créer mon duel", "duel", () => defierEnDirect()], ["Retour", "", quitter]]);
      }
      await Promise.race([attendre(2000), new Promise(f => { duel.reveil = f; })]);
    }
  }

  async function jouerNuit(graine, compte, duel) {
    if (!duel) duelActif = null;
    clearInterval(vitrine); $("#accueil").hidden = true; $("#resultat").hidden = true; $("#radar").hidden = true; $("#jeu").hidden = false; scrollTo(0, 0); son();
    clair.classList.remove("montre"); cercle.hidden = true; dit.textContent = "";
    const manches = [], j = { score: 0, vies: 3, chargeur: 6, recharge: 1.6, batterieMax: 4, calme: 1, bonus: [], combo: 0, meilleur: 0, tirs: 0, touches: 0, tetes: 0, tues: 0, temps: 0, erreurs: 0, sansFin: !compte, duel };
    $("#rival").textContent = ""; if (duel) duel.j = j;
    for (j.nuit = 0; ; j.nuit++) {
      const r = hasard(graine * 100 + j.nuit), soir = soiree(j.nuit, r), s = await annoncerNuit(j.nuit, soir, j, r, graine * 100 + j.nuit), avant = j.score;
      if (duel && duel.gagne !== null && manches.length) break;  // fini pendant que tu choisissais ton bonus
      const x = await passerNuit(j, soir, s, r);
      manches.push({ gagne: x.survecu && !x.degats, presque: x.survecu && x.degats > 0, points: j.score - avant });
      if (!x.survecu || (compte && j.nuit === 4) || (duel && duel.gagne !== null)) break;
    }
    $("#hud").hidden = true;
    const vivant = manches[manches.length - 1], bilan = { precision: j.tirs ? Math.round(100 * j.touches / j.tirs) : 0, tetes: j.tetes, temps: j.tues ? j.temps / j.tues : 0, meilleur: j.meilleur, aube: vivant.gagne || vivant.presque, duel };
    if (duel && duel.gagne === null) { duel.dire(); await Promise.race([new Promise(f => { duel.fini = f; }), attendre(6000)]); }
    if (duel) duel.termine = true;
    if (!compte && !duel && j.score > (memoire.record || 0)) { memoire.record = j.score; bilan.record = true; retenir(); }
    finirPartie("nuit", graine, manches, compte, bilan);
  }

  // ----- Jeu 2 : d'où viennent les pas ? -----
  const ZONES = [["À gauche", -72], ["Devant à gauche", -36], ["Devant", 0], ["Devant à droite", 36], ["À droite", 72]];
  const svg = $("#radar svg");
  svg.innerHTML = ZONES.map((z, i) => { const p = (a, l) => { a = a * Math.PI / 180; return (200 + Math.sin(a) * l).toFixed(1) + " " + (206 - Math.cos(a) * l).toFixed(1); }, a = z[1] - 18, b = z[1] + 18; return '<path class="zone" role="button" tabindex="0" data-z="' + i + '" aria-label="' + z[0] + '" d="M' + p(a, 52) + "L" + p(a, 196) + "A196 196 0 0 1 " + p(b, 196) + "L" + p(b, 52) + "A52 52 0 0 0 " + p(a, 52) + 'Z"/>'; }).join("") + '<circle cx="200" cy="206" r="15" fill="#fff"/>';
  const zones = Array.from(svg.querySelectorAll(".zone"));
  const manchePas = (graine, i) => { const r = hasard(graine * 10 + 5 + i); return { zone: Math.floor(r() * 5), graine: graine * 10 + 5 + i, niveau: i }; };
  function situer(m, c) {
    return new Promise(fini => {
      let arreter = pas(c, c.destination, m.graine, ZONES[m.zone][1], m.niveau);
      const encore = () => { arreter(); arreter = pas(c, c.destination, m.graine, ZONES[m.zone][1], m.niveau); };
      const choisir = e => { if (e.type === "keydown" && e.key !== "Enter" && e.key !== " ") return; e.preventDefault(); const z = zones.indexOf(e.currentTarget); arreter(); zones.forEach(x => { x.onclick = x.onkeydown = null; }); $("#reecouter").onclick = null; fini(z); };
      $("#reecouter").onclick = encore; zones.forEach(x => { x.onclick = x.onkeydown = choisir; });
    });
  }
  async function jouerOreille(graine, compte) {
    $("#accueil").hidden = true; $("#resultat").hidden = true; $("#jeu").hidden = false; scrollTo(0, 0);
    const c = son(), radar = $("#radar"), parole = $("#radar-dit"), manches = [];
    montrer(nuit(graine * 10 + 3, 2, LARGEUR)); preparerBarres(); radar.hidden = false;
    for (let i = 0; i < 5; i++) {
      const m = manchePas(graine, i);
      radar.classList.remove("fini"); zones.forEach(z => z.classList.remove("oui", "non"));
      parole.textContent = i ? "Et là ?" : "Mets ton casque. D'où viennent les pas ?";
      if (!i) await attendre(900);
      const z = await situer(m, c), ecart = Math.abs(z - m.zone), points = ecart === 0 ? 200 : ecart === 1 ? 80 : 0;
      manches.push({ gagne: ecart === 0, presque: ecart === 1, points, zone: m.zone });
      radar.classList.add("fini"); zones[z].classList.add(ecart ? "non" : "oui"); zones[m.zone].classList.add("oui");
      barres.children[i].className = ecart ? "non" : "oui"; remplir(i, 1);
      (ecart ? perdu : trouve)(c);
      parole.textContent = ecart === 0 ? "Bien entendu" : ecart === 1 ? "Presque : " + ZONES[m.zone][0].toLowerCase() : "Raté : " + ZONES[m.zone][0].toLowerCase();
      await attendre(1700);
    }
    radar.hidden = true; barres.hidden = true;
    finirPartie("oreille", graine, manches, compte);
  }

  // ----- Le résultat -----
  function finirPartie(jeu, graine, manches, compte, bilan) {
    const score = manches.reduce((s, m) => s + m.points, 0);
    if (compte) {
      const hier = new Date(Date.parse(R.jour) - 864e5).toISOString().slice(0, 10), s = memoire.serie || {};
      if (s.jour !== R.jour) memoire.serie = { jour: R.jour, n: s.jour === hier ? s.n + 1 : 1 };
      memoire[jeu] = { jour: R.jour, score, manches, bilan };
      retenir();
    }
    resultat(jeu, graine, score, manches, compte, compte, bilan);
  }
  const carres = manches => manches.map(m => m.gagne ? "🟩" : m.presque ? "🟨" : "🟥").join("") + "⬛".repeat(Math.max(0, 5 - manches.length));
  async function partager(bouton, texte, lien) {
    const donnees = { text: texte, url: lien };
    if (navigator.share && telephone) { try { await navigator.share(donnees); return; } catch (e) { if (e.name === "AbortError") return; } }
    const avant = bouton.textContent;
    try { await navigator.clipboard.writeText(texte + "\n" + lien); bouton.textContent = "Copié, colle-le à ton pote"; setTimeout(() => { bouton.textContent = avant; }, 2200); } catch (e) { prompt("Copie ce texte :", texte + " " + lien); }
  }
  function boutonAppli() { return telephone ? '<button class="b fort" data-pc>M\'envoyer le lien pour mon PC</button>' : '<a class="b fort" href="' + R.appli + '#optic">Télécharger VX Optic</a>'; }
  function lierAppli(m) { m.querySelectorAll("[data-pc]").forEach(b => b.addEventListener("click", () => { fetch("/visxeur/telecharger/clic", { method: "POST", keepalive: true, headers: { "X-Visxeur": "1", "Content-Type": "application/json" }, body: '{"app":"envoi"}' }).catch(() => {}); partager(b, "À ouvrir sur mon PC :", R.appli); })); }

  async function resultat(jeu, graine, score, manches, compte, premier, bilan) {
    const m = $("#resultat"), oeil = jeu === "nuit", autre = oeil ? "oreille" : "nuit", duel = bilan && bilan.duel, contre = oeil && compte ? R.contre : null;
    const reste = contre === null ? "" : score > contre ? "Tu bats ton pote de " + points(score - contre) + " points." : score === contre ? "Égalité avec ton pote." : "Il te manque " + points(contre - score) + " points pour battre ton pote.";
    m.innerHTML = '<div class="haut"><p class="score">' + points(score) + "<span>" + (oeil ? "points" : "/ 1000") + "</span></p>" + (oeil ? '<h1 class="fin">' + (duel ? (duel.gagne ? "Gagné, ton pote est tombé" : "Perdu, ton pote tient encore") : bilan.aube ? "Tu as tenu jusqu'à l'aube" : "Tombé à la nuit " + manches.length + (compte ? " sur 5" : "")) + "</h1>" : "") +
      '<p class="rang"><span id="rang">' + (compte ? reste || "&nbsp;" : duel ? "Ton pote : " + points(duel.autre.score) + " points, nuit " + (duel.autre.nuit + 1) + "." : !oeil ? "Entraînement : ce score ne compte pas." : bilan.record ? "Nouveau record en survie." : "Ton record en survie : " + points(memoire.record || 0) + ".") + "</span><small>" + (compte ? (memoire.serie && memoire.serie.n > 1 ? "Série : " + memoire.serie.n + " jours. " : "") + "Nouveau défi demain." : "") + "</small></p>" +
      (oeil ? '<ol class="nuits soirs">' + manches.slice(-5).map((x, i, l) => '<li class="' + (x.gagne ? "oui" : x.presque ? "touche" : "non") + '"><small>Nuit ' + (manches.length - l.length + i + 1) + "</small>" + points(x.points) + "</li>").join("") + "</ol>" +
        '<dl class="bilan">' + [["Précision", bilan.precision + " %"], ["Têtes", bilan.tetes], ["Temps par ennemi", virgule(bilan.temps, 1) + " s"], ["Plus longue série", bilan.meilleur]].map(x => "<div><dt>" + x[0] + "</dt><dd>" + x[1] + "</dd></div>").join("") + "</dl>"
        : '<ol class="nuits">' + manches.map(x => '<li class="' + (x.gagne ? "" : "non") + '" style="font-size:26px">' + (x.gagne ? "✓" : x.presque ? "≈" : "✗") + '<span style="display:block;font-size:13px">' + ZONES[x.zone][0] + "</span></li>").join("") + "</ol>") +
      '<div class="actions">' + (duel ? '<button class="b duel" id="revanche">Revanche</button>' : oeil ? '<button class="b duel" id="direct">Duel en direct avec un pote</button>' : "") +
      '<button class="b ' + (oeil ? "fort" : "son") + '" id="defier">' + (duel ? "Raconter ma partie" : "Envoyer mon score à un pote") + "</button>" +
      (duJour(autre) || duel ? "" : '<button class="b ' + (oeil ? "" : "fort") + '" id="autre-jeu">' + (oeil ? "Et à l'oreille ? Mets ton casque" : "Et la nuit ? Survis au raid") + "</button>") +
      '<button class="b" id="entrainer">' + (duel ? "Jouer seul, sans fin" : oeil ? "Mode survie, sans fin" : "M'entraîner sur d'autres sons") + "</button></div></div>" +
      (oeil ? '<div><h2>La même lumière dans tes vrais jeux</h2><p class="dit">Le bouton Vision du jeu utilise le filtre de VX&nbsp;Optic à 100&nbsp;%. Voici le réglage gratuit, sur Windows 10 et 11.</p><div class="avant" style="margin-bottom:14px"><canvas></canvas><canvas class="dessus"></canvas><b>Sans</b><b>Avec</b><input type="range" min="0" max="100" value="50" aria-label="Comparer sans et avec VX Optic"></div><div class="actions">' + boutonAppli() + "</div></div>"
        : '<div class="bloc"><h2>Les mêmes pas avec Visxeur&nbsp;Audio</h2><p class="dit">« Entendre les pas » fait ressortir les pas et calme les explosions. Écoute la différence sur le son le plus dur.</p><div class="duo"><button class="b" id="sans">Sans</button><button class="b" id="avec">Avec</button></div><div class="actions">' + boutonAppli().replace("VX Optic", "Visxeur Audio").replace("#optic", "#audio").replace("b fort", "b son") + "</div></div>");
    $("#jeu").hidden = true; m.hidden = false; scrollTo(0, 0);
    lierAppli(m);
    if (duel) $("#revanche").onclick = () => defierEnDirect(null, duel);
    if ($("#direct")) $("#direct").onclick = () => defierEnDirect();
    $("#defier").onclick = e => duel ? partager(e.currentTarget, "Duel Visxeur " + (duel.gagne ? "gagné" : "perdu") + " : " + points(score) + " points contre " + points(duel.autre.score) + ". À qui le tour ?", R.adresse) : partager(e.currentTarget, "Défi Visxeur du " + R.jour.slice(8) + "/" + R.jour.slice(5, 7) + " : " + (oeil ? points(score) + " points, " + (bilan.aube ? "tenu jusqu'à l'aube" : "tombé à la nuit " + manches.length) : score + "/1000") + "\n" + carres(manches) + "\n" + (oeil ? "Et toi, tu tiens combien de nuits ?" : "Et toi, tu les entends ?"), R.adresse + (oeil && compte ? "?contre=" + score : ""));
    $("#entrainer").onclick = () => (oeil ? jouerNuit : jouerOreille)(1 + Math.floor(Math.random() * 1e8), false);
    if ($("#autre-jeu")) $("#autre-jeu").onclick = () => (oeil ? jouerOreille : jouerNuit)(graineDuJour, true);
    if (oeil) {
      const cadre = m.querySelector(".avant"), toiles = cadre.querySelectorAll("canvas");
      cadre.querySelector("input").oninput = e => cadre.style.setProperty("--x", e.target.value + "%");
      await attendre(20);
      const n = nuit(graine * 10 + 4, 4, LARGEUR), k = LARGEUR / W, h = W * 5 / 4, haut = Math.min(H - h, Math.max(0, n.y - h / 2));
      [n.sombre, n.clair].forEach((s, j) => { const t = toiles[j]; t.width = LARGEUR; t.height = LARGEUR * 5 / 4; t.getContext("2d").drawImage(s, 0, haut * k, LARGEUR, h * k, 0, 0, t.width, t.height); });
    } else {
      let arreter = () => {};
      const dernier = manchePas(graine, 4), ecouter = avec => { const c = son(); arreter(); arreter = pas(c, avec ? egaliseur(c, c.destination) : c.destination, dernier.graine, ZONES[dernier.zone][1], dernier.niveau); };
      $("#sans").onclick = () => ecouter(false); $("#avec").onclick = () => ecouter(true);
    }
    if (!compte) return;
    try {
      const r = await fetch("/visxeur/defi/score", { method: "POST", headers: { "X-Visxeur": "1", "Content-Type": "application/json" }, body: JSON.stringify({ jeu, score, premier }) }).then(x => x.json());
      if (typeof r.joueurs !== "number" || !$("#rang")) return;
      // Peu de joueurs : on dit combien, pas un pourcentage qui ne voudrait rien dire
      const rang = r.joueurs >= 10 ? "Mieux que " + Math.round(100 * r.battus / Math.max(1, r.joueurs - 1)) + " % des joueurs aujourd'hui." : r.joueurs <= 1 ? "Premier score du jour. Les autres devront le battre." : r.joueurs + "\u00a0joueurs aujourd'hui, tu en bats\u00a0" + r.battus + ".";
      $("#rang").textContent = reste ? reste + " " + rang : rang;
    } catch (e) { /* sans réseau, le score reste affiché */ }
  }

  // ----- La vidéo verticale -----
  const BORDS = [.14, .74, .76];
  const ACCROCHES = { nuit: [["Quelqu'un\nte vise.", "Tu as\n5 secondes."], ["Il est\ndéjà là.", "Trouve-le."], ["T'es mort\nou pas ?", "5 secondes\npour le voir."]], oreille: [["Mets\nton casque.", "Il vient\nd'où ?"], ["Ferme\nles yeux.", "Il arrive\npar où ?"], ["Quelqu'un\napproche.", "Casque.\nMaintenant."]] };
  let nuits = [], manches = [], accroche;
  function tirer() {
    const g = Math.floor(Math.random() * 1e8);
    accroche = ACCROCHES[R.video][Math.floor(Math.random() * 3)];
    nuits = R.video === "nuit" ? [nuit(g, 1, W, BORDS, 1), nuit(g + 1, 2, W, BORDS, 1)] : [];
    if (!nuits.length) { const d = decor(g, 1, W, W, ""), f = toile(W, H, true); f.drawImage(d.fond.canvas, 0, 0); f.drawImage(d.devant.canvas, 0, 0); assombrir(f, d.teinte, g); allumer(f, d.lampes); nuits = [{ sombre: f.canvas }]; }  // personne à l'image : on écoute
    // Deux endroits différents, jamais tout droit devant : au casque, c'est là qu'on se trompe
    const a = [0, 1, 3, 4][g % 4]; manches = [{ zone: a, graine: g, niveau: 1 }, { zone: a < 2 ? 3 + g % 2 : g % 2, graine: g + 1, niveau: 4 }];
    film.image($("#film").getContext("2d"), 1);
  }
  function ecrire(g, texte, y, taille, couleur) {
    g.font = "800 " + taille + "px Inter, system-ui, sans-serif"; g.textAlign = "center"; g.textBaseline = "middle"; g.lineJoin = "round";
    texte.split("\n").forEach((l, i) => { const h = y + i * taille * 1.08; g.shadowColor = "rgba(0,0,0,.65)"; g.shadowBlur = 34; g.fillStyle = couleur || "#fff"; g.fillText(l, W / 2, h); }); g.shadowBlur = 0;
  }
  // t0 : la nuit s'affiche ; cherche : secondes pour trouver ; puis la lumière passe
  function chasse(g, n, t, cherche) {
    const zoom = 1 + .035 * Math.min(1, t / cherche), lumiere = doux((t - cherche) / .7);
    g.save(); g.translate(n.x, n.y); g.scale(zoom, zoom); g.translate(-n.x, -n.y);
    g.drawImage(n.sombre, 0, 0, W, H);
    if (lumiere > 0) { g.save(); g.beginPath(); g.rect(0, 0, W * lumiere, H); g.clip(); g.drawImage(n.clair, 0, 0, W, H); g.restore(); if (lumiere < 1) { g.fillStyle = "#fff"; g.fillRect(W * lumiere - 3, 0, 6, H); } }
    const anneau = doux((t - cherche - .65) / .3);
    if (anneau > 0) { g.globalAlpha = anneau; g.lineWidth = 9; g.strokeStyle = "#5ee6a8"; g.beginPath(); g.arc(n.x, n.y, n.rayon * (2.6 - 1.3 * anneau), 0, 7); g.stroke(); g.globalAlpha = 1; }
    g.restore();
    if (t < cherche) {
      const x = W / 2, y = 330, reste = cherche - t;
      g.lineCap = "round"; g.lineWidth = 15; g.strokeStyle = "rgba(255,255,255,.2)"; g.beginPath(); g.arc(x, y, 92, 0, 7); g.stroke();
      g.strokeStyle = "#fff"; g.beginPath(); g.arc(x, y, 92, -Math.PI / 2, -Math.PI / 2 + 6.2831 * reste / cherche); g.stroke();
      ecrire(g, String(Math.ceil(reste)), y + 6, 104);
    }
  }
  function legende(g, texte) { ecrire(g, texte, 300, 128); ecrire(g, "Filtre VX Optic, Vision auto à 100 %", 410, 40, "#dfe3ec"); }
  function image(g, t) {
    g.fillStyle = "#05060a"; g.fillRect(0, 0, W, H);
    if (t < 2.2) { g.drawImage(nuits[0].sombre, 0, 0, W, H); ecrire(g, accroche[t < 1.15 ? 0 : 1], 560, 142); }
    else if (t < 10) { chasse(g, nuits[0], t - 2.2, 5); if (t > 7.9) legende(g, "Il était là."); }
    else if (t < 11) ecrire(g, "Celui-là est\nplus dur.", H / 2 - 160, 128);
    else if (t < 16.2) { chasse(g, nuits[1], t - 11, 3.4); if (t > 15.1) legende(g, "Tu l'avais ?"); }
    else fin(g, t - 16.2, "#8ea6ff", "5 nuits. Tu tiens jusqu'où ?");
  }
  function fin(g, t, couleur, suite) {
    const e = doux(t / .45), y = 640;
    g.globalAlpha = e;
    g.fillStyle = "#1a1d26"; g.beginPath(); g.roundRect(W / 2 - 120, y - 120, 240, 240, 56); g.fill();
    g.strokeStyle = couleur; g.lineWidth = 25; g.lineCap = "round"; g.beginPath(); g.arc(W / 2, y, 65, .62, .62 + 5.36 * e); g.stroke(); g.fillStyle = "#fff"; g.beginPath(); g.arc(W / 2, y, 21, 0, 7); g.fill();
    ecrire(g, "Le défi du jour\nest en bio.", 930, 116); ecrire(g, suite, 1210, 50, "#a3b0d6"); ecrire(g, R.court, 1330, 54);
    g.globalAlpha = 1;
  }
  function bande(c, vers, t0) {
    bruit(c, vers, t0, FILMS.nuit.duree, "lowpass", 240, .4, .09, .6);
    const coup = (t, f) => { note(c, vers, t0 + t, .5, 58, f || .5); bruit(c, vers, t0 + t, .16, "lowpass", 420, .5, .25); };
    coup(.02, .7); coup(1.15, .7);
    [[2.2, 5], [11, 3.4]].forEach(([de, d]) => {
      for (let s = 0; s < d; s++) { const t = de + d % 1 + s; if (s < Math.floor(d)) note(c, vers, t0 + t, .07, s >= Math.floor(d) - 2 ? 1320 : 980, .16, "square"); }
      for (let t = 0; t < d; t += .8 - .3 * t / d) { note(c, vers, t0 + de + t, .16, 52, .42); note(c, vers, t0 + de + t + .17, .16, 46, .28); }
      bruit(c, vers, t0 + de + d - .12, .85, "bandpass", 900, .6, .32, .5);
      note(c, vers, t0 + de + d + .68, .5, 660, .2); note(c, vers, t0 + de + d + .76, .8, 990, .2);
    });
    coup(10.02, .7); [262, 392, 523].forEach((f, i) => note(c, vers, t0 + 16.3 + i * .07, 2.4, f, .11, "triangle"));
  }
  // Les pas : on écoute, on répond en commentaire (A à E), puis le même son avec « Entendre les pas »
  const PAS = { un: 2.6, dit1: 6.6, titre: 8.6, deux: 10, encore: 14, dit2: 18.6, fin: 21 };
  function eventail(g, t, choisie) {
    const y = 1290, c = "#ff7ab8";
    for (let i = 0; i < 5; i++) {
      const a = (ZONES[i][1] - 90 - 16.5) * Math.PI / 180, b = a + 33 * Math.PI / 180, m = (a + b) / 2, oui = i === choisie;
      g.beginPath(); g.arc(W / 2, y, 470, a, b); g.arc(W / 2, y, 150, b, a, true); g.closePath();
      g.fillStyle = oui ? c : "rgba(20,23,32,.82)"; g.fill(); g.lineWidth = 4; g.strokeStyle = oui ? c : "rgba(255,255,255,.28)"; g.stroke();
      g.font = "800 92px Inter, system-ui, sans-serif"; g.textAlign = "center"; g.textBaseline = "middle"; g.fillStyle = oui ? "#1b0b14" : "#fff";
      g.fillText("ABCDE"[i], W / 2 + Math.cos(m) * 318, y + Math.sin(m) * 318 + 6);
    }
    // Une onde à chaque pas, la même dans tous les sens : elle ne donne pas la réponse
    if (t >= 0) for (let i = 0; i < 7; i++) { const e = (t - .37 - i * .41) / .55; if (e > 0 && e < 1) { g.globalAlpha = (1 - e) * .8; g.lineWidth = 8; g.strokeStyle = "#fff"; g.beginPath(); g.arc(W / 2, y, 46 + 88 * e, 0, 7); g.stroke(); g.globalAlpha = 1; } }
    g.fillStyle = "#fff"; g.beginPath(); g.arc(W / 2, y, 34, 0, 7); g.fill();
  }
  function casque(g, t) {
    const x = W / 2, y = 1130, bat = Math.exp(-6 * (t % 1.3));
    g.save(); g.translate(x, y); g.scale(1 + .05 * bat, 1 + .05 * bat); g.lineCap = "round"; g.strokeStyle = g.fillStyle = "#ff7ab8";
    g.lineWidth = 34; g.beginPath(); g.arc(0, 0, 200, Math.PI, 0); g.stroke(); g.beginPath(); g.moveTo(-200, 0); g.lineTo(-200, 40); g.moveTo(200, 0); g.lineTo(200, 40); g.stroke();
    for (const c of [-1, 1]) { g.beginPath(); g.roundRect(c * 186 - 52, 20, 104, 176, 46); g.fill(); g.lineWidth = 14; for (let i = 1; i < 4; i++) { g.globalAlpha = bat / i; g.beginPath(); g.arc(c * 186, 108, 70 + i * 48, c < 0 ? Math.PI - .55 : -.55, c < 0 ? Math.PI + .55 : .55); g.stroke(); } g.globalAlpha = 1; }
    g.restore();
  }
  function imagePas(g, t) {
    g.fillStyle = "#05060a"; g.fillRect(0, 0, W, H);
    if (t >= PAS.fin) return fin(g, t - PAS.fin, "#ff7ab8", "5 bruits de pas. Tu fais combien ?");
    g.drawImage(nuits[0].sombre, 0, 0, W, H);
    const lettre = i => "ABCDE"[manches[i].zone] + ". " + ZONES[manches[i].zone][0] + ".";
    if (t < PAS.un) { casque(g, t); return ecrire(g, accroche[t < 1.3 ? 0 : 1], 480, 142); }
    if (t < PAS.dit1) { ecrire(g, "Il vient d'où ?", 420, 116); ecrire(g, "Écris la lettre en commentaire", 540, 46, "#dfe3ec"); return eventail(g, t - PAS.un); }
    if (t < PAS.titre) { ecrire(g, lettre(0), 440, 100); return eventail(g, -1, manches[0].zone); }
    if (t < PAS.deux) return ecrire(g, "Maintenant, avec\ndes explosions.", 560, 112);
    if (t < PAS.encore) { ecrire(g, "Et là ?", 420, 128); return eventail(g, t - PAS.deux); }
    if (t < PAS.dit2) { ecrire(g, "Le même son,\navec Visxeur Audio", 380, 92); ecrire(g, "« Entendre les pas » activé", 590, 46, "#ff9fcb"); return eventail(g, t - PAS.encore - .5); }
    ecrire(g, lettre(1), 440, 100); eventail(g, -1, manches[1].zone);
  }
  function bandePas(c, vers, t0) {
    const coup = t => { note(c, vers, t0 + t, .5, 58, .6); bruit(c, vers, t0 + t, .16, "lowpass", 420, .5, .25); }, oui = t => { note(c, vers, t0 + t, .16, 660, .16); note(c, vers, t0 + t + .08, .3, 990, .16); };
    const marche = (m, t, dans) => pas(c, dans, m.graine, ZONES[m.zone][1], m.niveau, t0 + t);
    coup(.02); coup(1.3); marche(manches[0], PAS.un, vers); oui(PAS.dit1); coup(PAS.titre);
    marche(manches[1], PAS.deux, vers); marche(manches[1], PAS.encore + .5, egaliseur(c, vers)); oui(PAS.dit2);
    [262, 392, 523].forEach((f, i) => note(c, vers, t0 + PAS.fin + i * .07, 2.2, f, .11, "triangle"));
  }
  const FILMS = { nuit: { duree: 19, image, bande, texte: "Tu l'as vu en combien de secondes ? 👀 Le défi du jour est en bio, dis ton score en commentaire. #gaming #rust #pcgaming #defi #fyp" },
    oreille: { duree: 23.6, image: imagePas, bande: bandePas, texte: "Mets ton casque 🎧 et écris tes deux lettres en commentaire. Le défi du jour est en bio. #gaming #rust #casque #pcgaming #fyp" } }, film = FILMS[R.video];
  // Au volume des autres TikTok : plus fort, les pointes arrondies au lieu d'être coupées
  function plusFort(c, vers) { const g = c.createGain(), s = c.createWaveShaper(); g.gain.value = .5; s.oversample = "2x"; s.curve = Float32Array.from({ length: 2049 }, (_, i) => .92 * Math.tanh(5 * (i / 1024 - 1))); g.connect(s).connect(vers); return g; }
  const bandeSon = (c, vers, t0) => film.bande(c, plusFort(c, vers), t0);
  function filmer() {
    const toile = $("#film"), g = toile.getContext("2d"), bouton = $("#filmer"), parole = $("#film-dit"), garder = $("#garder"), type = ["video/mp4;codecs=avc1.640028,mp4a.40.2", "video/mp4;codecs=avc1.42E028,mp4a.40.2", "video/webm;codecs=vp9,opus", "video/webm", "video/mp4"].find(x => window.MediaRecorder && MediaRecorder.isTypeSupported(x));
    if (!type) { parole.textContent = "Ce navigateur ne sait pas créer de vidéo. Ouvre cette page avec Chrome ou Edge."; return; }
    const c = son(), sortie = c.createMediaStreamDestination(), flux = toile.captureStream(30), morceaux = [];
    flux.addTrack(sortie.stream.getAudioTracks()[0]);
    const mag = new MediaRecorder(flux, { mimeType: type, videoBitsPerSecond: 12e6, audioBitsPerSecond: 192e3 });
    mag.ondataavailable = e => { if (e.data.size) morceaux.push(e.data); };
    mag.onstop = () => {
      const mp4 = type.indexOf("mp4") > 0; if (garder.href) URL.revokeObjectURL(garder.href);
      garder.href = URL.createObjectURL(new Blob(morceaux, { type: type.split(";")[0] })); garder.download = "defi-visxeur." + (mp4 ? "mp4" : "webm"); garder.hidden = false; bouton.hidden = true; $("#autre").disabled = false;
      parole.textContent = "Prête. Poste-la, et mets le lien du défi dans ta bio.";
    };
    bouton.disabled = $("#autre").disabled = true;
    const haut = c.createGain(); haut.connect(sortie); haut.connect(c.destination);
    const t0 = c.currentTime + .15; film.image(g, 0); mag.start(); bandeSon(c, haut, t0);
    (function battre() { const t = c.currentTime - t0; if (t >= film.duree) return mag.stop(); film.image(g, Math.max(0, t)); parole.textContent = "Création : encore " + Math.ceil(film.duree - t) + " s, garde cette page ouverte."; requestAnimationFrame(battre); })();
  }

  // ----- Départ -----
  if (R.video) {
    $("#jeu").hidden = true; $("#atelier").hidden = false;
    document.fonts.load("800 100px Inter").then(tirer, tirer);
    $("#filmer").onclick = filmer;
    $("#autre").onclick = () => { $("#garder").hidden = true; $("#filmer").hidden = false; $("#filmer").disabled = false; $("#film-dit").textContent = "Nouvelle vidéo prête."; tirer(); };
    $("#atelier nav").children[R.video === "nuit" ? 0 : 1].setAttribute("aria-current", "page");
    $("#copier-texte").onclick = e => partager(e.currentTarget, film.texte, R.adresse);
    window.vxFilm = { image: film.image, bande: bandeSon, FILM: film.duree, pas, egaliseur, nuit, nuits: () => nuits, manches: () => manches };  // pour fabriquer la même vidéo image par image (tests)
    return;
  }
  if (R.contre !== null) { const a = $("#appel"); a.textContent = "Ton pote a fait " + points(R.contre); a.hidden = false; }
  $("#duel").onclick = () => defierEnDirect();
  $("#jouer").onclick = () => jouerNuit(graineDuJour, true);
  $("#survie").onclick = () => jouerNuit(1 + Math.floor(Math.random() * 1e8), false);
  if (R.duel) { history.replaceState(null, "", location.pathname); accueillir(); return salon("Ton pote t'attend", "La même nuit, en même temps. Le dernier debout gagne, et trois ennemis d'affilée lui envoient un fonceur.", [["Accepter le duel", "duel", () => defierEnDirect(R.duel)], ["Plus tard", "", quitter]]); }
  const fait = duJour("nuit");
  if (fait) { resultat("nuit", graineDuJour, fait.score, fait.manches, true, false, fait.bilan); return; }
  accueillir();
}

// La page du jeu en anglais : chaque texte français puis l'anglais, dans l'ordre où la page les contient (un seul passage : le serveur n'a que 10 ms)
function vxDefiAnglais(t) {
  let dit = "", i = 0;
  for (const [fr, en] of VX_DEFI_EN) { const j = t.indexOf(fr, i); if (j < 0) throw new Error("Texte déplacé : " + fr); dit += t.slice(i, j) + en; i = j + fr.length; }
  return dit + t.slice(i);
}
const VX_DEFI_EN = [
  ["\"Tourne ton téléphone\"", "\"Turn your phone\""],
  ["Quelqu'un te vise. Trouve-le.</h1>", "Someone’s aiming at you. Find him.</h1>"],
  ["Survis à 5 nuits. Ils bougent, ils se cachent, ils tirent.", "Survive 5 nights. They move, they hide, they shoot."],
  ["Jouer le défi du jour", "Play today’s challenge"],
  ["Duel en direct avec un pote", "Live duel with a friend"],
  ["M'entraîner d'abord", "Practice first"],
  ["Un seul essai par jour. Monte la luminosité, mets ton casque.", "One try a day. Turn your brightness up, put your headset on."],
  ["<a href=\"/visxeur/challenge\" hreflang=\"en\">English</a>", "<a href=\"/visxeur/defi\" hreflang=\"fr\">Français</a>"],
  ["aria-label=\"Vies\"", "aria-label=\"Lives\""],
  ["aria-label=\"Recharger\"", "aria-label=\"Reload\""],
  ["D'où viennent les pas ?", "Where are the footsteps coming from?"],
  ["Réécouter", "Listen again"],
  ["Modèle de vidéo", "Video style"],
  ["Trouve le joueur", "Find the player"],
  ["Écoute les pas</a>", "Hear the steps</a>"],
  ["Créer la vidéo", "Make the video"],
  ["Enregistrer la vidéo", "Save the video"],
  [">Changer<", ">Change<"],
  ["Copier la description", "Copy the caption"],
  ["Avec le son, au format TikTok. Garde cette page ouverte pendant la création.", "With sound, in TikTok format. Keep this page open while it’s being made."],
  ["x.toFixed(n).replace(\".\", \",\")", "x.toFixed(n)"],
  ["\"Ils te cherchent\"", "\"They’re looking for you\""],
  ["Quand l'un d'eux s'arrête, il te vise. Tire avant lui.", "When one of them stops, he’s aiming at you. Shoot first."],
  ["\"Brouillard\"", "\"Fog\""],
  ["Écoute leurs pas. Les traits blancs en haut montrent d'où ils viennent.", "Listen for their steps. The white marks at the top show where they come from."],
  ["\"Pluie\"", "\"Rain\""],
  ["Elle couvre leurs pas. Lampe verte : c'est un pote, ne tire pas. Casque lourd : la tête, ou deux balles.", "It covers their steps. Green light: that’s a friend, hold your fire. Heavy helmet: headshot, or two bullets."],
  ["\"Orage\"", "\"Storm\""],
  ["Un sniper ne bouge pas. Guette le reflet de sa lunette et profite des éclairs.", "A sniper doesn’t move. Watch for the glint of his scope and use the lightning."],
  ["\"Sans lune\"", "\"No moon\""],
  ["C'est le raid. Certains foncent sur toi : garde des balles.", "This is the raid. Some rush straight at you: save some bullets."],
  ["Toujours pas d'aube", "Still no dawn"],
  [" ennemis, et ils visent plus vite.", " enemies, and they aim faster."],
  ["\"Grand chargeur\", \"3 balles de plus\"", "\"Big magazine\", \"3 more bullets\""],
  ["\"Grosse batterie\", \"3 secondes de Vision en plus\"", "\"Big battery\", \"3 more seconds of Vision\""],
  ["\"Gilet\", \"Une vie de plus\"", "\"Vest\", \"One more life\""],
  ["\"Main rapide\", \"Recharge deux fois plus vite\"", "\"Fast hands\", \"Reload twice as fast\""],
  ["\"Sang-froid\", \"Ils visent plus longtemps avant de tirer\"", "\"Cold blood\", \"They aim longer before they shoot\""],
  ["\"Balles perforantes\", \"Tes tirs traversent les arbres\"", "\"Piercing bullets\", \"Your shots go through trees\""],
  ["\"Œil de lynx\", \"Chaque tête rend une balle et 1 seconde de Vision\"", "\"Lynx eye\", \"Each headshot gives back a bullet and 1 second of Vision\""],
  ["\"fr-FR\"", "\"en-US\""],
  ["[\"Souris\", \"regarder autour\"], [\"Clic\", \"tirer\"], [\"Clic droit\", \"lunette\"], [\"Espace\", \"Vision\"], [\"R\", \"recharger\"]", "[\"Mouse\", \"look around\"], [\"Click\", \"shoot\"], [\"Right click\", \"scope\"], [\"Space\", \"Vision\"], [\"R\", \"reload\"]"],
  ["[\"Glisse\", \"regarder autour\"], [\"Touche\", \"tirer\"], [\"Reste appuyé\", \"lunette, lâche pour tirer\"], [\"Bouton Vision\", \"éclairer, garde-le appuyé\"]", "[\"Drag\", \"look around\"], [\"Tap\", \"shoot\"], [\"Hold\", \"scope, let go to shoot\"], [\"Vision button\", \"light up, keep it pressed\"]"],
  ["<small>Nuit ", "<small>Night "],
  ["\" sur 5\"", "\" of 5\""],
  [" Ce soir, chaque feu d'artifice éclaire tes ennemis : profites-en.", " Tonight every firework lights up your enemies: make the most of it."],
  ["Choisis un bonus", "Pick a bonus"],
  ["C\\'est parti", "Let’s go"],
  ["Départ dans ", "Starting in "],
  ["\"Bloqué\"", "\"Blocked\""],
  ["C'est un pote ! −", "That’s a friend! −"],
  ["\"Casque lourd\"", "\"Heavy helmet\""],
  ["\"Tête +\"", "\"Headshot +\""],
  ["Fonceur envoyé à ton pote", "Rusher sent to your friend"],
  ["\"Ton pote est tombé\"", "\"Your friend is down\""],
  ["\"Ton pote \" + points(duel.autre.score)", "\"Friend \" + points(duel.autre.score)"],
  ["\" vies\" : \" vie\"", "\" lives\" : \" life\""],
  ["\" ennemis\" : \" ennemi\"", "\" enemies\" : \" enemy\""],
  ["Recharge…", "Reloading…"],
  ["Ton pote t'envoie un fonceur", "Your friend sends you a rusher"],
  ["\"/visxeur/defi/duel\"", "\"/visxeur/defi/duel?en\""],
  ["\"<small>Duel en direct</small>", "\"<small>Live duel</small>"],
  ["\"Un instant…\", \"Je prépare la nuit.\"", "\"One moment…\", \"Getting the night ready.\""],
  ["\"Annuler\"", "\"Cancel\""],
  ["\"Pas de duel ici\"", "\"No duel here\""],
  ["Vérifie ta connexion, puis réessaie.", "Check your connection, then try again."],
  ["\"Créer mon duel\"", "\"Start my own duel\""],
  ["\"Retour\"", "\"Back\""],
  ["\"Prêt ?\"", "\"Ready?\""],
  ["On attend ton pote. S'il est encore dans ses messages, dis-lui de revenir sur la page du duel.", "Waiting for your friend. If they’re still in their messages, tell them to come back to the duel page."],
  ["\"Annuler\"", "\"Cancel\""],
  ["\"Appelle ton pote\"", "\"Call your friend\""],
  ["Envoie-lui ce lien, puis reviens ici. La partie démarre dès que vous êtes là tous les deux. Le dernier debout gagne.", "Send them this link, then come back here. The game starts as soon as you’re both here. Last one standing wins."],
  ["\"Envoyer le lien\"", "\"Send the link\""],
  ["Duel en direct, là, maintenant. Le dernier debout gagne.", "Live duel, right now. Last one standing wins."],
  ["\"Annuler\"", "\"Cancel\""],
  ["Ton pote veut sa revanche. Accepter", "Your friend wants a rematch. Accept"],
  ["\"Ta place est prise\"", "\"Your spot is taken\""],
  ["Tu es parti trop longtemps, quelqu'un d'autre joue ce duel.", "You were away too long, someone else is playing this duel."],
  ["\"Créer mon duel\"", "\"Start my own duel\""],
  ["\"Retour\"", "\"Back\""],
  ["[\"À gauche\", -72], [\"Devant à gauche\", -36], [\"Devant\", 0], [\"Devant à droite\", 36], [\"À droite\", 72]", "[\"Left\", -72], [\"Ahead left\", -36], [\"Ahead\", 0], [\"Ahead right\", 36], [\"Right\", 72]"],
  ["\"Et là ?\"", "\"And now?\""],
  ["Mets ton casque. D'où viennent les pas ?", "Put your headset on. Where are the footsteps coming from?"],
  ["\"Bien entendu\"", "\"Good ears\""],
  ["\"Presque : \"", "\"Close: \""],
  ["\"Raté : \"", "\"Missed: \""],
  ["Copié, colle-le à ton pote", "Copied, paste it to your friend"],
  ["Copie ce texte :", "Copy this text:"],
  ["M\\'envoyer le lien pour mon PC", "Send me the link for my PC"],
  ["Télécharger VX Optic", "Download VX Optic"],
  ["À ouvrir sur mon PC :", "To open on my PC:"],
  ["\"Tu bats ton pote de \" + points(score - contre) + \" points.\"", "\"You beat your friend by \" + points(score - contre) + \" points.\""],
  ["\"Égalité avec ton pote.\"", "\"You tied with your friend.\""],
  ["\"Il te manque \" + points(contre - score) + \" points pour battre ton pote.\"", "\"You need \" + points(contre - score) + \" more points to beat your friend.\""],
  ["\"Gagné, ton pote est tombé\" : \"Perdu, ton pote tient encore\"", "\"You win, your friend is down\" : \"You lose, your friend is still up\""],
  ["Tu as tenu jusqu'à l'aube", "You made it to dawn"],
  ["\"Tombé à la nuit \"", "\"Down on night \""],
  ["\" sur 5\"", "\" of 5\""],
  ["\"Ton pote : \" + points(duel.autre.score) + \" points, nuit \"", "\"Your friend: \" + points(duel.autre.score) + \" points, night \""],
  ["Entraînement : ce score ne compte pas.", "Practice: this score doesn’t count."],
  ["Nouveau record en survie.", "New survival record."],
  ["Ton record en survie : ", "Your survival record: "],
  ["\"Série : \" + memoire.serie.n + \" jours. \"", "\"Streak: \" + memoire.serie.n + \" days. \""],
  ["Nouveau défi demain.", "New challenge tomorrow."],
  ["<small>Nuit ", "<small>Night "],
  ["[\"Précision\", bilan.precision + \" %\"], [\"Têtes\", bilan.tetes], [\"Temps par ennemi\",", "[\"Accuracy\", bilan.precision + \"%\"], [\"Headshots\", bilan.tetes], [\"Time per enemy\","],
  ["\"Plus longue série\"", "\"Longest streak\""],
  [">Revanche<", ">Rematch<"],
  ["Duel en direct avec un pote", "Live duel with a friend"],
  ["\"Raconter ma partie\" : \"Envoyer mon score à un pote\"", "\"Tell my story\" : \"Send my score to a friend\""],
  ["\"Et à l'oreille ? Mets ton casque\" : \"Et la nuit ? Survis au raid\"", "\"And by ear? Put your headset on\" : \"And at night? Survive the raid\""],
  ["\"Jouer seul, sans fin\" : oeil ? \"Mode survie, sans fin\" : \"M'entraîner sur d'autres sons\"", "\"Play alone, endless\" : oeil ? \"Survival mode, endless\" : \"Practice with other sounds\""],
  ["La même lumière dans tes vrais jeux", "The same light in your real games"],
  ["Le bouton Vision du jeu utilise le filtre de VX&nbsp;Optic à 100&nbsp;%. Voici le réglage gratuit, sur Windows 10 et 11.", "The game’s Vision button uses the VX&nbsp;Optic filter at 100%. This is the free setting, on Windows 10 and 11."],
  ["<b>Sans</b><b>Avec</b>", "<b>Off</b><b>On</b>"],
  ["Comparer sans et avec VX Optic", "Compare without and with VX Optic"],
  ["Les mêmes pas avec Visxeur&nbsp;Audio", "The same steps with Visxeur&nbsp;Audio"],
  ["« Entendre les pas » fait ressortir les pas et calme les explosions. Écoute la différence sur le son le plus dur.", "“Hear footsteps” brings the steps out and calms the explosions. Hear the difference on the hardest sound."],
  ["id=\"sans\">Sans<", "id=\"sans\">Off<"],
  ["id=\"avec\">Avec<", "id=\"avec\">On<"],
  ["\"Duel Visxeur \" + (duel.gagne ? \"gagné\" : \"perdu\") + \" : \" + points(score) + \" points contre \" + points(duel.autre.score) + \". À qui le tour ?\"", "\"Visxeur duel \" + (duel.gagne ? \"won\" : \"lost\") + \": \" + points(score) + \" points to \" + points(duel.autre.score) + \". Who’s next?\""],
  ["\"Défi Visxeur du \" + R.jour.slice(8) + \"/\" + R.jour.slice(5, 7) + \" : \"", "\"Visxeur challenge \" + R.jour.slice(5) + \": \""],
  ["\"tenu jusqu'à l'aube\" : \"tombé à la nuit \"", "\"made it to dawn\" : \"down on night \""],
  ["Et toi, tu tiens combien de nuits ?", "How many nights can you last?"],
  ["Et toi, tu les entends ?", "Can you hear them?"],
  ["\"Mieux que \"", "\"Better than \""],
  ["\" % des joueurs aujourd'hui.\"", "\"% of players today.\""],
  ["Premier score du jour. Les autres devront le battre.", "First score of the day. Now they have to beat it."],
  ["\\u00a0joueurs aujourd'hui, tu en bats\\u00a0", "\\u00a0players today, you beat\\u00a0"],
  ["\"Quelqu'un\\nte vise.\", \"Tu as\\n5 secondes.\"", "\"Someone’s\\naiming at you.\", \"You have\\n5 seconds.\""],
  ["\"Il est\\ndéjà là.\", \"Trouve-le.\"", "\"He’s\\nalready here.\", \"Find him.\""],
  ["\"T'es mort\\nou pas ?\", \"5 secondes\\npour le voir.\"", "\"Dead\\nor not?\", \"5 seconds\\nto see him.\""],
  ["\"Mets\\nton casque.\", \"Il vient\\nd'où ?\"", "\"Put your\\nheadset on.\", \"Where’s he\\ncoming from?\""],
  ["\"Ferme\\nles yeux.\", \"Il arrive\\npar où ?\"", "\"Close\\nyour eyes.\", \"Which way\\nis he coming?\""],
  ["\"Quelqu'un\\napproche.\", \"Casque.\\nMaintenant.\"", "\"Someone’s\\ncoming.\", \"Headset.\\nNow.\""],
  ["Filtre VX Optic, Vision auto à 100 %", "VX Optic filter, Auto vision at 100%"],
  ["\"Il était là.\"", "\"He was there.\""],
  ["\"Celui-là est\\nplus dur.\"", "\"This one is\\nharder.\""],
  ["\"Tu l'avais ?\"", "\"Got him?\""],
  ["5 nuits. Tu tiens jusqu'où ?", "5 nights. How far do you get?"],
  ["Le défi du jour\\nest en bio.", "The link\\nis in my bio."],
  ["5 bruits de pas. Tu fais combien ?", "5 footsteps. What’s your score?"],
  ["\"Il vient d'où ?\"", "\"Which side?\""],
  ["Écris la lettre en commentaire", "Write the letter in the comments"],
  ["Maintenant, avec\\ndes explosions.", "Now, with\\nexplosions."],
  ["\"Et là ?\"", "\"And now?\""],
  ["Le même son,\\navec Visxeur Audio", "The same sound,\\nwith Visxeur Audio"],
  ["« Entendre les pas » activé", "“Hear footsteps” is on"],
  ["Tu l'as vu en combien de secondes ? 👀 Le défi du jour est en bio, dis ton score en commentaire. #gaming #rust #pcgaming #defi #fyp", "How many seconds did it take you? 👀 Today’s challenge is in my bio, tell me your score in the comments. #gaming #rust #pcgaming #challenge #fyp"],
  ["Mets ton casque 🎧 et écris tes deux lettres en commentaire. Le défi du jour est en bio. #gaming #rust #casque #pcgaming #fyp", "Put your headset on 🎧 and write your two letters in the comments. Today’s challenge is in my bio. #gaming #rust #headset #pcgaming #fyp"],
  ["Ce navigateur ne sait pas créer de vidéo. Ouvre cette page avec Chrome ou Edge.", "This browser can’t make videos. Open this page with Chrome or Edge."],
  ["\"defi-visxeur.\"", "\"visxeur-challenge.\""],
  ["Prête. Poste-la, et mets le lien du défi dans ta bio.", "Ready. Post it, and put the challenge link in your bio."],
  ["\"Création : encore \" + Math.ceil(film.duree - t) + \" s, garde cette page ouverte.\"", "\"Making it: \" + Math.ceil(film.duree - t) + \" s left, keep this page open.\""],
  ["Nouvelle vidéo prête.", "New video ready."],
  ["\"Ton pote a fait \"", "\"Your friend scored \""],
  ["\"Ton pote t'attend\", \"La même nuit, en même temps. Le dernier debout gagne, et trois ennemis d'affilée lui envoient un fonceur.\"", "\"Your friend is waiting\", \"The same night, at the same time. Last one standing wins, and three enemies in a row send them a rusher.\""],
  ["\"Accepter le duel\"", "\"Accept the duel\""],
  ["\"Plus tard\"", "\"Later\""],
];
