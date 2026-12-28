// ---------- Sensibilité : /visxeur/sensi, /visxeur/sens en anglais (public, sans compte ni cookie) ----------
// Convertir une sensibilité d'un jeu à l'autre, et choisir la sienne d'après des tirs chronométrés. Le texte de cette fonction est recopié dans la page.
function vxSensi() {
  // De combien de degrés le jeu tourne quand la souris avance d'un point, à la sensibilité 1 ; puis le nombre de décimales de son réglage.
  // Rust multiplie sa sensibilité par le champ de vision : 0,0015 par degré (0,1125 à 75, 0,135 à 90)
  const JEUX = [["Valorant", 0.07, 3], ["Counter-Strike 2", 0.022, 2], ["Rust", 0.0015, 3], ["Fortnite", 0.005555, 1], ["Apex Legends", 0.022, 2], ["Overwatch 2", 0.0066, 2], ["Call of Duty", 0.0066, 2], ["Rainbow Six Siege", 0.00573, 0]];
  const FOV = 2, PAS = [-1, -0.5, 0, 0.5, 1];  // les cinq sensibilités du test, en puissances de 2 de celle du joueur : de la moitié au double
  const tour = (jeu, fov) => JEUX[jeu][1] * (jeu === FOV ? fov : 1);
  const arrondir = (jeu, n) => { const d = 10 ** JEUX[jeu][2]; return Math.max(1, Math.round(n * d)) / d; };
  const cm = (degres, dpi) => 360 / degres * 2.54 / dpi;  // degres : par point de souris

  // Les tirs : { x (puissance de 2), cible (la même suite de cibles à chaque sensibilité), t (ms) }. Une parabole sur le logarithme des temps, sans ce qui vient de la cible.
  // null : l'écart avec la sensibilité du joueur ne dépasse pas le hasard, il garde la sienne
  function conseil(tirs) {
    const par = {};
    for (const s of tirs) (par[s.cible] = par[s.cible] || []).push(Math.log(s.t));
    const y = tirs.map(s => Math.log(s.t) - par[s.cible].reduce((a, n) => a + n, 0) / par[s.cible].length), X = tirs.map(s => [1, s.x, s.x * s.x]), n = tirs.length;
    const M = [0, 1, 2].map(i => [0, 1, 2].map(j => X.reduce((a, l) => a + l[i] * l[j], 0))), v = [0, 1, 2].map(i => X.reduce((a, l, k) => a + l[i] * y[k], 0));
    const [a, b, c] = M[0], [d, e, f] = M[1], [g, h, i] = M[2], det = a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
    if (n < 20 || Math.abs(det) < 1e-9) return null;
    const I = [[e * i - f * h, c * h - b * i, b * f - c * e], [f * g - d * i, a * i - c * g, c * d - a * f], [d * h - e * g, b * g - a * h, a * e - b * d]].map(l => l.map(k => k / det));
    const k = I.map(l => l.reduce((s, q, j) => s + q * v[j], 0)), reste = y.reduce((s, q, j) => s + (q - k[0] - k[1] * X[j][1] - k[2] * X[j][2]) ** 2, 0) / (n - Object.keys(par).length - 2);
    const creux = k[2] > 0 ? Math.max(-1, Math.min(1, -k[1] / 2 / k[2])) : k[1] > 0 ? -1 : 1, w = [0, -creux, -creux * creux];
    const gain = k[1] * w[1] + k[2] * w[2], bruit = Math.sqrt(reste * w.reduce((s, q, r) => s + q * I[r].reduce((o, u, j) => o + u * w[j], 0), 0));
    return gain > 0.02 && gain > 1.8 * bruit ? { x: creux, gain: 1 - Math.exp(-gain) } : null;
  }
  return { JEUX, FOV, PAS, tour, arrondir, cm, conseil };
}

