// ---------- Vole un réticule : /visxeur/reticules, /visxeur/crosshairs en anglais (public, sans compte ni cookie) ----------
// Des réticules tout prêts, dessinés par nous avec les seuls réglages de Valorant. Tu les essaies sur des cibles, tu copies le code.
// [clé, nom FR, nom EN, fond (0 nuit, 1 neige, 2 sable, 3 forêt), code]. Les huit premiers servent à viser, les autres à rire.
const VX_VOLER_POUR_VISER = 8;
const VX_A_VOLER = [
  ["classique", "Le classique", "The classic", 0, "0;P;c;1;h;0;0l;4;0o;2;0a;1;0f;0;1b;0"],
  ["point", "Le point", "The dot", 3, "0;P;c;5;o;1;d;1;z;3;0b;0;1b;0"],
  ["fil", "Le fil", "The thread", 0, "0;P;c;5;h;0;0t;1;0l;5;0a;1;0f;0;1b;0"],
  ["collee", "La croix collée", "The tight cross", 2, "0;P;h;0;0l;3;0o;0;0a;1;0f;0;1b;0"],
  ["croix-point", "Croix et point", "Cross and dot", 3, "0;P;c;4;o;1;d;1;0l;3;0o;4;0a;1;0f;0;1b;0"],
  ["discrete", "La discrète", "The tiny one", 0, "0;P;c;1;h;0;0t;1;0l;2;0o;1;0a;1;0f;0;1b;0"],
  ["grande", "La grande", "The long one", 1, "0;P;c;7;h;0;0t;1;0l;12;0o;4;0a;1;0f;0;1b;0"],
  ["horizon", "L'horizon", "The horizon", 3, "0;P;c;5;h;0;d;1;0v;0;0g;1;0a;1;0f;0;1b;0"],
  ["robot", "Le robot", "The robot", 0, "0;P;c;1;h;0;0t;4;0l;2;0v;0;0g;1;0o;2;0a;1;0f;0;1t;10;1o;6;1a;1;1m;0;1f;0"],
  ["lunettes", "Les lunettes", "The shades", 1, "0;P;c;8;u;111111FF;h;0;b;1;0t;5;0v;0;0g;1;0o;1;0a;1;0f;0;1t;1;1l;10;1v;0;1g;1;1o;0;1a;1;1m;0;1f;0"],
  ["fleur", "La fleur", "The flower", 0, "0;P;c;6;h;0;d;1;0t;4;0l;4;0o;2;0a;1;0f;0;1b;0"],
  ["flocon", "Le flocon", "The snowflake", 3, "0;P;c;5;h;0;0t;1;0l;8;0o;0;0a;1;0f;0;1t;5;1l;1;1o;4;1a;1;1m;0;1f;0"],
  ["shuriken", "Le shuriken", "The shuriken", 0, "0;P;h;0;0t;6;0l;4;0o;1;0a;1;0f;0;1l;4;1o;5;1a;1;1m;0;1f;0"],
  ["bonbon", "Le bonbon", "The candy", 1, "0;P;c;6;h;0;d;1;z;6;0t;6;0l;1;0a;1;0f;0;1t;8;1l;3;1v;0;1g;1;1o;6;1a;0.6;1m;0;1f;0"],
  ["etoile", "L'étoile", "The star", 0, "0;P;c;4;h;0;0t;6;0l;3;0o;0;0a;1;0f;0;1l;4;1o;3;1a;1;1m;0;1f;0"],
  ["haltere", "L'haltère", "The dumbbell", 1, "0;P;c;7;h;0;0v;0;0g;1;0o;0;0a;1;0f;0;1t;8;1l;3;1v;0;1g;1;1o;6;1a;1;1m;0;1f;0"],
  ["cible", "La cible", "The target", 1, "0;P;c;7;h;0;d;1;0t;10;0l;1;0o;5;0a;1;0f;0;1b;0"],
  ["fenetre", "La fenêtre", "The window", 3, "0;P;h;0;0l;5;0o;0;0a;1;0f;0;1t;10;1o;5;1a;1;1m;0;1f;0"],
  ["radar", "Le radar", "The radar", 0, "0;P;c;1;h;0;d;1;0t;10;0l;1;0o;5;0a;1;0f;0;1l;5;1o;8;1a;1;1m;0;1f;0"],
  ["manette", "La manette", "The D-pad", 2, "0;P;o;1;0t;6;0l;5;0a;1;0f;0;1b;0"],
  ["anneau", "L'anneau", "The ring", 3, "0;P;c;5;h;0;0t;6;0l;1;0o;6;0a;1;0f;0;1t;10;1l;1;1o;5;1a;1;1m;0;1f;0"],
  ["portail", "Le portail", "The portal", 0, "0;P;c;6;h;0;0t;6;0l;1;0a;1;0f;0;1t;10;1o;8;1a;0.7;1m;0;1f;0"],
  ["soin", "Le soin", "The medic", 0, "0;P;c;1;h;0;0t;4;0o;0;0a;1;0f;0;1b;0"],
  ["carre", "Le carré", "The square", 0, "0;P;c;1;h;0;0t;10;0l;1;0o;5;0a;1;0f;0;1b;0"],
];

