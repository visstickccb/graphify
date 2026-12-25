// ---------- Défi du jour : /visxeur/defi (public, sans compte ni cookie) ----------
// Cinq nuits où trouver le joueur caché, puis cinq bruits de pas à situer. Le même tirage pour tout le monde chaque jour.
const VX_DEFI_JEUX = ["oeil", "oreille"];
async function vxDefi(env, request, url) {
  if (url.pathname === "/visxeur/defi/score" && request.method === "POST") {
    if (request.headers.get("X-Visxeur") !== "1") return json({ erreur: "Requête refusée." }, 403);
    const d = await request.json().catch(() => ({})), score = d.score;
    if (!VX_DEFI_JEUX.includes(d.jeu) || !Number.isInteger(score) || score < 0 || score > 1000) return json({ erreur: "Score illisible." }, 400);
    await vxTables(env);
    const jour = vxJour(Date.now());
    // shortcut: le score vient du navigateur, sans contrôle ; à revoir le jour où il fait gagner quelque chose
    if (d.premier === true) await env.DB.prepare("INSERT INTO vx_defis (jour, jeu, score, n) VALUES (?, ?, ?, 1) ON CONFLICT(jour, jeu, score) DO UPDATE SET n = n + 1").bind(jour, d.jeu, score).run();
    const r = await env.DB.prepare("SELECT COALESCE(SUM(n), 0) AS joueurs, COALESCE(SUM(CASE WHEN score < ? THEN n END), 0) AS battus FROM vx_defis WHERE jour = ? AND jeu = ?").bind(score, jour, d.jeu).first();
    return json({ joueurs: r.joueurs, battus: r.battus });
  }
  if (request.method !== "GET") return new Response("Introuvable", { status: 404 });
  if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "defi");
  const contre = /^\d{1,4}$/.test(url.searchParams.get("contre") || "") && Number(url.searchParams.get("contre")) <= 1000 ? Number(url.searchParams.get("contre")) : null;
  const reglages = { jour: vxJour(Date.now()), contre, video: url.searchParams.has("video"), adresse: env.URL_BOT + "/visxeur/defi", appli: env.URL_BOT + "/visxeur/telecharger" };
  return new Response("<!doctype html>\n<html lang=\"fr\"><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1,viewport-fit=cover\">" +
    "<title>Trouve celui qui te vise · Défi du jour Visxeur</title>" +
    vxApercu(contre === null ? "Quelqu'un te vise. Tu le vois ?" : "J'ai fait " + contre + " sur 1000. Tu fais mieux ?", "5 nuits, 6 secondes pour trouver le joueur caché. Le même défi pour tout le monde aujourd'hui, gratuit et sans compte.", reglages.adresse) +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700;800&display=swap" rel="stylesheet">' +
    "<style>" + VX_CSS_DEFI + "</style></head><body>" + VX_CORPS_DEFI + "<script>(" + vxDefiPage + ")(" + JSON.stringify(reglages) + ")</script></body></html>",
  { headers: Object.assign({}, VX_ENTETES_DL, { "Content-Security-Policy": VX_ENTETES_DL["Content-Security-Policy"] + "; media-src blob:" }) });
}