// Chaque texte en français puis en anglais
const VX_SENSI = {
  titre: ["Convertisseur de sensibilité Valorant, CS2, Rust, Fortnite, et test de visée · Visxeur", "Sensitivity converter for Valorant, CS2, Rust and Fortnite, with an aim test · Visxeur"],
  apercu: ["Ta sensibilité, dans tous tes jeux", "Your sensitivity, in every game"],
  defi: ["%t ms par cible. Et toi ?", "%t ms per target. You?"],
  resume: ["Convertis ta sensibilité d'un jeu à l'autre, puis trouve la tienne en une minute de tirs. Gratuit, sans compte.", "Convert your sensitivity between games, then find yours in a minute of shooting. Free, no account."],
  telecharger: ["Télécharger", "Download"], reticule: ["Réticule", "Crosshair"], langue: ["English", "Français"],
  h1: ["Ta sensibilité, dans tous tes jeux.", "Your sensitivity, in every game."],
  intro: ["Le même geste, le même tour, quel que soit le jeu.", "Same hand movement, same turn, whatever the game."],
  jeu: ["Ton jeu", "Your game"], sens: ["Ta sensibilité", "Your sensitivity"], dpi: ["DPI de ta souris", "Your mouse DPI"], fov: ["FOV dans Rust", "FOV in Rust"],
  tour: ["%s cm de souris pour un tour complet", "%s cm of mouse for a full turn"],
  arrondi: ["Arrondi par le jeu", "Rounded by the game"], tienne: ["la tienne", "yours"],
  h2: ["Et si tu visais mieux avec une autre ?", "What if you aim better with another one?"],
  test: ["Soixante cibles, cinq sensibilités, sans te dire laquelle. À la fin tu sais si la tienne est la bonne.", "Sixty targets, five sensitivities, without telling you which. At the end you know if yours is right."],
  lancer: ["Lancer le test", "Start the test"], encore: ["Refaire pour affiner", "Run it again to refine"],
  tel: ["Le test se fait sur un PC, à la souris.", "The test needs a PC and a mouse."],
  manche: ["Sensibilité %s sur 5", "Sensitivity %s of 5"], regle: ["Bouge un peu pour la sentir, puis tire sur la cible.", "Move around to feel it, then shoot the target."],
  pause: ["En pause", "Paused"], reprendre: ["Clique pour reprendre cette sensibilité. Échap pour quitter.", "Click to resume this sensitivity. Esc to leave."],
  accel: ["Ton navigateur ajoute l'accélération de Windows : le test sera moins juste. Prends Chrome ou Edge.", "Your browser adds the Windows acceleration: the test will be less fair. Use Chrome or Edge."],
  mieux: ["Tu vises %g % plus vite vers %s.", "You aim %g% faster around %s."], prendre: ["Prendre %s", "Use %s"],
  prise: ["Elle est convertie pour tous tes jeux, en haut. Garde-la quelques jours avant de juger.", "It's converted for all your games, at the top. Keep it a few days before you judge."],
  garde: ["Garde la tienne.", "Keep yours."], hasard: ["Aucune des autres ne te fait viser vraiment plus vite : l'écart ne dépasse pas le hasard.", "None of the others makes you aim really faster: the gap is no more than chance."],
  temps: ["Temps par cible", "Time per target"], partager: ["Partager mon temps", "Share my time"], copie: ["Lien copié", "Link copied"], recu: ["Je touche une cible en %t ms. Et toi ?", "I hit a target in %t ms. You?"],
  questions: [[
    ["Pourquoi Rust demande mon FOV ?", "Rust multiplie sa sensibilité par le champ de vision : à 90, la vue tourne plus vite qu'à 75 avec le même réglage. Les autres jeux de la liste ne le font pas."],
    ["Et en visant dans la lunette ?", "Chaque jeu a son propre réglage pour la lunette. Ici, c'est la vue normale, à la hanche."],
    ["Le test ne tourne pas à la vitesse de mon jeu ?", "Il lit ta souris sans l'accélération de Windows, comme un jeu, dans Chrome et Edge. La comparaison entre les cinq reste juste même si la vitesse paraît différente."],
  ], [
    ["Why does Rust need my FOV?", "Rust multiplies its sensitivity by the field of view: at 90 the view turns faster than at 75 with the same setting. The other games listed don't."],
    ["What about aiming down sights?", "Every game has its own scope setting. This is the normal view, from the hip."],
    ["The test doesn't turn at my game's speed?", "It reads your mouse without the Windows acceleration, like a game, in Chrome and Edge. The comparison between the five stays fair even if the speed feels different."],
  ]],
};