// Les traits d'un code Valorant, en pixels autour du centre : [x, y, largeur, hauteur, opacité]. Les valeurs de départ sont celles du jeu
function vxTraits(code) {
  const x = { c: 0, h: 1, t: 1, o: 0.5, d: 0, z: 2, a: 1, "0b": 1, "0t": 2, "0l": 6, "0v": 6, "0g": 0, "0o": 3, "0a": 0.8, "1b": 1, "1t": 2, "1l": 2, "1v": 2, "1g": 0, "1o": 10, "1a": 0.35 }, t = code.split(";"), r = [];
  for (let i = 2; i < t.length; i += 2) x[t[i]] = t[i] === "u" ? t[i + 1] : Number(t[i + 1]);
  if (x.d) r.push([-(x.z >> 1), -(x.z >> 1), x.z, x.z, x.a]);
  for (const s of "01") {
    const e = x[s + "t"], o = x[s + "o"], l = x[s + "l"], v = x[s + "g"] ? x[s + "v"] : l, a = x[s + "a"], b = -(e >> 1), p = o + (e & 1 && o ? 1 : 0), m = e & 1 && !o ? 1 : 0;  // un trait impair est centré sur un pixel : pareil des deux côtés
    if (!x[s + "b"]) continue;
    if (l) r.push([-o - l, b, l, e, a], [p, b, l + m, e, a]);
    if (v) r.push([b, -o - v, e, v, a], [b, p, e, v + m, a]);
  }
  return { couleur: x.c > 7 ? "#" + x.u.slice(0, 6) : ["#ffffff", "#00ff00", "#7fff00", "#dfff00", "#ffff00", "#00ffff", "#ff00ff", "#ff0000"][x.c], bord: x.h ? x.t : 0, noir: x.o, traits: r };
}
const vxTraitsSvg = code => {
  const r = vxTraits(code), b = r.bord, un = (t, m, c, o) => '<rect x="' + (t[0] - m) + '" y="' + (t[1] - m) + '" width="' + (t[2] + 2 * m) + '" height="' + (t[3] + 2 * m) + '" fill="' + c + '" opacity="' + o + '"/>';
  return '<svg viewBox="-17 -17 34 34" shape-rendering="crispEdges" aria-hidden="true">' + (b ? r.traits.map(t => un(t, b, "#000", r.noir)).join("") : "") + r.traits.map(t => un(t, 0, r.couleur, t[4])).join("") + "</svg>";
};