const VX_CSS_DEFI = `
:root{--fond:#0b0c0f;--carte:#17191e;--t:#f4f5f7;--d:#a3a9b5;--a:#8ea6ff;--son:#ff7ac0;--oui:#5ee6a8;--non:#ff6b6b}
*{box-sizing:border-box}html{background:var(--fond)}[hidden]{display:none!important}
body{margin:0;color:var(--t);font:16px/1.5 Inter,system-ui,Segoe UI,sans-serif;-webkit-tap-highlight-color:transparent}
.b{display:inline-flex;align-items:center;justify-content:center;min-height:52px;padding:12px 26px;border:0;border-radius:14px;background:#24272e;color:var(--t);font:inherit;font-weight:700;text-decoration:none;cursor:pointer}
.b:hover{filter:brightness(1.1)}.b:disabled{opacity:.55;cursor:default}.b.fort{background:var(--a);color:#101114}.b.son{background:var(--son);color:#101114}
.b:focus-visible,input:focus-visible{outline:3px solid var(--t);outline-offset:3px}
#jeu{height:100vh;height:100dvh;display:grid;place-items:center;overflow:hidden}
#scene{position:relative;height:100%;aspect-ratio:9/16;max-width:100vw;overflow:hidden;background:#05060a;touch-action:manipulation;user-select:none;-webkit-user-select:none}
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
.voile h1{margin:0;font-size:clamp(34px,10vw,46px);line-height:1.04;letter-spacing:-.035em;font-weight:800}.voile p{margin:0;color:#d5d9e2}.voile small{color:var(--d);text-align:center;font-size:14px}
#appel{align-self:flex-start;padding:7px 14px;border-radius:12px;background:var(--a);color:#101114;font-weight:700}
#titre-manche{position:absolute;inset:0;z-index:4;display:grid;place-items:center;background:#05060a;font-size:30px;font-weight:800;letter-spacing:-.02em}
#dit{position:absolute;z-index:3;left:0;right:0;bottom:8%;text-align:center;font-size:24px;font-weight:800;text-shadow:0 2px 14px #000c}#dit small{display:block;font-size:14px;font-weight:600;color:#dfe3ec}
#radar{position:absolute;z-index:3;inset:auto 0 0;padding:0 14px calc(22px + env(safe-area-inset-bottom));display:grid;justify-items:center;gap:16px;text-align:center}
#radar svg{width:100%;max-width:440px;height:auto;overflow:visible}#radar p{margin:0;font-size:21px;font-weight:700;min-height:64px;display:grid;place-items:center}
.zone{fill:#ffffff1f;stroke:#0b0c0f;stroke-width:4;cursor:pointer;transition:fill .15s}.zone:hover{fill:#ffffff38}.zone.oui{fill:var(--oui)}.zone.non{fill:var(--non)}.zone:focus{outline:none}.zone:focus-visible{stroke:#fff;stroke-width:7}#radar.fini .zone{cursor:default}
.page{max-width:1040px;margin:0 auto;padding:36px 22px 64px;display:grid;gap:44px}
.haut{display:grid;gap:26px;align-content:start}
.score{margin:0;font-size:clamp(76px,24vw,128px);line-height:.95;font-weight:800;letter-spacing:-.06em}.score span{margin-left:.35em;font-size:.24em;letter-spacing:-.01em;color:var(--d);font-weight:600}
.rang{margin:0;font-size:21px;font-weight:600;text-wrap:balance}.rang small{display:block;margin-top:4px;color:var(--d);font-size:15px;font-weight:500}
.nuits{display:grid;grid-template-columns:repeat(5,1fr);gap:8px;margin:0;padding:0;list-style:none;text-align:center;font-size:14px;font-weight:600}.nuits canvas{display:block;width:100%;border-radius:12px;margin-bottom:6px}.nuits .non{color:var(--non)}
.actions{display:grid;gap:10px}
.avant{position:relative;aspect-ratio:4/5;border-radius:22px;overflow:hidden;touch-action:pan-y;cursor:ew-resize;background:#05060a}.avant canvas{position:absolute;inset:0;width:100%;height:100%}.avant .dessus{clip-path:inset(0 0 0 var(--x,50%))}
.avant::after{content:"";position:absolute;inset:0 auto 0 var(--x,50%);width:3px;margin-left:-1.5px;background:#fff}.avant b{position:absolute;bottom:14px;padding:5px 11px;border-radius:10px;background:#0b0c0fc9;font-size:13px}.avant b:first-of-type{left:14px}.avant b:last-of-type{right:14px}
.avant input{position:absolute;inset:0;width:100%;height:100%;margin:0;opacity:0;cursor:ew-resize}.avant:focus-within{outline:3px solid var(--t);outline-offset:3px}
h2{margin:0 0 8px;font-size:27px;line-height:1.15;letter-spacing:-.025em}.page p.dit{margin:0 0 16px;color:var(--d)}
.bloc{background:var(--carte);border-radius:22px;padding:26px 24px}
.duo{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-bottom:12px}
#atelier{text-align:center}#atelier canvas{display:block;height:min(66vh,680px);aspect-ratio:9/16;margin:0 auto 22px;border-radius:22px;background:#05060a}#atelier .actions{max-width:420px;margin:0 auto}
@media(min-width:900px){.page.deux{grid-template-columns:1fr 1fr;align-items:start;padding-top:64px}}
@media(prefers-reduced-motion:reduce){#clair.montre{transition:none}#cercle,.rate{animation-duration:.01s}}
`;