async function vxSensibilite(env, request, url) {
  if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "sensi");
  const en = url.pathname === "/visxeur/sens" ? 1 : 0, x = {}, M = vxSensi(), adresses = ["/visxeur/sensi", "/visxeur/sens"].map(p => env.URL_BOT + p), t = Number(url.searchParams.get("t")), defi = Number.isInteger(t) && t >= 100 && t <= 9999;
  for (const k in VX_SENSI) x[k] = VX_SENSI[k][en];
  const champ = (id, nom, valeur) => '<label><span>' + nom + '</span><input id="' + id + '" inputmode="decimal" autocomplete="off" maxlength="7" value="' + valeur + '"></label>';
  return new Response('<!doctype html>\n<html lang="' + ["fr", "en"][en] + '"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">' +
    "<title>" + x.titre + "</title>" + vxApercu(defi ? x.defi.replace("%t", t) : x.apercu, x.resume, adresses[en] + (defi ? "?t=" + t : "")) +
    '<link rel="canonical" href="' + adresses[en] + '"><link rel="alternate" hreflang="fr" href="' + adresses[0] + '"><link rel="alternate" hreflang="en" href="' + adresses[1] + '">' +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700&display=swap" rel="stylesheet">' +
    "<style>" + VX_CSS_RETICULE + VX_CSS_SENSI + "</style></head><body>" +
    '<header><b>Visxeur</b><nav><a href="' + adresses[1 - en] + '" hreflang="' + ["en", "fr"][en] + '">' + x.langue + '</a><a href="/visxeur/' + ["reticule", "crosshair"][en] + '">' + x.reticule + '</a><a href="/visxeur/' + ["telecharger", "download"][en] + '">' + x.telecharger + "</a></nav></header>" +
    "<main><h1>" + x.h1 + '</h1><p class="intro">' + x.intro + "</p>" +
    '<div class="saisie"><label><span>' + x.jeu + '</span><select id="jeu">' + M.JEUX.map((j, i) => '<option value="' + i + '">' + j[0] + "</option>").join("") + "</select></label>" + champ("sens", x.sens, "0.4") + champ("dpi", x.dpi, "800") + champ("fov", x.fov, "90") + "</div>" +
    '<p id="tour" role="status"></p><div class="jeux" id="jeux">' + M.JEUX.map(j => "<div><span>" + j[0] + "</span><b></b><small></small></div>").join("") + "</div>" +
    '<section class="essai"><h2>' + x.h2 + '</h2><p id="test">' + x.test + '</p><button type="button" id="lancer">' + x.lancer + '</button><div id="bilan" hidden><h3 id="verdict"></h3><p id="pourquoi"></p><div id="barres"></div><div class="choix"><button type="button" id="prendre"></button><button type="button" id="encore">' + x.encore + '</button><button type="button" id="partager">' + x.partager + "</button></div></div></section>" +
    '<section class="questions">' + x.questions.map(q => "<h3>" + q[0] + "</h3><p>" + q[1] + "</p>").join("") + "</section>" + vxAutres(en, "sensi") + "</main>" +
    '<div id="stand" hidden><canvas id="vue"></canvas><div id="consigne"><b></b><span></span></div></div>' +
    "<script>(" + vxSensiPage + ")((" + vxSensi + ")()," + JSON.stringify({ adresse: adresses[en], tour: x.tour, arrondi: x.arrondi, tienne: x.tienne, tel: x.tel, manche: x.manche, regle: x.regle, pause: x.pause, reprendre: x.reprendre, accel: x.accel, mieux: x.mieux, prendre: x.prendre, prise: x.prise, garde: x.garde, hasard: x.hasard, temps: x.temps, partager: x.partager, copie: x.copie, recu: x.recu }) + ")</script></body></html>",
  { headers: VX_ENTETES_DL });
}