const VX_VOLER = {
  titre: ["Codes de réticule Valorant et CS2 à copier : %n modèles à essayer · Visxeur", "Valorant and CS2 crosshair codes to copy: %n to try · Visxeur"],
  resume: ["Le point, la croix fine, le robot, la fleur, les lunettes… Essaie chaque réticule sur des cibles, puis copie son code. Gratuit, sans compte.", "The dot, the thin cross, the robot, the flower, the shades… Try every crosshair on targets, then copy its code. Free, no account."],
  apercu: ["Vole un réticule", "Steal a crosshair"], recu: ["Vole mon réticule : %s", "Steal my crosshair: %s"],
  langue: ["English", "Français"], creer: ["Créer le mien", "Make mine"], telecharger: ["Télécharger", "Download"],
  h1: ["Vole un réticule.", "Steal a crosshair."], intro: ["Essaie-le sur les cibles, puis copie son code.", "Try it on the targets, then copy its code."],
  viser: ["Pour gagner", "To win"], rire: ["Pour rire", "For fun"], essayer: ["Essayer %s", "Try %s"],
  valorant: ["Copier pour Valorant", "Copy for Valorant"], cs2: ["Copier pour CS2", "Copy for CS2"], copier: ["Copier le code", "Copy the code"], copie: ["Copié", "Copied"], partager: ["L'envoyer à un pote", "Send it to a friend"], lien: ["Lien copié", "Link copied"],
  depart: ["Touche 10 têtes", "Hit 10 heads"], tete: ["Tête", "Head"], corps: ["Corps", "Body"], reste: ["encore %n", "%n to go"],
  fini: ["10 têtes en %t s", "10 heads in %t s"], precis: ["%p % de tirs dans la tête", "%p% of shots on the head"], rapide: ["Ton plus rapide pour l'instant : %s", "Your fastest so far: %s"], encore: ["Rejouer", "Play again"], autre: ["Essaie un autre réticule : tu vises peut-être mieux avec.", "Try another crosshair: you may aim better with it."],
  questions: [[
    ["Où coller le code dans Valorant ?", "Paramètres, onglet Réticule, puis « Importer le code de profil »."],
    ["Et dans CS2 ?", "Paramètres, Jeu, Réticule, puis « Partager ou importer ». Seuls les réticules simples existent dans CS2 : le robot ou la fleur ne marchent que dans Valorant."],
    ["Je peux être banni pour ça ?", "Non. Ce sont les réglages du jeu lui-même, rien d'autre n'est installé."],
    ["Je veux changer la couleur ou la taille.", 'Colle le code dans le <a href="/visxeur/reticule">créateur de réticule</a>, règle-le, et reprends ton code.'],
  ], [
    ["Where do I paste the code in Valorant?", "Settings, Crosshair tab, then “Import profile code”."],
    ["And in CS2?", "Settings, Game, Crosshair, then “Share or import”. Only the simple crosshairs exist in CS2: the robot and the flower only work in Valorant."],
    ["Can I get banned for this?", "No. These are the game's own settings, nothing else is installed."],
    ["I want another colour or size.", 'Paste the code in the <a href="/visxeur/crosshair">crosshair maker</a>, tune it, and take your new code.'],
  ]],
};
const VX_VOLER_ADRESSES = ["/visxeur/reticules", "/visxeur/crosshairs"];