const VX_CORPS_DEFI = `
<div id="jeu"><div id="scene">
  <canvas id="sombre" aria-hidden="true"></canvas><canvas id="clair" aria-hidden="true"></canvas>
  <div class="barres" id="barres" hidden></div><div id="cercle" hidden></div><div id="dit" role="status"></div>
  <div class="voile" id="accueil"><span id="appel" hidden></span><h1>Quelqu'un te vise. Trouve-le.</h1><p>5 nuits, 6 secondes chacune. Touche le joueur dès que tu le vois.</p><button class="b fort" id="jouer">Jouer le défi du jour</button><small>Monte la luminosité de ton écran</small></div>
  <div id="titre-manche" hidden></div>
  <div id="radar" hidden><p id="radar-dit" role="status"></p><svg viewBox="0 0 400 212" role="group" aria-label="D'où viennent les pas ?"></svg><button class="b" id="reecouter">Réécouter</button></div>
</div></div>
<main id="resultat" class="page deux" hidden></main>
<main id="atelier" class="page" hidden><canvas id="film" width="1080" height="1920"></canvas><div class="actions"><button class="b fort" id="filmer">Créer la vidéo</button><a class="b fort" id="garder" hidden>Enregistrer la vidéo</a><button class="b" id="autre">Changer de nuits</button><button class="b" id="copier-texte">Copier la description</button><p class="dit" id="film-dit" role="status">19 secondes avec le son, au format TikTok. Garde cette page ouverte pendant la création.</p></div></main>
`;