function vxSensiPage(M, X) {
  "use strict";
  const un = s => document.querySelector(s), RAD = Math.PI / 180, CIBLES = 12, RAYON = 1.2, LOIN = 12;  // rayon d'une cible, en degrés : une tête à mi-distance
  const nombre = (id, bas, haut) => { const n = Number(un(id).value.replace(",", ".")); return n >= bas && n <= haut ? n : 0; };
  let degres = 0;  // ce que la vue tourne par point de souris, avec la sensibilité du joueur

  function convertir() {
    const jeu = Number(un("#jeu").value), s = nombre("#sens", 0.001, 200), dpi = nombre("#dpi", 50, 40000), fov = nombre("#fov", 40, 130) || 90;
    degres = s * M.tour(jeu, fov);
    un("#tour").textContent = degres && dpi ? X.tour.replace("%s", M.cm(degres, dpi).toFixed(1)) : "";
    un("#lancer").disabled = !degres;
    un("#jeux").querySelectorAll("div").forEach((d, i) => {
      const juste = degres / M.tour(i, fov), n = i === jeu ? s : M.arrondir(i, juste);
      d.querySelector("b").textContent = degres ? n + (i === 3 ? " %" : "") : "–";
      d.querySelector("small").textContent = i === jeu ? X.tienne : degres && Math.abs(n / juste - 1) > 0.03 ? X.arrondi : "";
      d.className = i === jeu ? "moi" : "";
    });
  }
  const dite = x => { const jeu = Number(un("#jeu").value); return M.arrondir(jeu, degres * 2 ** x / M.tour(jeu, nombre("#fov", 40, 130) || 90)); };

  // ---- Le stand : cinq manches, une sensibilité chacune, la même suite de cibles (en miroir une fois sur deux)
  const stand = un("#stand"), toile = un("#vue"), g = toile.getContext("2d", { alpha: false });
  let tirs = [], tour = 0, suite, ordre, manche, ici, miroir, cap, haut, cible, ne, faits, touches = [], boucle = 0, son = null, pret = 0;
  const vers = (a, h) => [Math.sin(a * RAD) * Math.cos(h * RAD), Math.sin(h * RAD), Math.cos(a * RAD) * Math.cos(h * RAD)];
  const ecart = (a, b) => Math.acos(Math.min(1, a[0] * b[0] + a[1] * b[1] + a[2] * b[2])) / RAD;

  function preparer() {
    suite = [];
    for (let a = 0, h = 0; suite.length < CIBLES;) {
      const a2 = (Math.random() * 2 - 1) * 42, h2 = (Math.random() * 2 - 1) * 9, d = ecart(vers(a, h), vers(a2, h2));
      if (d >= 9 && d <= 38) suite.push([a = a2, h = h2]);
    }
    ordre = M.PAS.map(x => [Math.random(), x]).sort((a, b) => a[0] - b[0]).map(o => o[1]);
    manche = 0;
    tour++;
    poser();
  }
  // La cible du milieu : on la tire quand on est prêt, le chrono part ensuite
  function poser() { faits = -1; ici = []; miroir = Math.random() < 0.5 ? -1 : 1; cap = haut = 0; cible = [0, 0]; dire(X.manche.replace("%s", manche + 1), X.regle); }
  function dire(titre, texte) { un("#consigne").hidden = !titre; un("#consigne b").textContent = titre; un("#consigne span").textContent = texte; }
  function bip(f, duree) {
    try {
      son = son || new AudioContext();
      const o = son.createOscillator(), v = son.createGain(), t = son.currentTime;
      o.frequency.value = f; v.gain.setValueAtTime(0.08, t); v.gain.exponentialRampToValueAtTime(0.001, t + duree);
      o.connect(v).connect(son.destination); o.start(t); o.stop(t + duree);
    } catch (e) { /* pas de son : le test marche sans */ }
  }
  function tirer(quand) {
    if (ecart(vers(cap, haut), vers(cible[0], cible[1])) > RAYON) { bip(150, 0.06); return; }
    bip(880, 0.05);
    touches.push([cible, quand]);
    if (faits >= 0) ici.push({ x: ordre[manche], cible: tour * 100 + faits, t: quand - ne });
    else dire("", "");
    if (++faits === CIBLES) {
      tirs = tirs.concat(ici);
      if (++manche === ordre.length) { finir(); return; }
      poser();
      return;
    }
    cible = [suite[faits][0] * miroir, suite[faits][1]];
    ne = quand;
  }

  function dessiner(t) {
    boucle = requestAnimationFrame(dessiner);
    const l = toile.width, h = toile.height, f = h / 2 / 0.7072;  // 103 degrés de large en 16/9
    const ca = Math.cos(cap * RAD), sa = Math.sin(cap * RAD), ch = Math.cos(haut * RAD), sh = Math.sin(haut * RAD);
    const voir = p => { const z = p[2] * ca + p[0] * sa; return [p[0] * ca - p[2] * sa, p[1] * ch - z * sh, z * ch + p[1] * sh]; };
    // Coupé aux bords de l'image : un trait qui passe derrière l'œil ferait des millions de pixels
    const bords = [[0, 0, 1], [1, 0, l / 2 / f], [-1, 0, l / 2 / f], [0, 1, h / 2 / f], [0, -1, h / 2 / f]];
    const trait = (a, b) => {
      a = voir(a); b = voir(b);
      for (const c of bords) {
        const da = a[0] * c[0] + a[1] * c[1] + a[2] * c[2] - 0.01, db = b[0] * c[0] + b[1] * c[1] + b[2] * c[2] - 0.01;
        if (da < 0 && db < 0) return;
        if (da * db < 0) { const m = a.map((n, k) => n + (b[k] - n) * da / (da - db)); if (da < 0) a = m; else b = m; }
      }
      g.moveTo(l / 2 + a[0] / a[2] * f, h / 2 - a[1] / a[2] * f); g.lineTo(l / 2 + b[0] / b[2] * f, h / 2 - b[1] / b[2] * f);
    };
    g.fillStyle = "#12151d"; g.fillRect(0, 0, l, h);
    // Une salle quadrillée : on sent la vue tourner
    g.beginPath();
    for (let i = -16; i <= 16; i += 4) {
      trait([i, -1.7, -16], [i, -1.7, 16]); trait([-16, -1.7, i], [16, -1.7, i]);
      for (const m of [-16, 16]) { trait([i, -1.7, m], [i, 7, m]); trait([m, -1.7, i], [m, 7, i]); }
    }
    for (const y of [2.6, 7]) for (const m of [-16, 16]) { trait([-16, y, m], [16, y, m]); trait([m, y, -16], [m, y, 16]); }
    g.lineWidth = Math.max(1, h / 700); g.strokeStyle = "#414c66"; g.stroke();
    const rond = (c, r) => { const p = voir(vers(c[0], c[1]).map(n => n * LOIN)); if (p[2] < 1) return false; g.beginPath(); g.arc(l / 2 + p[0] / p[2] * f, h / 2 - p[1] / p[2] * f, LOIN * Math.tan(r * RAD) / p[2] * f, 0, 7); return true; };
    if (rond(cible, RAYON)) { g.fillStyle = "#ff7a66"; g.fill(); }
    if (rond(cible, RAYON * 0.45)) { g.fillStyle = "#ffe1db"; g.fill(); }
    touches = touches.filter(c => t - c[1] < 220);
    for (const c of touches) { const k = Math.max(0, t - c[1]) / 220; if (rond(c[0], RAYON * (1 + k * 1.6))) { g.globalAlpha = 1 - k; g.strokeStyle = "#ffe1db"; g.lineWidth = h / 260; g.stroke(); g.globalAlpha = 1; } }
    const e = Math.max(1, Math.round(h / 540)), long = 7 * e, vide = 3 * e, x = Math.round(l / 2), y = Math.round(h / 2);
    for (const [plus, c] of [[e, "#000"], [0, "#5ff0ff"]]) { g.fillStyle = c; for (const s of [-1, 1]) { const d = s < 0 ? -vide - long : vide; g.fillRect(x + d - plus, y - e - plus, long + 2 * plus, 2 * e + 2 * plus); g.fillRect(x - e - plus, y + d - plus, 2 * e + 2 * plus, long + 2 * plus); } }
  }
  const tailler = () => { const k = Math.min(2, devicePixelRatio || 1); toile.width = innerWidth * k; toile.height = innerHeight * k; };
  const tient = () => document.pointerLockElement === stand;

  // La souris brute, sans l'accélération de Windows, là où le navigateur sait la donner
  async function saisir() {
    try { await stand.requestPointerLock({ unadjustedMovement: true }); }
    catch (e) { if (e.name !== "NotSupportedError") return; try { await stand.requestPointerLock(); un("#test").textContent = X.accel; } catch (e2) { /* refusé : un clic de plus suffit */ } }
  }
  function ouvrir() {
    if (!degres) return;
    preparer();
    stand.hidden = false; document.documentElement.style.overflow = "hidden";
    tailler();
    if (!boucle) boucle = requestAnimationFrame(dessiner);
    saisir();
  }
  function fermer() {
    cancelAnimationFrame(boucle); boucle = 0;
    stand.hidden = true; document.documentElement.style.overflow = "";
    if (tient()) document.exitPointerLock();
  }
  document.addEventListener("mousemove", ev => {
    if (!tient() || ev.timeStamp < pret) return;
    const d = degres * 2 ** ordre[manche];
    cap += ev.movementX * d; haut = Math.max(-85, Math.min(85, haut - ev.movementY * d));
  });
  stand.addEventListener("mousedown", ev => { if (!tient()) saisir(); else if (ev.button === 0) tirer(ev.timeStamp); });
  // Pris : le curseur saute au centre, ce mouvement-là ne compte pas. Échap une fois : pause, la manche recommence. Encore une fois : on sort
  document.addEventListener("pointerlockchange", () => { if (stand.hidden) return; if (tient()) { pret = performance.now() + 120; dire(X.manche.replace("%s", manche + 1), X.regle); } else { poser(); dire(X.pause, X.reprendre); } });
  document.addEventListener("keydown", ev => { if (ev.key === "Escape" && !stand.hidden && !tient()) fermer(); });
  addEventListener("resize", () => { if (!stand.hidden) tailler(); });

  // ---- Le bilan
  const milieu = l => { l = l.slice().sort((a, b) => a - b); return Math.round((l[l.length >> 1] + l[l.length - 1 >> 1]) / 2); };
  let conseille = 0, ms = 0;
  function finir() {
    fermer();
    const c = M.conseil(tirs), parPas = M.PAS.map(x => milieu(tirs.filter(s => s.x === x).map(s => s.t))), pire = Math.max(...parPas);
    ms = milieu(tirs.map(s => s.t)); conseille = c ? dite(c.x) : 0;
    un("#verdict").textContent = c ? X.mieux.replace("%g", Math.max(1, Math.round(c.gain * 100))).replace("%s", conseille) : X.garde;
    un("#pourquoi").textContent = c ? "" : X.hasard;
    un("#barres").innerHTML = "<h4></h4>" + M.PAS.map((x, i) => '<div class="barre' + (x === 0 ? " moi" : "") + '"><span>' + dite(x) + '</span><i><em style="width:' + parPas[i] / pire * 100 + '%"></em></i><b>' + parPas[i] + " ms</b><small>" + (x === 0 ? X.tienne : "") + "</small></div>").join("");
    un("#barres h4").textContent = X.temps;
    un("#prendre").hidden = !c; un("#prendre").textContent = X.prendre.replace("%s", conseille);
    un("#lancer").hidden = true; un("#bilan").hidden = false;
    un("#bilan").scrollIntoView({ block: "center" });
  }
  un("#lancer").addEventListener("click", ouvrir);
  un("#encore").addEventListener("click", ouvrir);
  const oublier = () => { tirs = []; un("#bilan").hidden = true; un("#lancer").hidden = false; };
  un("#prendre").addEventListener("click", () => { un("#sens").value = conseille; convertir(); oublier(); un("#tour").textContent += ". " + X.prise; un("h1").scrollIntoView(); });
  un("#partager").addEventListener("click", async ev => {
    const lien = X.adresse + "?t=" + ms, b = ev.target;
    try { await navigator.clipboard.writeText(X.recu.replace("%t", ms) + " " + lien); } catch (e) { prompt(X.partager, lien); return; }
    b.textContent = X.copie; setTimeout(() => { b.textContent = X.partager; }, 1500);
  });
  for (const id of ["#jeu", "#sens", "#fov"]) un(id).addEventListener("input", () => { convertir(); oublier(); });
  un("#dpi").addEventListener("input", convertir);
  if (!matchMedia("(any-pointer: fine)").matches) { un("#lancer").hidden = true; un("#test").textContent = X.tel; }
  convertir();
}