async function vxVolerPage(env, request, url) {
  if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "reticules");
  const en = url.pathname === VX_VOLER_ADRESSES[0] ? 0 : 1, x = {}, M = vxMire(), adresses = VX_VOLER_ADRESSES.map(p => env.URL_BOT + p), recu = VX_A_VOLER.find(r => r[0] === url.searchParams.get("n")), suite = recu ? "?n=" + recu[0] : "";
  for (const k in VX_VOLER) x[k] = VX_VOLER[k][en];
  // CS2 n'a que les croix simples et le point : pas de deuxième rang de traits, pas de longueurs différentes
  const liste = VX_A_VOLER.map(r => ({ n: r[0], nom: r[1 + en], code: r[4], fond: r[3], cs2: /;1b;0$/.test(r[4]) && !/;0g;1/.test(r[4]) && !/;0t;(4|6|10)/.test(r[4]) ? M.versCS2(M.lire(r[4], 1080).v, 1080) : null }));
  const carte = r => '<div class="vol"><button type="button" class="f' + r.fond + '" data-n="' + r.n + '" aria-label="' + vxEsc(x.essayer.replace("%s", r.nom)) + '">' + vxTraitsSvg(r.code) + '<i hidden></i></button><h3>' + r.nom + "</h3><code>" + r.code + '</code><button type="button" class="copier" data-copie="' + r.n + '">' + x.copier + "</button></div>";
  return new Response('<!doctype html>\n<html lang="' + ["fr", "en"][en] + '"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">' +
    "<title>" + x.titre.replace("%n", liste.length) + "</title>" + vxApercu(recu ? x.recu.replace("%s", recu[1 + en]) : x.apercu, x.resume, adresses[en] + suite) + '<link rel="canonical" href="' + adresses[en] + '"><link rel="alternate" hreflang="fr" href="' + adresses[0] + '"><link rel="alternate" hreflang="en" href="' + adresses[1] + '">' +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700;800&display=swap" rel="stylesheet">' +
    "<style>" + VX_CSS_RETICULE + VX_CSS_VOLER + "</style></head><body>" +
    '<header><b>Visxeur</b><nav><a href="' + adresses[1 - en] + suite + '" hreflang="' + ["en", "fr"][en] + '">' + x.langue + '</a><a href="/visxeur/' + ["reticule", "crosshair"][en] + '">' + x.creer + '</a><a href="/visxeur/' + ["telecharger", "download"][en] + '">' + x.telecharger + "</a></nav></header>" +
    "<main><h1>" + x.h1 + '</h1><p class="intro">' + x.intro + "</p>" +
    '<div id="stand"><canvas></canvas><p id="etat" aria-live="polite"></p><div id="fin" hidden><b></b><p></p><button type="button">' + x.encore + "</button></div></div>" +
    '<div id="pris"><b></b><button type="button" id="valorant">' + x.valorant + '</button><button type="button" id="cs2">' + x.cs2 + '</button><button type="button" id="pote">' + x.partager + "</button></div>" +
    "<h2>" + x.viser + '</h2><div class="vols">' + liste.slice(0, VX_VOLER_POUR_VISER).map(carte).join("") + "</div><h2>" + x.rire + '</h2><div class="vols">' + liste.slice(VX_VOLER_POUR_VISER).map(carte).join("") + "</div>" +
    '<section class="questions">' + x.questions.map(q => "<h3>" + q[0] + "</h3><p>" + q[1] + "</p>").join("") + "</section>" + vxAutres(en, "reticules") + "</main>" +
    "<script>(" + vxVolerJeu + ")(" + vxTraits + "," + JSON.stringify({ liste, n: recu ? recu[0] : liste[0].n, adresse: adresses[en], en, ...Object.fromEntries(["copier", "copie", "valorant", "cs2", "partager", "lien", "recu", "depart", "tete", "corps", "reste", "fini", "precis", "rapide", "autre"].map(k => [k, x[k]])) }) + ")</script></body></html>",
  { headers: VX_ENTETES_DL });
}