// Tourne dans le navigateur du joueur : rien ici ne peut lire ce qui est au-dessus
function vxDefiPage(R) {
  "use strict";
  const $ = s => document.querySelector(s), W = 1080, H = 1920, LIMITE = 6;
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

  function nuit(graine, niveau, largeur, bords, force) {
    const r = hasard(graine), entre = (a, b) => a + r() * (b - a), n = NUITS[niveau], c = document.createElement("canvas"), k = largeur / W, U = 1500;
    c.width = largeur; c.height = Math.round(H * k);
    const g = c.getContext("2d", { willReadFrequently: true });
    g.scale(k, k); g.lineCap = g.lineJoin = "round";
    const fondu = (y0, y1, a, b) => { const d = g.createLinearGradient(0, y0, 0, y1); d.addColorStop(0, a); d.addColorStop(1, b); return d; };
    g.fillStyle = fondu(0, H * .5, "#4c5974", "#aebcd4"); g.fillRect(0, 0, W, H);
    for (let i = 0; i < 190; i++) { const y = entre(0, H * .42), d = entre(1.4, 4); g.fillStyle = "rgba(255,255,255," + entre(.25, .9) * (1 - y / (H * .52)) + ")"; g.beginPath(); g.arc(entre(0, W), y, d / 2, 0, 7); g.fill(); }
    { const x = entre(.15, .85) * W, y = entre(.13, .24) * H, halo = g.createRadialGradient(x, y, 20, x, y, 420); halo.addColorStop(0, "rgba(235,240,255,.55)"); halo.addColorStop(1, "rgba(235,240,255,0)"); g.fillStyle = halo; g.fillRect(0, 0, W, H * .6); g.fillStyle = "#e9eefb"; g.beginPath(); g.arc(x, y, 46, 0, 7); g.fill(); }
    const crete = (base, relief) => { const o = [0, 1, 2].map(i => [relief * U * entre(.6, 1) / (i * i + 1), entre(2, 4) * (i * 2 + 1) / W, entre(0, 6.28)]); return x => base * H + o.reduce((s, q) => s + q[0] * Math.sin(q[1] * x + q[2]), 0); };
    const terre = (q, base, haut, bas) => { g.beginPath(); g.moveTo(0, H); for (let x = 0; x <= W + 12; x += 12) g.lineTo(x, q(x)); g.lineTo(W + 12, H); g.closePath(); g.fillStyle = fondu(base * H - 80, base * H + 460, haut, bas); g.fill(); };
    const brume = (y, force) => { const d = g.createLinearGradient(0, y - 130, 0, y + 150); d.addColorStop(0, "rgba(174,188,212,0)"); d.addColorStop(.5, "rgba(174,188,212," + force + ")"); d.addColorStop(1, "rgba(174,188,212,0)"); g.fillStyle = d; g.fillRect(0, y - 130, W, 280); };
    const sapin = (x, y, t, couleur) => {
      g.fillStyle = couleur; g.beginPath(); g.moveTo(x, y - t);
      const cote = s => { const p = []; for (let i = 1; i <= 7; i++) { const l = t * .23 * i / 7 * entre(.8, 1.15), h = y - t + t * .94 * i / 7; p.push([x + s * l, h], [x + s * l * .45, h - t * .035]); } return p; };
      cote(1).forEach(p => g.lineTo(p[0], p[1])); g.lineTo(x + t * .02, y); g.lineTo(x - t * .02, y); cote(-1).reverse().forEach(p => g.lineTo(p[0], p[1])); g.closePath(); g.fill();
    };
    const loin = crete(.40, .06), milieu = crete(.53, .038), pres = crete(.77, .03), pris = [], lampes = [];
    terre(loin, .40, "#8b99b2", "#a3b1c8");
    { const x = entre(.1, .9) * W, y = loin(x), t = 250; g.strokeStyle = "#6d7a93"; g.lineWidth = 3; g.beginPath(); g.moveTo(x - 18, y + 8); g.lineTo(x, y - t); g.lineTo(x + 18, y + 8); for (let i = 1; i < 9; i++) { const f = i / 9, l = 18 * (1 - f); g.moveTo(x - l, y - t * f); g.lineTo(x + l, y - t * f); } g.stroke(); }
    brume(H * .5, .5);
    terre(milieu, .53, "#71809a", "#626f86");
    // pris : ce qui est planté là, [x, haut, bas, demi-largeur]
    for (let i = 0; i < 15; i++) { const x = entre(0, W), v = Math.round(entre(66, 82)), y = milieu(x) + entre(4, 46), t = entre(110, 230); sapin(x, y, t, "rgb(" + (v - 4) + "," + (v + 8) + "," + (v + 28) + ")"); pris.push([x, y - t, y, t * .26]); }
    { // Une base en pierre, avec parfois une fenêtre allumée qui attire l'œil
      const x = entre(.1, .66) * W, a = 92, y = milieu(x + a) + 105, tours = [[0, 1], [1, 2], [2, 1]].slice(0, r() < .5 ? 2 : 3);
      tours.forEach(([i, h]) => { for (let e = 0; e < h; e++) { g.fillStyle = (i + e) % 2 ? "#4a5468" : "#505b70"; g.fillRect(x + i * a, y - (e + 1) * a, a - 3, a - 3); } g.fillStyle = "#3e4757"; g.fillRect(x + i * a - 5, y - h * a - 12, a + 8, 14); pris.push([x + i * a + a / 2, y - h * a - 12, y, a / 2 + 8]); });
      g.fillStyle = "#39414f"; g.fillRect(x + 28, y - 66, 36, 63);
      if (niveau > 1 || r() < .3) lampes.push([x + a * 1.5, y - a * 1.5]);
    }
    // Des souches et des poteaux qui trompent
    for (let i = 0; i < 2 + niveau; i++) { const x = entre(0, W), y = milieu(x) + entre(60, 330), h = entre(40, 84); g.fillStyle = "#4b566a"; g.beginPath(); g.moveTo(x - 13, y); g.lineTo(x - 9, y - h); g.lineTo(x + 8, y - h * entre(.8, 1)); g.lineTo(x + 15, y); g.fill(); pris.push([x, y - h, y, 16]); }
    // Le joueur : sur la colline ou juste devant, jamais derrière un arbre
    const proche = !bords && r() < .35, q = proche ? pres : milieu, haut = n.haut * (proche ? 1.2 : 1), pose = Math.floor(r() * 3), sens = r() < .5 ? 1 : -1;
    let x = 0, y = 0;
    for (let i = 0; i < 400; i++) {
      x = entre(bords ? bords[0] : .1, bords ? bords[1] : .9) * W;
      const de = q(x) + haut * 1.05, a = Math.min(bords ? bords[2] * H : H, proche ? .95 * H : pres(x) - 16);
      y = de < a ? entre(de, a) : de;
      if (de < a && (proche || !pris.some(p => Math.abs(p[0] - x) < haut * .5 + p[3] && p[2] > y - haut * 1.12 && p[1] < y + 6))) break;
    }
    const joueur = couleur => { g.save(); g.translate(x, y); g.scale(sens * haut, haut); g.strokeStyle = couleur; POSES[pose].forEach(m => { g.lineWidth = m[1]; g.beginPath(); m[0].forEach((p, i) => i ? g.lineTo(p[0], p[1]) : g.moveTo(p[0], p[1])); g.stroke(); }); g.restore(); };
    if (!proche) joueur("#353d4b");
    brume(H * .76, .22);
    terre(pres, .77, "#4a5565", "#39424f");
    for (let i = 0; i < 8; i++) {
      const p = entre(0, W); if (Math.abs(p - x) < haut * 1.05) continue;
      if (i < 3) sapin(p, pres(p) + entre(16, 80), entre(300, 480), "#2f3742");
      else { const m = entre(30, 66), s = pres(p); g.fillStyle = "#343c48"; g.beginPath(); g.moveTo(p - m * 1.4, s + m * 1.5); g.quadraticCurveTo(p - m * 1.1, s + m * .2, p - m * .3, s + m * .1); g.quadraticCurveTo(p + m, s - m * .1, p + m * 1.5, s + m * 1.5); g.fill(); }
    }
    if (proche) joueur("#1f242d");
    g.fillStyle = "#232932"; g.beginPath(); for (let p = -6; p < W + 6; p += entre(4, 10)) { const h = entre(26, 84), l = entre(-14, 14); g.moveTo(p - 4, H); g.lineTo(p + 4, H); g.lineTo(p + l, H - h); } g.fill();

    // Comme un jeu la montre de nuit : presque noir, avec un léger grain pour que les tons sombres ne fassent pas de bandes
    const teinte = TEINTES[Math.floor(r() * TEINTES.length)].map(t => t * n.jour), im = g.getImageData(0, 0, c.width, c.height), px = im.data;
    let s = graine | 1;
    for (let i = 0; i < px.length; i += 4) { s ^= s << 13; s ^= s >>> 17; s ^= s << 5; const grain = (s >>> 0) / 4294967296 * 1.8 - .4; for (let j = 0; j < 3; j++) px[i + j] = px[i + j] * teinte[j] + grain; }
    g.putImageData(im, 0, 0);
    lampes.forEach(([lx, ly]) => { g.globalCompositeOperation = "lighter"; const d = g.createRadialGradient(lx, ly, 4, lx, ly, 170); [.34, .2, .105, .045, .012, 0].forEach((f, i) => d.addColorStop(i / 5, "rgba(255,172,82," + f + ")")); g.fillStyle = d; g.fillRect(lx - 170, ly - 170, 340, 340); g.fillStyle = "rgba(255,196,110,.8)"; g.fillRect(lx - 15, ly - 17, 30, 32); g.globalCompositeOperation = "source-over"; });
    return { sombre: c, clair: filtre(c, force || .5), gene: !proche && pris.some(p => Math.abs(p[0] - x) < haut * .5 + p[3] && p[2] > y - haut * 1.12 && p[1] < y + 6), x, y: y - haut * (pose === 2 ? .36 : .5), rayon: haut * .72, boite: [x - haut * .5, y - haut * (pose === 2 ? .74 : 1), x + haut * .5, y] };
  }

  // Vision auto de VX Optic, mêmes formules que l'appli (Auto.h et Filter.h). À 50 % : ce que tout compte gratuit peut régler
  function filtre(source, force) {
    const c = document.createElement("canvas"), g = c.getContext("2d"), px = source.getContext("2d").getImageData(0, 0, source.width, source.height), d = px.data, L = source.width * 4;
    c.width = source.width; c.height = source.height;
    const niveaux = new Uint32Array(256); let tout = 0;
    for (let i = 0; i < 18; i++) for (let p = Math.floor(source.height * (.1 + .8 * (i + .5) / 18)) * L, fin = p + L; p < fin; p += 4) { niveaux[(54 * d[p] + 183 * d[p + 1] + 19 * d[p + 2]) >> 8]++; tout++; }
    let somme = 0, moyen = -1, fort = 255;
    for (let i = 0; i < 256; i++) { somme += niveaux[i]; if (moyen < 0 && somme * 2 >= tout) moyen = i; if (somme * 100 >= tout * 85) { fort = i; break; } }
    const f = (moyen >= 72 ? 0 : doux(Math.log2(80 / (moyen + 8)) / 2.5) * (1 - .6 * doux((fort - 120) / 100))) * force;
    const table = Uint8ClampedArray.from({ length: 256 }, (_, i) => { let x = i / 255; x += .6 * f * x * (1 - x) ** 2; x += 2 * f * x * (1 - x) ** 4; return Math.round(255 * Math.min(1, x) ** (1 / (1 + .25 * f))); });
    for (let i = 0; i < d.length; i += 4) { d[i] = table[d[i]]; d[i + 1] = table[d[i + 1]]; d[i + 2] = table[d[i + 2]]; }
    g.putImageData(px, 0, 0);
    return c;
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
  const PAS_DUREE = 3.4;
  // Quelqu'un approche sur du gravier, à cet angle (0 devant, + à droite), dans le vent et les explosions au loin
  function pas(c, vers, graine, angle, niveau) {
    const r = hasard(graine), t0 = c.currentTime + .12, a = angle * Math.PI / 180, joues = [], fort = c.createGain();
    fort.gain.value = 2.2; fort.connect(vers); vers = fort;
    joues.push(bruit(c, vers, t0, PAS_DUREE, "lowpass", 260, .4, .05 + .045 * niveau, .5));
    for (let i = 0; i < niveau; i++) { const p = c.createStereoPanner(); p.pan.value = r() * 1.6 - .8; p.connect(vers); joues.push(bruit(c, p, t0 + .5 + r() * 2, .9, "lowpass", 130, .7, .3 + .1 * niveau, .012)); }
    for (let i = 0; i < 7; i++) {
      const quand = t0 + .25 + i * .41 + r() * .03, loin = 9 - i * .6, p = c.createPanner();
      p.panningModel = "HRTF"; p.refDistance = 4; p.setPosition(Math.sin(a) * loin, 0, -Math.cos(a) * loin); p.connect(vers);
      joues.push(bruit(c, p, quand, .11, "bandpass", 190 + r() * 40, 1.1, 1.5), bruit(c, p, quand + .012, .13, "bandpass", 2300 + r() * 900, .8, .62), bruit(c, p, quand + .07, .09, "bandpass", 3600 + r() * 900, 1, .3));
    }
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
    vitrine = setInterval(() => { allume = !allume; if (allume) { reveler(n, true); } else { clair.classList.remove("montre"); cercle.hidden = true; } }, 2100);
  }

  // ----- Jeu 1 : trouver le joueur -----
  function chercher(n, i) {
    return new Promise(fini => {
      let depart = performance.now(), perte = 0, clos = false;
      const temps = () => (performance.now() - depart) / 1000 + perte;
      const finir = gagne => { if (clos) return; clos = true; scene.removeEventListener("pointerdown", toucher); const t = Math.min(LIMITE, temps()); fini({ gagne, temps: t, points: gagne ? 100 + Math.round(100 * (1 - t / LIMITE)) : 0 }); };
      function toucher(e) {
        const b = scene.getBoundingClientRect(), x = (e.clientX - b.left) / b.width * W, y = (e.clientY - b.top) / b.height * H, marge = Math.max(24, 20 / b.width * W), z = n.boite;
        if (x > z[0] - marge && x < z[2] + marge && y > z[1] - marge && y < z[3] + marge) return finir(true);
        perte += .7;  // toucher partout coûte du temps
        const m = document.createElement("span"); m.className = "rate"; m.textContent = "−0,7 s"; m.style.cssText = "left:" + x / W * 100 + "%;top:" + y / H * 100 + "%"; scene.append(m); setTimeout(() => m.remove(), 800);
      }
      scene.addEventListener("pointerdown", toucher);
      (function battre() { if (clos) return; remplir(i, Math.min(1, temps() / LIMITE)); if (temps() >= LIMITE) finir(false); else requestAnimationFrame(battre); })();
    });
  }
  async function jouerOeil(graine, compte) {
    clearInterval(vitrine); $("#accueil").hidden = true; $("#resultat").hidden = true; $("#radar").hidden = true; $("#jeu").hidden = false; scrollTo(0, 0);
    const c = son(), manches = [];
    preparerBarres();
    let suite = null;
    for (let i = 0; i < 5; i++) {
      const titre = annoncer("Nuit " + (i + 1) + " sur 5");
      await attendre(30);
      const n = suite || nuit(graine * 10 + i, i, LARGEUR); suite = null;
      montrer(n);
      await titre;
      const m = await chercher(n, i);
      manches.push(m);
      barres.children[i].className = m.gagne ? "oui" : "non"; remplir(i, 1);
      (m.gagne ? trouve : perdu)(c);
      dit.innerHTML = (m.gagne ? "Trouvé en " + virgule(m.temps, 1) + " s" : "Il était là") + "<small>La lumière, c'est le filtre de VX Optic</small>";
      reveler(n, m.gagne);
      const pause = attendre(1900);
      await attendre(700);
      if (i < 4) suite = nuit(graine * 10 + i + 1, i + 1, LARGEUR);
      await pause;
    }
    barres.hidden = true; dit.textContent = "";
    finirPartie("oeil", graine, manches, compte);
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
  function finirPartie(jeu, graine, manches, compte) {
    const score = manches.reduce((s, m) => s + m.points, 0);
    if (compte) {
      const hier = new Date(Date.parse(R.jour) - 864e5).toISOString().slice(0, 10), s = memoire.serie || {};
      if (s.jour !== R.jour) memoire.serie = { jour: R.jour, n: s.jour === hier ? s.n + 1 : 1 };
      memoire[jeu] = { jour: R.jour, score, manches };
      retenir();
    }
    resultat(jeu, graine, score, manches, compte, compte);
  }
  const carres = manches => manches.map(m => m.gagne ? (m.temps > 2.5 ? "🟨" : "🟩") : m.presque ? "🟨" : "🟥").join("");
  async function partager(bouton, texte, lien) {
    const donnees = { text: texte, url: lien };
    if (navigator.share && telephone) { try { await navigator.share(donnees); return; } catch (e) { if (e.name === "AbortError") return; } }
    const avant = bouton.textContent;
    try { await navigator.clipboard.writeText(texte + "\n" + lien); bouton.textContent = "Copié, colle-le à ton pote"; setTimeout(() => { bouton.textContent = avant; }, 2200); } catch (e) { prompt("Copie ce texte :", texte + " " + lien); }
  }
  function boutonAppli() { return telephone ? '<button class="b fort" data-pc>M\'envoyer le lien pour mon PC</button>' : '<a class="b fort" href="' + R.appli + '#optic">Télécharger VX Optic</a>'; }
  function lierAppli(m) { m.querySelectorAll("[data-pc]").forEach(b => b.addEventListener("click", () => { fetch("/visxeur/telecharger/clic", { method: "POST", keepalive: true, headers: { "X-Visxeur": "1", "Content-Type": "application/json" }, body: '{"app":"envoi"}' }).catch(() => {}); partager(b, "À ouvrir sur mon PC :", R.appli); })); }

  async function resultat(jeu, graine, score, manches, compte, premier) {
    const m = $("#resultat"), oeil = jeu === "oeil", autre = oeil ? "oreille" : "oeil", contre = oeil && compte ? R.contre : null;
    const reste = contre === null ? "" : score > contre ? "Tu bats ton pote de " + (score - contre) + " points." : score === contre ? "Égalité avec ton pote." : "Il te manque " + (contre - score) + " points pour battre ton pote.";
    m.innerHTML = '<div class="haut"><p class="score">' + score + "<span> / 1000</span></p>" +
      '<p class="rang"><span id="rang">' + (compte ? reste || "&nbsp;" : "Entraînement : ce score ne compte pas.") + "</span><small>" + (compte ? (memoire.serie && memoire.serie.n > 1 ? "Série : " + memoire.serie.n + " jours. " : "") + "Nouveau défi demain." : "") + "</small></p>" +
      (oeil ? '<ol class="nuits">' + manches.map(x => '<li class="' + (x.gagne ? "" : "non") + '"><canvas width="220" height="220"></canvas>' + (x.gagne ? virgule(x.temps, 1) + " s" : "Raté") + "</li>").join("") + "</ol>"
        : '<ol class="nuits">' + manches.map(x => '<li class="' + (x.gagne ? "" : "non") + '" style="font-size:26px">' + (x.gagne ? "✓" : x.presque ? "≈" : "✗") + '<span style="display:block;font-size:13px">' + ZONES[x.zone][0] + "</span></li>").join("") + "</ol>") +
      '<div class="actions"><button class="b ' + (oeil ? "fort" : "son") + '" id="defier">Défier un pote</button>' +
      (duJour(autre) ? "" : '<button class="b ' + (oeil ? "son" : "fort") + '" id="autre-jeu">' + (oeil ? "Et à l'oreille ? Mets ton casque" : "Et à l'œil ? Trouve le joueur") + "</button>") +
      '<button class="b" id="entrainer">M\'entraîner sur ' + (oeil ? "d'autres nuits" : "d'autres sons") + "</button></div></div>" +
      (oeil ? '<div><h2>La même nuit avec VX&nbsp;Optic</h2><p class="dit">Vision auto éclaire le sombre sans toucher au reste. Gratuit, sur Windows 10 et 11.</p><div class="avant" style="margin-bottom:14px"><canvas></canvas><canvas class="dessus"></canvas><b>Sans</b><b>Avec</b><input type="range" min="0" max="100" value="50" aria-label="Comparer sans et avec VX Optic"></div><div class="actions">' + boutonAppli() + "</div></div>"
        : '<div class="bloc"><h2>Les mêmes pas avec Visxeur&nbsp;Audio</h2><p class="dit">« Entendre les pas » fait ressortir les pas et calme les explosions. Écoute la différence sur le son le plus dur.</p><div class="duo"><button class="b" id="sans">Sans</button><button class="b" id="avec">Avec</button></div><div class="actions">' + boutonAppli().replace("VX Optic", "Visxeur Audio").replace("#optic", "#audio").replace("b fort", "b son") + "</div></div>");
    $("#jeu").hidden = true; m.hidden = false; scrollTo(0, 0);
    lierAppli(m);
    $("#defier").onclick = e => partager(e.currentTarget, "Défi Visxeur du " + R.jour.slice(8) + "/" + R.jour.slice(5, 7) + " : " + score + "/1000\n" + carres(manches) + "\n" + (oeil ? "Et toi, tu les vois ?" : "Et toi, tu les entends ?"), R.adresse + (oeil ? "?contre=" + score : ""));
    $("#entrainer").onclick = () => (oeil ? jouerOeil : jouerOreille)(1 + Math.floor(Math.random() * 1e8), false);
    if ($("#autre-jeu")) $("#autre-jeu").onclick = () => (oeil ? jouerOreille : jouerOeil)(graineDuJour, true);
    if (oeil) {
      const cadre = m.querySelector(".avant"), toiles = cadre.querySelectorAll("canvas"), vignettes = m.querySelectorAll(".nuits canvas");
      cadre.querySelector("input").oninput = e => cadre.style.setProperty("--x", e.target.value + "%");
      for (let i = 4; i >= 0; i--) {
        await attendre(20);
        if (!m.contains(cadre)) return;
        const n = nuit(graine * 10 + i, i, LARGEUR), k = LARGEUR / W, cote = 330;
        const gauche = Math.min(W - cote, Math.max(0, n.x - cote / 2)), g = vignettes[i].getContext("2d");
        g.drawImage(n.clair, gauche * k, (n.y - cote / 2) * k, cote * k, cote * k, 0, 0, 220, 220);
        if (i === 4) { const h = W * 5 / 4, haut = Math.min(H - h, Math.max(0, n.y - h / 2)); [n.sombre, n.clair].forEach((s, j) => { const t = toiles[j]; t.width = LARGEUR; t.height = LARGEUR * 5 / 4; t.getContext("2d").drawImage(s, 0, haut * k, LARGEUR, h * k, 0, 0, t.width, t.height); }); }
      }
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
  const FILM = 19, BORDS = [.14, .74, .76];
  let nuits = [];
  function tirer() { const g = Math.floor(Math.random() * 1e8); nuits = [nuit(g, 1, W, BORDS, 1), nuit(g + 1, 2, W, BORDS, 1)]; image($("#film").getContext("2d"), 1); }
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
    if (t < 2.2) { g.drawImage(nuits[0].sombre, 0, 0, W, H); ecrire(g, t < 1.15 ? "Quelqu'un\nte vise." : "Tu as\n5 secondes.", 560, 142); }
    else if (t < 10) { chasse(g, nuits[0], t - 2.2, 5); if (t > 7.9) legende(g, "Il était là."); }
    else if (t < 11) ecrire(g, "Celui-là est\nplus dur.", H / 2 - 160, 128);
    else if (t < 16.2) { chasse(g, nuits[1], t - 11, 3.4); if (t > 15.1) legende(g, "Tu l'avais ?"); }
    else {
      const e = doux((t - 16.2) / .45), y = 640;
      g.globalAlpha = e;
      g.fillStyle = "#1a1d26"; g.beginPath(); g.roundRect(W / 2 - 120, y - 120, 240, 240, 56); g.fill();
      g.strokeStyle = "#8ea6ff"; g.lineWidth = 25; g.lineCap = "round"; g.beginPath(); g.arc(W / 2, y, 65, .62, .62 + 5.36 * e); g.stroke(); g.fillStyle = "#fff"; g.beginPath(); g.arc(W / 2, y, 21, 0, 7); g.fill();
      ecrire(g, "Le défi du jour\nest en bio.", 930, 116); ecrire(g, "5 nuits. Combien tu en trouves ?", 1210, 50, "#a3b0d6");
      g.globalAlpha = 1;
    }
  }
  function bande(c, vers, t0) {
    bruit(c, vers, t0, FILM, "lowpass", 240, .4, .09, .6);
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
    const t0 = c.currentTime + .15; image(g, 0); mag.start(); bande(c, haut, t0);
    (function battre() { const t = c.currentTime - t0; if (t >= FILM) return mag.stop(); image(g, Math.max(0, t)); parole.textContent = "Création : encore " + Math.ceil(FILM - t) + " s, garde cette page ouverte."; requestAnimationFrame(battre); })();
  }

  // ----- Départ -----
  if (R.video) {
    $("#jeu").hidden = true; $("#atelier").hidden = false;
    document.fonts.load("800 100px Inter").then(tirer, tirer);
    $("#filmer").onclick = filmer;
    $("#autre").onclick = () => { $("#garder").hidden = true; $("#filmer").hidden = false; $("#filmer").disabled = false; $("#film-dit").textContent = "Nouvelles nuits prêtes."; tirer(); };
    $("#copier-texte").onclick = e => partager(e.currentTarget, "Tu l'as vu en combien de secondes ? 👀 Le défi du jour est en bio, dis ton score en commentaire. #gaming #rust #pcgaming #defi #fyp", R.adresse);
    window.vxFilm = { image, bande, FILM, pas, egaliseur, nuit, nuits: () => nuits };  // pour fabriquer la même vidéo image par image (tests)
    return;
  }
  if (R.contre !== null) { const a = $("#appel"); a.textContent = "Ton pote a fait " + R.contre; a.hidden = false; }
  const fait = duJour("oeil");
  if (fait) { resultat("oeil", graineDuJour, fait.score, fait.manches, true, false); return; }
  accueillir();
  $("#jouer").onclick = () => jouerOeil(graineDuJour, true);
}