const VX_CSS_SENSI = [
  ".saisie{display:grid;grid-template-columns:1.4fr 1fr 1fr 1fr;gap:12px}.saisie span{display:block;margin:0 4px 6px;font-size:14px;color:var(--d)}.saisie input,.saisie select{width:100%;height:60px;padding:0 18px;border:0;border-radius:16px;background-color:var(--creux);font-size:20px;font-weight:600}.saisie select{padding-right:32px}",
  "#tour{min-height:26px;margin:14px 4px 20px;color:var(--a);font-weight:500}",
  ".jeux{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:12px}.jeux div{padding:18px 20px;border-radius:18px;background:var(--carte)}.jeux span{display:block;font-size:14px;color:var(--d)}.jeux b{display:block;margin:2px 0;font-size:30px;line-height:1.2;letter-spacing:-.02em;font-variant-numeric:tabular-nums}.jeux small{display:block;min-height:18px;font-size:13px;color:var(--d)}.jeux .moi{background:#2a3046}",
  ".essai{margin-top:56px;padding:32px;border-radius:24px;background:var(--carte)}.essai h2{margin:0 0 8px}.essai p{max-width:620px;margin:0 0 22px;color:var(--d)}#lancer,.choix button{height:54px;padding:0 28px;border-radius:14px;background:var(--a);color:#101114;font-weight:700}#lancer:disabled{opacity:.4}",
  "#verdict{margin:8px 0 6px;font-size:26px;letter-spacing:-.02em}#barres h4{margin:22px 0 10px;font-size:14px;font-weight:500;color:var(--d)}.barre{display:grid;grid-template-columns:64px minmax(0,1fr) 78px 76px;gap:12px;align-items:center;height:34px;font-variant-numeric:tabular-nums}.barre i{height:14px}.barre em{display:block;height:100%;border-radius:0 4px 4px 0;background:#5c6da6}.barre.moi em{background:var(--a)}.barre b{font-weight:600}.barre small{color:var(--d)}",
  ".choix{display:flex;flex-wrap:wrap;gap:10px;margin-top:22px}.choix #partager{margin:0;height:54px}.choix #encore,.choix #partager{background:var(--creux);color:var(--t)}",
  "#stand{position:fixed;inset:0;z-index:9;cursor:pointer;user-select:none}#vue{display:block;width:100%;height:100%}#consigne{position:absolute;left:0;right:0;top:16%;text-align:center;pointer-events:none}#consigne b{display:block;font-size:34px;letter-spacing:-.02em}#consigne span{font-size:18px;color:#c3c9d6}",
  "@media(max-width:820px){.saisie,.jeux{grid-template-columns:repeat(2,minmax(0,1fr))}}@media(max-width:620px){.essai{padding:22px 18px}.jeux div{padding:14px 16px}.jeux b{font-size:26px}.barre{grid-template-columns:52px minmax(0,1fr) 68px;gap:8px}.barre small{display:none}}",
].join("");