function vxVolerJeu(traits, X) {
  "use strict";
  const un = s => document.querySelector(s), tous = s => Array.from(document.querySelectorAll(s)), stand = un("#stand"), toile = stand.firstChild, g = toile.getContext("2d"), TEL = matchMedia("(pointer: coarse)").matches, FONT = "Inter,system-ui,sans-serif";
  const nombre = (n, d) => n.toLocaleString(X.en ? "en-US" : "fr-FR", { minimumFractionDigits: d, maximumFractionDigits: d });
  let W = 0, H = 0, dpr = 1, decor = null, pris = null, dessin = null, vise = null, cible = null, mots = [], touches = 0, tirs = 0, debut = 0, boucle = 0, son = null, fini = false;
  const temps = {};
  // Où un robot peut sortir : tête en x et y, rayon, et la hauteur sous laquelle un obstacle le cache (parts de la largeur et de la hauteur)
  const PLACES = [[.1, .5, .021, .62], [.235, .55, .026, .66], [.385, .36, .013, .56], [.5, .36, .013, .56], [.615, .36, .013, .56], [.755, .53, .024, .64], [.9, .44, .019, .57], [.42, .165, .015, .2], [.6, .165, .015, .2]];

  function peindreDecor() {
    dpr = Math.min(3, window.devicePixelRatio || 1); W = stand.clientWidth; H = stand.clientHeight;
    toile.width = W * dpr; toile.height = H * dpr;
    decor = document.createElement("canvas"); decor.width = toile.width; decor.height = toile.height;
    const d = decor.getContext("2d"), r = (x, y, l, h, c) => { d.fillStyle = c; d.fillRect(x * W, y * H, l * W + .5, h * H + .5); };
    d.scale(dpr, dpr);
    r(0, 0, 1, .2, "#8fd3ff"); r(0, .2, 1, .48, "#e9dcc3"); r(0, .2, 1, .035, "#cdbb98"); r(0, .56, 1, .44, "#b9a684"); r(0, .56, 1, .02, "#a3906e");
    [.33, .445, .56].forEach(x => { r(x, .27, .11, .29, "#4a5670"); r(x + .012, .295, .086, .265, "#2c3650"); });
    r(0, .3, .06, .26, "#d8c8a8"); r(.94, .27, .06, .3, "#d8c8a8");
    const caisse = (x, y, l, h, c, o, b) => { r(x, y, l, h, c); r(x, y, l, .03, b); r(x, y + h - .025, l, .025, o); r(x + l * .46, y + .03, l * .08, h - .055, o); };
    caisse(.03, .62, .14, .26, "#e8794a", "#c65f33", "#ff9a6b"); caisse(.17, .66, .15, .3, "#3aa0a0", "#2b8080", "#5cc4c4"); caisse(.68, .64, .16, .3, "#e8794a", "#c65f33", "#ff9a6b"); caisse(.84, .57, .13, .24, "#3aa0a0", "#2b8080", "#5cc4c4");
  }
  function sortir() {
    const avant = cible, loin = PLACES.filter(p => !avant || Math.abs(p[0] - avant.p[0]) > .16);
    cible = { p: loin[Math.floor(Math.random() * loin.length)], ne: performance.now() };
  }
  const place = (t) => { const [x, y, r, bas] = cible.p, a = Math.min(1, (t - cible.ne) / 130), R = Math.max(r * W, 7); return { x: x * W, y: y * H + (1 - a) * (1 - a) * R * 5, r: R, bas: bas * H }; };

  function image() {
    boucle = 0;
    const t = performance.now();
    g.setTransform(1, 0, 0, 1, 0, 0); g.drawImage(decor, 0, 0); g.setTransform(dpr, 0, 0, dpr, 0, 0);
    if (cible) {
      const c = place(t), r = c.r;
      g.save(); g.beginPath(); g.rect(0, 0, W, c.bas); g.clip();
      g.fillStyle = "#c22f3f"; g.beginPath(); g.roundRect(c.x - r * 1.75, c.y + r * 1.25, r * 3.5, r * 6, r * .9); g.fill();
      g.fillStyle = "#8d1f2d"; g.fillRect(c.x - r * .5, c.y + r * .7, r, r * .8);
      g.fillStyle = "#ff4d5e"; g.beginPath(); g.arc(c.x, c.y, r, 0, 7); g.fill();
      g.fillStyle = "#fff"; g.fillRect(c.x - r * .62, c.y - r * .28, r * 1.24, r * .42);
      g.restore();
    }
    mots = mots.filter(m => t - m.ne < 600);
    for (const m of mots) { const a = (t - m.ne) / 600; g.globalAlpha = 1 - a * a; g.font = "800 " + (TEL ? 18 : 22) + "px " + FONT; g.textAlign = "center"; g.fillStyle = m.bon ? "#0d7a45" : "#7a2230"; g.fillText(m.texte, m.x, m.y - 26 - 24 * a); g.globalAlpha = 1; }
    if (vise && !fini) {
      // Un pixel du jeu pour un pixel de l'écran ; deux fois plus gros sur un téléphone
      const k = Math.max(1, Math.round(dpr * (TEL ? 2 : 1))), cx = Math.round(vise.x * dpr), cy = Math.round(vise.y * dpr), b = dessin.bord;
      g.setTransform(1, 0, 0, 1, 0, 0);
      if (b) { g.globalAlpha = dessin.noir; g.fillStyle = "#000"; for (const r of dessin.traits) g.fillRect(cx + (r[0] - b) * k, cy + (r[1] - b) * k, (r[2] + 2 * b) * k, (r[3] + 2 * b) * k); }
      g.fillStyle = dessin.couleur; for (const r of dessin.traits) { g.globalAlpha = r[4]; g.fillRect(cx + r[0] * k, cy + r[1] * k, r[2] * k, r[3] * k); }
      g.globalAlpha = 1;
    }
    if (mots.length || (cible && t - cible.ne < 200)) redessiner();
  }
  function redessiner() { if (!boucle) boucle = requestAnimationFrame(image); }

  function bip(f, d) {
    try {
      son = son || new (window.AudioContext || window.webkitAudioContext)();
      const o = son.createOscillator(), v = son.createGain(), t = son.currentTime;
      o.frequency.setValueAtTime(f, t); o.frequency.exponentialRampToValueAtTime(f / 2, t + d); v.gain.setValueAtTime(.12, t); v.gain.exponentialRampToValueAtTime(.001, t + d);
      o.connect(v).connect(son.destination); o.start(t); o.stop(t + d);
    } catch (e) { /* sans son */ }
  }
  function etat() { un("#etat").textContent = fini ? "" : debut ? X.reste.replace("%n", 10 - touches) : X.depart; }
  function recommencer() { touches = tirs = debut = 0; fini = false; mots = []; un("#fin").hidden = true; stand.classList.remove("fini"); sortir(); etat(); redessiner(); }
  function terminer(t) {
    const s = (t - debut) / 1000;
    fini = true; cible = null; mots = []; stand.classList.add("fini");
    temps[pris] = Math.min(temps[pris] || 1e9, s);
    tous("[data-n]").forEach(b => { const m = temps[b.dataset.n], i = b.lastChild; i.hidden = !m; if (m) i.textContent = nombre(m, 1) + " s"; });
    const mieux = Object.keys(temps).sort((a, b) => temps[a] - temps[b])[0];
    un("#fin b").textContent = X.fini.replace("%t", nombre(s, 1));
    un("#fin p").textContent = X.precis.replace("%p", Math.round(1000 / tirs)) + ". " + (Object.keys(temps).length > 1 ? X.rapide.replace("%s", X.liste.find(l => l.n === mieux).nom) : X.autre);
    un("#fin").hidden = false; etat(); bip(880, .3);
  }
  function tirer(x, y) {
    if (fini || !cible) return;
    const t = performance.now(), c = place(t), d = Math.hypot(x - c.x, y - c.y);
    if (debut) tirs++;
    if (d <= c.r * 1.08 + (TEL ? 6 : 0) && y < c.bas) {
      if (!debut) debut = t; else touches++;  // la première tête lance le chrono
      mots.push({ x: c.x, y: c.y, ne: t, bon: true, texte: X.tete }); bip(1200, .09);
      if (touches >= 10) terminer(t); else { sortir(); etat(); }
    } else {
      const corps = Math.abs(x - c.x) < c.r * 1.75 && y > c.y && y < c.bas;
      if (corps) mots.push({ x, y, ne: t, bon: false, texte: X.corps });
      bip(160, .08);
    }
    redessiner();
  }
  function prendre(n, monter) {
    const r = X.liste.find(l => l.n === n);
    pris = n; dessin = traits(r.code);
    un("#pris b").textContent = r.nom; un("#cs2").hidden = !r.cs2;
    tous("[data-n]").forEach(b => b.setAttribute("aria-pressed", b.dataset.n === n));
    if (!vise) vise = { x: W / 2, y: H * .5 };
    recommencer();
    if (monter) { const c = stand.getBoundingClientRect(); if (c.top < 0 || c.bottom > innerHeight) scrollTo({ top: scrollY + c.top - 12, behavior: matchMedia("(prefers-reduced-motion: reduce)").matches ? "auto" : "smooth" }); }
  }
  async function copier(texte, bouton, avant, apres) {
    try { await navigator.clipboard.writeText(texte); } catch (e) { prompt(avant, texte); return; }
    bouton.textContent = apres; setTimeout(() => { bouton.textContent = avant; }, 1500);
  }
  const ou = e => { const c = toile.getBoundingClientRect(); vise = { x: e.clientX - c.left, y: e.clientY - c.top }; redessiner(); };
  toile.addEventListener("pointermove", ou);
  toile.addEventListener("pointerdown", e => { if (e.button) return; ou(e); tirer(vise.x, vise.y); });
  un("#fin button").addEventListener("click", recommencer);
  tous("[data-n]").forEach(b => b.addEventListener("click", () => prendre(b.dataset.n, true)));
  tous("[data-copie]").forEach(b => b.addEventListener("click", () => copier(X.liste.find(l => l.n === b.dataset.copie).code, b, X.copier, X.copie)));
  un("#valorant").addEventListener("click", e => copier(X.liste.find(l => l.n === pris).code, e.target, X.valorant, X.copie));
  un("#cs2").addEventListener("click", e => copier(X.liste.find(l => l.n === pris).cs2, e.target, X.cs2, X.copie));
  un("#pote").addEventListener("click", e => {
    const lien = X.adresse + "?n=" + pris;
    if (TEL && navigator.share) navigator.share({ text: X.recu.replace("%s", un("#pris b").textContent), url: lien }).catch(() => {}); else copier(lien, e.target, X.partager, X.lien);
  });
  addEventListener("resize", () => { peindreDecor(); vise = { x: W / 2, y: H * .5 }; redessiner(); });
  peindreDecor(); prendre(X.n, false);
}

const VX_CSS_VOLER = [
  "#stand{position:relative;height:min(52vw,480px);min-height:260px;border-radius:22px;overflow:hidden;background:#e9dcc3;user-select:none;-webkit-user-select:none}#stand canvas{display:block;width:100%;height:100%;cursor:none;touch-action:manipulation}.fini canvas{filter:brightness(.45)}",
  "#etat{position:absolute;left:20px;top:14px;margin:0;font-size:22px;font-weight:800;color:#101114;pointer-events:none}",
  "#fin{position:absolute;inset:0;display:grid;place-content:center;justify-items:center;gap:6px;padding:20px;text-align:center}#fin b{font-size:clamp(28px,5vw,52px);font-weight:800;letter-spacing:-.03em;line-height:1.1}#fin p{max-width:520px;margin:0 0 12px;font-size:17px}#fin button{height:52px;padding:0 30px;border-radius:14px;background:#fff;color:#101114;font-weight:700}",
  "#pris{display:flex;flex-wrap:wrap;gap:10px;align-items:center;margin-top:14px}#pris b{flex:1;min-width:150px;font-size:22px}#pris button{height:52px;padding:0 24px;border-radius:14px;background:var(--creux);font-weight:700}#pris #valorant{background:var(--a);color:#101114}",
  ".vols{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:24px 14px}.vol [data-n]{position:relative;display:block;width:100%;aspect-ratio:1.25;padding:0;border-radius:18px;overflow:hidden}.vol svg{display:block;width:100%;height:100%;transition:transform .16s ease-out}.vol [data-n]:hover svg{transform:scale(1.12)}.vol [aria-pressed=true]{box-shadow:0 0 0 3px var(--fond),0 0 0 6px var(--a)}",
  ".vol i{position:absolute;right:8px;top:8px;padding:3px 9px;border-radius:9px;background:#101114;color:#fff;font-style:normal;font-weight:700;font-size:14px}.vol h3{margin:10px 0 0;font-size:17px}.vol code{display:block;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;color:var(--d);font:13px ui-monospace,Consolas,monospace}",
  ".copier{width:100%;height:44px;margin-top:8px;border-radius:12px;background:var(--creux);font-weight:600}.questions a{color:var(--t)}",
  "@media(max-width:900px){.vols{grid-template-columns:repeat(3,minmax(0,1fr))}}@media(max-width:620px){.vols{grid-template-columns:repeat(2,minmax(0,1fr))}#stand{height:74vw}#pris b{flex-basis:100%}#pris button{flex:1 1 130px;padding:0 10px;font-size:15px}nav a{white-space:nowrap}}@media(prefers-reduced-motion:reduce){.vol svg{transition:none}}",
].join("");
