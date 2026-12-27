// Page « Tes heures de jeu, en vrai » : /visxeur/heures et /visxeur/hours. On tape ses heures, une story animée dit ce qu'elles représentent

// Les calculs, sans page : testés dans Node, utilisés dans le navigateur
function vxHeures() {
  const LUNE = 75.83, LANGUE = 600, PAIE = [12.51, 7.25], TERRE = 40075; // Apollo 11 ; niveau B2 chez Cambridge ; SMIC brut depuis le 1er décembre 2026 et minimum fédéral américain ; tour de la Terre en km
  const VILLES = [["Rome", "Rome", 41.9, 12.5], ["Athènes", "Athens", 37.98, 23.73], ["New York", "New York", 40.71, -74.01], ["Tokyo", "Tokyo", 35.68, 139.69], ["Sydney", "Sydney", -33.87, 151.21]], DEPART = [[48.86, 2.35], [51.51, -.13]];
  const loin = ([a, b], [c, d]) => { const r = Math.PI / 180, s = Math.sin((c - a) * r / 2) ** 2 + Math.cos(a * r) * Math.cos(c * r) * Math.sin((d - b) * r / 2) ** 2; return 12742 * Math.asin(Math.sqrt(s)); };
  function faits(h, en) {
    const km = h * 5, dist = en ? km * .6214 : km, ville = VILLES.filter(v => loin(DEPART[en], [v[2], v[3]]) <= km).pop();
    return { jours: h / 24, argent: Math.round(h * PAIE[en]), dist, ville: ville ? ville[en] : "", tours: km / TERRE, lune: h / LUNE, langues: h / LANGUE, rang: [100, 500, 1000, 3000, 6000].filter(p => h >= p).length };
  }
  return { faits };
}

const VX_HEURES = {
  titre: ["Tes heures de jeu, en vrai : 1000 h, ça fait combien de jours ? · Visxeur", "Your gaming hours for real: how many days is 1,000 hours? · Visxeur"],
  resume: ["Tape tes heures sur Rust, CS2 ou Valorant et regarde ce qu'elles représentent : jours, argent, kilomètres, voyages vers la Lune. Gratuit, sans compte.", "Type your hours on Rust, CS2 or Valorant and see what they really are: days, money, miles, trips to the Moon. Free, no account."],
  h1: ["Tes heures de jeu, en\u00a0vrai", "Your gaming hours, for\u00a0real"], intro: ["Tape tes heures. Regarde ce que ça fait.", "Type your hours. See what they make."],
  pote: ["Ton pote a %s h. Et toi ?", "Your friend has %s h. You?"], jeu: ["Ton jeu", "Your game"], heures: ["Tes heures", "Your hours"], voir: ["Voir", "Show me"],
  aide: ["Sur Steam : Bibliothèque, clique sur ton jeu, c'est écrit «\u00a0Temps de jeu\u00a0».", "On Steam: Library, click your game, look for “Play time”."],
  jeux: [["Rust", "CS2", "Valorant", "Fortnite", "LoL", "Minecraft", "GTA", "Roblox", "Tous mes jeux"], ["Rust", "CS2", "Valorant", "Fortnite", "LoL", "Minecraft", "GTA", "Roblox", "All my games"]],
  sur: ["heures sur %s", "hours on %s"], tout: ["heures de jeux vidéo", "hours of video games"],
  jours: [["%s jour", "%s jours"], ["%s day", "%s days"]], sommeil: ["sans dormir une seule fois", "without sleeping once"],
  paie: ["si on t'avait payé au SMIC", "on the US minimum wage"], marche: ["à pied", "on foot"], trajet: ["Paris → %s", "London → %s"], tours: ["%s fois le tour de la Terre", "%s times around the Earth"], unite: ["km", "miles"],
  lune: [["%s voyage", "%s voyages"], ["%s trip", "%s trips"]], lune2: ["vers la Lune", "to the Moon"], lune3: ["du voyage vers la Lune", "of the way to the Moon"],
  langues: [["%s langue", "%s langues"], ["%s language", "%s languages"]], langues2: ["que tu parlerais bien", "you could speak well"], langues3: ["du chemin pour parler anglais", "of the way to speaking Spanish"],
  mots: [["Hello", "Hola", "Ciao", "Hallo", "Olá", "Hej", "Merhaba", "Ahoj"], ["Hola", "Bonjour", "Ciao", "Hallo", "Olá", "Hej", "Merhaba", "Ahoj"]],
  rangs: [["Touriste", "Habitué", "Accro", "Vétéran", "Fait partie des meubles", "Légende"], ["Tourist", "Regular", "Hooked", "Veteran", "Part of the furniture", "Legend"]],
  fin: [["Et tu recommencerais", "demain."], ["And you'd do it", "all again."]],
  video: ["Créer ma vidéo", "Make my video"], garder: ["Garder ma vidéo", "Save my video"], image: ["Avoir l'image", "Get the picture"], defier: ["Défier un pote", "Challenge a friend"], encore: ["Changer", "Change"], revoir: ["Revoir", "Replay"], fermer: ["Fermer", "Close"], son: ["Son", "Sound"],
  cree: ["Ta vidéo se crée : encore %s s, reste sur cette page.", "Making your video: %s s left, stay on this page."], prete: ["Ta vidéo est prête.", "Your video is ready."], sans: ["Ce navigateur ne sait pas créer de vidéo. Prends l'image, ou ouvre la page avec Chrome.", "This browser can't make videos. Take the picture, or open the page in Chrome."],
  plus: ["Tu as %s h de plus que ton pote.", "You have %s h more than your friend."], moins: ["Ton pote a %s h de plus que toi.", "Your friend has %s h more than you."], pareil: ["Pile comme ton pote.", "Exactly like your friend."],
  copie: ["Lien copié", "Link copied"], defi: ["J'ai %s h de jeu. Et toi ?", "I have %s h of gaming. You?"],
  tableau: ["1000 heures de jeu, ça fait combien ?", "How much is 1,000 hours of gaming?"], colonnes: [["Heures", "Jours entiers", "Au SMIC", "À pied"], ["Hours", "Full days", "Minimum wage", "On foot"]],
  questions: [[
    ["Comment c'est calculé ?", "Une journée fait 24 heures. L'argent, c'est le SMIC horaire brut : 12,51 € depuis le 1er décembre 2026. À pied, on compte 5 km par heure, et les distances sont à vol d'oiseau."],
    ["D'où viennent la Lune et les langues ?", "Apollo 11 a mis 75 heures et 50 minutes pour se mettre en orbite autour de la Lune (NASA). Cambridge compte 500 à 600 heures de cours pour bien parler anglais : on prend 600."],
    ["Où trouver mes heures ?", "Sur Steam, ouvre ta Bibliothèque et clique sur ton jeu. Valorant ne les affiche pas : fais une estimation, par exemple 2 heures par jour pendant un an font 730 heures."],
    ["Est-ce que mes heures sont envoyées ?", "Non. Tout se passe dans ton navigateur, et la vidéo aussi. Le lien pour défier un pote contient tes heures : c'est toi qui choisis à qui tu l'envoies."],
  ], [
    ["How is it worked out?", "A day is 24 hours. The money is the US federal minimum wage, $7.25 an hour. On foot, we count 3.1 miles an hour, and distances are as the crow flies."],
    ["Where do the Moon and the languages come from?", "Apollo 11 took 75 hours and 50 minutes to reach orbit around the Moon (NASA). Cambridge counts 500 to 600 hours of lessons to speak English well: we take 600 for any language."],
    ["Where do I find my hours?", "On Steam, open your Library and click your game. Valorant doesn't show them: make a guess, for example 2 hours a day for a year is 730 hours."],
    ["Are my hours sent anywhere?", "No. Everything happens in your browser, the video too. The link to challenge a friend holds your hours: you choose who gets it."],
  ]],
};
const VX_HEURES_ADRESSES = ["/visxeur/heures", "/visxeur/hours"];

async function vxHeuresPage(env, request, url) {
  const en = url.pathname === VX_HEURES_ADRESSES[0] ? 0 : 1, x = {}, lu = url.searchParams.get("h") || "", pote = /^[1-9]\d{0,4}$/.test(lu) ? Number(lu) : 0, lj = url.searchParams.get("j") || "", j = /^[0-8]$/.test(lj) ? Number(lj) : 0;
  for (const k in VX_HEURES) x[k] = VX_HEURES[k][en];
  if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "heures");
  const adresses = VX_HEURES_ADRESSES.map(p => env.URL_BOT + p), nb = v => v.toLocaleString(["fr", "en"][en], { maximumFractionDigits: 0 }), accroche = pote ? x.pote.replace("%s", nb(pote)) : x.intro, { faits } = vxHeures(), page = {};
  for (const k of ["jeux", "sur", "tout", "jours", "sommeil", "paie", "marche", "trajet", "tours", "unite", "lune", "lune2", "lune3", "langues", "langues2", "langues3", "mots", "rangs", "fin", "cree", "prete", "sans", "plus", "moins", "pareil", "copie", "defi", "garder"]) page[k] = x[k];
  const lignes = [100, 500, 1000, 2000, 5000, 10000].map(h => { const f = faits(h, en); return "<tr><th scope=\"row\">" + nb(h) + " h</th><td>" + f.jours.toLocaleString(["fr", "en"][en], { maximumFractionDigits: f.jours < 10 ? 1 : 0 }) + "</td><td>" + ["", "$"][en] + nb(f.argent) + [" €", ""][en] + "</td><td>" + nb(f.dist) + " " + x.unite + "</td></tr>"; }).join("");
  return new Response('<!doctype html>\n<html lang="' + ["fr", "en"][en] + '"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">' +
    "<title>" + x.titre + "</title>" + vxApercu(pote ? accroche : x.h1, x.resume, adresses[en]) +
    '<link rel="canonical" href="' + adresses[en] + '"><link rel="alternate" hreflang="fr" href="' + adresses[0] + '"><link rel="alternate" hreflang="en" href="' + adresses[1] + '">' +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700;900&display=swap" rel="stylesheet">' +
    "<style>" + VX_CSS_RETICULE + VX_CSS_HEURES + "</style></head><body>" +
    '<header><b>Visxeur</b><nav><a href="' + adresses[1 - en] + '" hreflang="' + ["en", "fr"][en] + '">' + VX_RAID.langue[en] + '</a><a href="/visxeur/' + ["telecharger", "download"][en] + '">' + VX_RAID.telecharger[en] + "</a></nav></header>" +
    '<main><div class="haut"><div><h1>' + x.h1 + '</h1><p class="intro">' + accroche + '</p><form id="demande"><fieldset><legend>' + x.jeu + '</legend><div class="jeux">' +
    x.jeux.map((n, i) => '<label><input type="radio" name="jeu" value="' + i + '"' + (i === j ? " checked" : "") + "><span>" + n + "</span></label>").join("") +
    '</div></fieldset><label class="champ" for="h">' + x.heures + '</label><div class="saisie"><input id="h" type="text" inputmode="numeric" autocomplete="off" maxlength="6" placeholder="1200" required><button type="submit">' + x.voir + '</button></div><p class="aide">' + x.aide + "</p></form></div>" +
    '<div class="recit" id="scene"><canvas id="story" width="1080" height="1920" aria-hidden="true"></canvas><div class="barres" aria-hidden="true"></div><button type="button" class="avant" id="avant" tabindex="-1" aria-hidden="true"></button><button type="button" class="apres" id="apres" tabindex="-1" aria-hidden="true"></button><button type="button" class="rond" id="son" aria-pressed="true" aria-label="' + x.son + '"><svg viewBox="0 0 24 24" width="22" height="22" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M4 9.5v5h3.5L12 18.5v-13L7.5 9.5z"/><path class="onde" d="M15.5 9a4.2 4.2 0 0 1 0 6M18 6.5a8 8 0 0 1 0 11"/><path class="barre" d="M4 4l16 16"/></svg></button><button type="button" class="rond" id="fermer" aria-label="' + x.fermer + '"><svg viewBox="0 0 24 24" width="22" height="22" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" aria-hidden="true"><path d="M6 6l12 12M18 6L6 18"/></svg></button>' +
    '<div class="suite" id="suite" hidden><p id="dit" role="status"></p><button type="button" class="fort" id="video">' + x.video + '</button><a class="fort" id="garder" hidden>' + x.garder + '</a><div><button type="button" id="image">' + x.image + '</button><button type="button" id="defier">' + x.defier + '</button></div><div><button type="button" id="revoir">' + x.revoir + '</button><button type="button" id="encore">' + x.encore + "</button></div></div></div></div>" +
    '<ul id="lu" class="lu" hidden></ul><section class="tableau"><h2>' + x.tableau + '</h2><div class="cadre"><table><thead><tr>' + x.colonnes.map(c => '<th scope="col">' + c + "</th>").join("") + "</tr></thead><tbody>" + lignes + "</tbody></table></div></section>" +
    '<section class="questions">' + x.questions.map(q => "<h3>" + q[0] + "</h3><p>" + q[1] + "</p>").join("") + "</section>" + vxAutres(en, "heures") + "</main>" +
    "<script>(" + vxHeuresJeu + ")((" + vxHeures + ")()," + JSON.stringify({ dit: page, en, page: adresses[en], court: VX_COURT + ["heures", "hours"][en], pote }).replace(/</g, "\\u003c") + ")</script></body></html>",
  { headers: VX_ENTETES_DL });
}

function vxHeuresJeu(calcul, R) {
  "use strict";
  const un = s => document.querySelector(s), X = R.dit, en = R.en, W = 1080, H = 1920, T = [0, 3, 6.3, 9.7, 13.1, 16.5, 19.7], FIN = 24.6, G = un("#story").getContext("2d");
  const nb = (v, d) => v.toLocaleString(["fr", "en"][en], { maximumFractionDigits: d || 0 }), combien = (l, n) => l[n > 1 ? 1 : 0].replace("%s", nb(n)), argent = v => en ? "$" + nb(v) : nb(v) + " €";
  const calme = matchMedia("(prefers-reduced-motion: reduce)").matches; // ni secousse ni flash pour qui n'en veut pas
  let h = 3000, jeu = 0, F = calcul.faits(h, en);
  const jours = k => X.jours[F.jours >= 2 || (en && F.jours !== 1) ? 1 : 0].replace("%s", nb(F.jours * k, F.jours < 10 ? 1 : 0));
  const surJeu = () => jeu === 8 ? X.tout : X.sur.replace("%s", X.jeux[jeu]);

  // ---- Le dessin : une image de la story à l'instant t, la même à l'écran, dans la vidéo et sur l'image à poster
  const seuil = (v, a, b) => Math.max(0, Math.min(1, (v - a) / (b - a))), sort = x => 1 - (1 - x) ** 3, rebond = x => x <= 0 ? 0 : x >= 1 ? 1 : 1 + 2.7 * (x - 1) ** 3 + 1.7 * (x - 1) ** 2, TAU = 2 * Math.PI;
  const hasard = g => () => (g = g * 16807 % 2147483647) / 2147483647, NOIR = "#0f1220", rond = (x, y, r, c) => { G.fillStyle = c; G.beginPath(); G.arc(x, y, r, 0, TAU); G.fill(); }, rect = (x, y, l, k, r, c) => { G.fillStyle = c; G.beginPath(); G.roundRect(x, y, l, k, r); G.fill(); };
  function texte(s, x, y, t, c, gras, al, max) {
    G.textAlign = al || "center"; G.textBaseline = "alphabetic"; G.fillStyle = c;
    const police = p => { G.font = (gras || 900) + " " + p + "px Inter,system-ui,sans-serif"; }; police(t); const l = G.measureText(s).width; if (l > (max || 850)) police(t * (max || 850) / l); G.fillText(s, x, y);
  }
  const pose = (a, x, y, f) => { if (a <= 0) return; const k = rebond(a); G.save(); G.translate(x, y); G.scale(.5 + .5 * k, .5 + .5 * k); G.globalAlpha = Math.min(1, a * 4); f(); G.restore(); };
  const titre = (s, y, t, c, a) => pose(a, W / 2, y, () => texte(s, 0, 0, t, c));
  // Un joueur de profil, k de haut, pieds en (x, y). p : où il en est de sa foulée
  function joueur(x, y, k, p, couleur) {
    const u = k / 10, a = Math.sin(p), hanche = [x, y - 4.6 * u], epaule = [x + .7 * u, y - 7.6 * u]; G.strokeStyle = G.fillStyle = couleur; G.lineCap = G.lineJoin = "round";
    const membre = (de, l1, a1, l2, a2, e) => { const g = [de[0] + Math.sin(a1) * l1, de[1] + Math.cos(a1) * l1]; G.lineWidth = e; G.beginPath(); G.moveTo(de[0], de[1]); G.lineTo(g[0], g[1]); G.lineTo(g[0] + Math.sin(a2) * l2, g[1] + Math.cos(a2) * l2); G.stroke(); };
    for (const s of [1, -1]) membre(hanche, 2.4 * u, .85 * a * s, 2.3 * u, .85 * a * s - .75 - .5 * Math.cos(p) * s, 1.15 * u);
    G.lineWidth = 2 * u; G.beginPath(); G.moveTo(hanche[0], hanche[1]); G.lineTo(epaule[0], epaule[1]); G.stroke(); G.beginPath(); G.arc(x + 1.1 * u, y - 9.2 * u, 1.05 * u, 0, 7); G.fill();
    membre(epaule, 1.7 * u, -.7 * a, 1.6 * u, -.7 * a + 1.1, .9 * u);
  }
  const SCENES = [
    // La chambre : la fenêtre passe du jour à la nuit, le joueur ne bouge pas
    (u, t) => {
      const jour = .5 + .5 * Math.cos(u * 5.2), nuit = 1 - jour; G.fillStyle = "#232a5c"; G.fillRect(0, 0, W, H); G.fillStyle = "rgba(95,123,220," + jour * .75 + ")"; G.fillRect(0, 0, W, H);
      rect(640, 560, 330, 400, 18, "#0f1220"); G.save(); G.beginPath(); G.roundRect(660, 580, 290, 360, 6); G.clip(); G.fillStyle = "#10163a"; G.fillRect(660, 580, 290, 360); G.fillStyle = "rgba(143,211,255," + jour + ")"; G.fillRect(660, 580, 290, 360);
      const a = u * 5.2; rond(805 + Math.sin(a) * 210, 790 - Math.cos(a) * 130, 42, "#ffcf3f"); rond(805 - Math.sin(a) * 210, 790 + Math.cos(a) * 130, 36, "#eef1ff"); G.restore(); G.fillStyle = NOIR; G.fillRect(798, 580, 14, 360);
      rect(110, 760, 360, 18, 9, NOIR); [[130, 120], [175, 150], [215, 96], [262, 134]].forEach(([x, k], i) => rect(x, 760 - k, 32, k, 4, ["#ff4438", "#ffcf3f", "#6fd0ff", "#12b76a"][i])); rond(390, 730, 30, "#ff8a66");
      G.fillStyle = "#1a1f42"; G.fillRect(0, 1480, W, 440); rect(200, 1040, 680, 420, 26, "#0a0c16"); rect(470, 1450, 140, 50, 6, "#0a0c16"); G.save(); G.beginPath(); G.roundRect(222, 1062, 636, 376, 10); G.clip(); G.fillStyle = "#f3c98b"; G.fillRect(222, 1062, 636, 376); rond(700, 1190, 70, "#e58e5a"); G.fillStyle = "#c07a48"; G.beginPath(); G.moveTo(222, 1330); for (let x = 222; x <= 858; x += 18) G.lineTo(x, 1300 + 34 * Math.sin((x + t * 160) / 110)); G.lineTo(858, 1438); G.lineTo(222, 1438); G.fill(); joueur(400, 1420, 210, t * 12, NOIR); G.restore();
      G.fillStyle = "rgba(243,201,139," + .1 * nuit + ")"; G.fillRect(0, 1000, W, 920); G.fillStyle = G.strokeStyle = "#0a0c16"; G.beginPath(); G.roundRect(270, 1640, 540, 400, 120); G.fill(); rond(540, 1545, 118, "#0a0c16"); G.lineWidth = 30; G.strokeStyle = "#ff7ab8"; G.beginPath(); G.arc(540, 1545, 132, Math.PI * 1.02, -.06); G.stroke(); rect(388, 1510, 52, 110, 24, "#ff7ab8"); rect(640, 1510, 52, 110, 24, "#ff7ab8");
      texte(nb(h * sort(seuil(u, 0, 1.6))), 540, 430, 270, "#fff"); titre(surJeu(), 540, 78, "#ffcf3f", seuil(u, .25, .5));
    },
    // Les jours : une case par jour
    u => {
      G.fillStyle = "#ffcf3f"; G.fillRect(0, 0, W, H); const n = Math.max(1, Math.round(F.jours)), col = Math.ceil(Math.sqrt(n)), c = 850 / col, k = seuil(u, .35, 2), plein = n * k, y0 = 1210 - Math.ceil(n / col) * c / 2, e = Math.min(12, c * .12);
      for (let i = 0; i < Math.ceil(plein); i++) { const x = 115 + i % col * c, y = y0 + Math.floor(i / col) * c, a = Math.min(1, (plein - i) * 1.4); rect(x + e / 2 + (1 - a) * c / 4, y + e / 2 + (1 - a) * c / 4, (c - e) * (.5 + .5 * a), (c - e) * (.5 + .5 * a), Math.min(24, c * .16), i === Math.ceil(plein) - 1 ? "#ff4438" : NOIR); if (c > 60 && a === 1) texte(String(i + 1), x + c / 2, y + c * .62, c * .36, "#ffcf3f"); }
      titre(jours(k), 440, 210, NOIR, seuil(u, 0, .22)); titre(X.sommeil, 560, 72, "#5c4300", seuil(u, .3, .52));
    },
    // L'argent : les billets l'enterrent
    (u, t) => {
      G.fillStyle = "#0c7a4d"; G.fillRect(0, 0, W, H); const r = hasard(11), haut = 260 + 620 * Math.min(1, Math.log10(Math.max(10, h)) / 4), N = 260, l = []; for (let i = 0; i < N; i++) { const y = i / N, large = 1 - y * .62; l.push([540 + (r() - .5) * 1150 * large, 1930 - y * haut, (r() - .5) * .9, r() > .5]); }
      const passe = devant => l.forEach(([x, y, a, d], i) => { if (d !== devant) return; const q = seuil(u, .15 + i / N * 1.9, .55 + i / N * 1.9); if (!q) return; G.save(); G.translate(x + Math.sin(q * 9 + i) * 40 * (1 - q), y - (1 - q * q) * 1900); G.rotate(a + (1 - q) * 4); rect(-92, -44, 184, 88, 12, i % 3 ? "#35c486" : "#5ce0a6"); G.fillStyle = "#0c7a4d"; G.beginPath(); G.arc(0, 0, 25, 0, TAU); G.fill(); texte(en ? "$" : "€", 0, 13, 36, "#dff8ec"); G.restore(); });
      passe(false); joueur(520, 1900, 560, .6 + .25 * Math.sin(t * 3), NOIR); passe(true); texte(argent(F.argent * sort(seuil(u, .1, 2))), 540, 430, 230, "#fff"); titre(X.paie, 550, 72, "#c8f5de", seuil(u, .3, .52));
    },
    // À pied : une petite planète tourne sous ses pas
    (u, t) => {
      G.fillStyle = "#7fd4ff"; G.fillRect(0, 0, W, H); for (let i = 0; i < 4; i++) { const x = ((i * 370 - t * (40 + i * 16)) % 1500 + 1500) % 1500 - 200, y = 720 + i * 90 % 260; for (const [a, b, c] of [[0, 0, 46], [52, -20, 58], [110, 0, 46]]) rond(x + a, y + b, c, "#ffffffcc"); }
      const cx = 540, cy = 1830, rr = 590; G.save(); G.translate(cx, cy); G.rotate(-t * .9); for (let i = 0; i < 14; i++) { G.save(); G.rotate(i / 14 * TAU); G.translate(0, -rr); if (i % 3) { rect(-9, -60, 18, 70, 4, "#6b4326"); rond(0, -88, 48, i % 2 ? "#138a56" : "#1fa86c"); } else { rect(-46, -80, 92, 90, 6, "#fff4e0"); G.fillStyle = "#ff4438"; G.beginPath(); G.moveTo(-62, -76); G.lineTo(0, -132); G.lineTo(62, -76); G.fill(); rect(-14, -40, 28, 46, 3, "#6b4326"); } G.restore(); }
      rond(0, 0, rr, "#2f7df0"); G.beginPath(); G.arc(0, 0, rr, 0, TAU); G.clip(); G.fillStyle = "#38c17d"; for (const [a, d, s] of [[.4, 420, 210], [1.5, 520, 190], [2.7, 380, 230], [3.9, 500, 210], [5.2, 430, 220], [0, 90, 150]]) { G.beginPath(); for (let k = 0; k <= 12; k++) { const q = k / 12 * TAU, m = s * (.8 + .2 * Math.sin(q * 3 + a)); G.lineTo(Math.cos(a) * d + Math.cos(q) * m, Math.sin(a) * d + Math.sin(q) * m); } G.fill(); } G.restore();
      joueur(520, cy - rr + 6, 330, t * 11, NOIR); texte(nb(F.dist * sort(seuil(u, .1, 2))) + " " + X.unite, 540, 400, 220, NOIR); titre(X.marche, 505, 80, "#0b5b86", seuil(u, .25, .47));
      const lieu = F.tours >= 1 ? X.tours.replace("%s", nb(F.tours, 1)) : F.ville && X.trajet.replace("%s", F.ville); if (lieu) pose(seuil(u, 1.5, 1.75), 540, 660, () => { rect(-425, -66, 850, 116, 58, "#fff"); texte(lieu, 0, 14, 64, "#1c5fd0", 900, "center", 770); });
    },
    // La Lune : la fusée fait les allers
    (u, t) => {
      G.fillStyle = "#0b0d1a"; G.fillRect(0, 0, W, H); const r = hasard(5); for (let i = 0; i < 90; i++) { G.globalAlpha = .35 + .5 * Math.abs(Math.sin(t * 1.5 + i)); rond(r() * W, r() * H, 1.5 + r() * 2.6, "#fff"); } G.globalAlpha = 1;
      rond(130, 1760, 420, "#2f7df0"); G.save(); G.beginPath(); G.arc(130, 1760, 420, 0, TAU); G.clip(); for (const [x, y, s] of [[240, 1560, 130], [40, 1500, 110], [360, 1760, 120], [120, 1740, 100]]) rond(x, y, s, "#38c17d"); G.restore(); rond(830, 860, 150, "#d9dce6"); for (const [x, y, s] of [[780, 820, 32], [880, 900, 42], [860, 790, 20], [790, 920, 18]]) rond(x, y, s, "#b3b8c8");
      const A = [420, 1440], C = [470, 960], B = [690, 900], ou = q => [0, 1].map(k => (1 - q) ** 2 * A[k] + 2 * q * (1 - q) * C[k] + q * q * B[k]); G.setLineDash([4, 26]); G.lineCap = "round"; G.strokeStyle = "#ffffff70"; G.lineWidth = 8; G.beginPath(); G.moveTo(A[0], A[1]); G.quadraticCurveTo(C[0], C[1], B[0], B[1]); G.stroke(); G.setLineDash([]);
      const n = Math.floor(F.lune), k = seuil(u, .3, 2.6), vus = Math.min(n, 6), q = n ? Math.min(1, k * vus) === 1 && k === 1 ? 1 : k * vus % 1 : F.lune * sort(k), p = ou(q), d = ou(Math.min(1, q + .02)), av = ou(Math.max(0, q - .02));
      G.save(); G.translate(p[0], p[1]); G.rotate(Math.atan2(d[1] - av[1], d[0] - av[0]) + Math.PI / 2); G.scale(1.5, 1.5); if (k < 1) { G.fillStyle = "#ffb03f"; G.beginPath(); G.moveTo(-14, 48); G.lineTo(0, 84 + 18 * Math.sin(t * 50)); G.lineTo(14, 48); G.fill(); } G.fillStyle = "#ff4438"; G.beginPath(); G.moveTo(-22, 20); G.lineTo(-44, 56); G.lineTo(44, 56); G.lineTo(22, 20); G.fill(); G.fillStyle = "#fff"; G.beginPath(); G.moveTo(0, -64); G.quadraticCurveTo(30, -26, 24, 48); G.lineTo(-24, 48); G.quadraticCurveTo(-30, -26, 0, -64); G.fill(); rond(0, -8, 11, "#2f7df0"); G.restore();
      titre(n ? combien(X.lune, Math.max(1, Math.round(n * k))) : nb(Math.max(1, F.lune * 100 * sort(k))) + " %", 400, 210, "#fff", seuil(u, 0, .22)); titre(n ? X.lune2 : X.lune3, 520, 78, "#ffcf3f", seuil(u, .25, .47));
    },
    // Les langues : une bulle par langue
    (u, t) => {
      G.fillStyle = "#ff6a57"; G.fillRect(0, 0, W, H); const n = Math.floor(F.langues), vus = Math.min(8, Math.max(1, n)), deux = vus > 3;
      for (let i = 0; i < vus; i++) { const a = seuil(u, .4 + i * .2, .68 + i * .2), droite = i % 2, x = deux ? (droite ? 758 : 322) : 540 + (droite ? 90 : -90), y = deux ? 830 + Math.floor(i / 2) * 230 + (droite ? 60 : 0) : 900 + i * 260; pose(a, x, y + 8 * Math.sin(t * 3 + i), () => { const l = deux ? 410 : 620; G.fillStyle = "#fff"; G.beginPath(); G.roundRect(-l / 2, -90, l, 160, 60); G.fill(); G.beginPath(); G.moveTo(droite ? 60 : -60, 60); G.lineTo(droite ? 130 : -130, 118); G.lineTo(droite ? 130 : -130, 50); G.fill(); const m = X.mots[i]; texte(n ? m : m.slice(0, Math.max(1, Math.round(m.length * F.langues))) + "…", 0, 24, deux ? 84 : 110, "#c23a28", 900, "center", l - 70); }); }
      if (vus < 7) joueur(500, 1830, 330, .7 + .2 * Math.sin(t * 4), NOIR); titre(n ? combien(X.langues, n) : nb(Math.max(1, F.langues * 100)) + " %", 420, 200, "#fff", seuil(u, 0, .22)); titre(n ? X.langues2 : X.langues3, 535, 72, "#ffe1dc", seuil(u, .25, .47));
    },
    // La fin : tout sur une image, puis l'adresse
    u => {
      G.fillStyle = "#2433ff"; G.fillRect(0, 0, W, H); titre(nb(h), 405, 240, "#fff", seuil(u, 0, .22)); titre(surJeu(), 505, 70, "#ffcf3f", seuil(u, .12, .34));
      const n = Math.floor(F.lune), m = Math.floor(F.langues), lignes = [jours(1), argent(F.argent), nb(F.dist) + " " + X.unite + " " + X.marche, n ? combien(X.lune, n) + " " + X.lune2 : nb(Math.max(1, F.lune * 100)) + " % " + X.lune3, m ? combien(X.langues, m) : nb(Math.max(1, F.langues * 100)) + " % " + X.langues3], cc = ["#ffcf3f", "#5ce0a6", "#7fd4ff", "#ffffff", "#ff9a8c"];
      lignes.forEach((s, i) => { const a = sort(seuil(u, .4 + i * .13, .75 + i * .13)); if (!a) return; G.globalAlpha = a; const y = 570 + i * 114 + 50 * (1 - a); rect(115, y, 850, 100, 30, "#ffffff1f"); rond(168, y + 50, 16, cc[i]); texte(s, 212, y + 69, 52, "#fff", 800, "left", 720); G.globalAlpha = 1; });
      pose(seuil(u, 1.35, 1.6), 540, 1215, () => { G.rotate(-.03); const s = X.rangs[F.rang]; G.font = "900 64px Inter,system-ui,sans-serif"; const l = G.measureText(s).width + 90; rect(-l / 2, -58, l, 112, 30, "#ffcf3f"); texte(s, 0, 22, 64, NOIR); });
      titre(X.fin[0], 1360, 80, "#fff", seuil(u, 2, 2.22)); titre(X.fin[1], 1455, 104, "#ffcf3f", seuil(u, 2.2, 2.45)); const a = sort(seuil(u, 2.7, 3.1)); G.globalAlpha = a; texte(R.court, 540, 1535, 46, "#c9ceff", 700); G.globalAlpha = 1;
    },
  ];
  const ouEst = t => T.reduce((m, a, i) => t >= a ? i : m, 0);
  function image(t) {
    const i = ouEst(t), u = t - T[i], q = i && u < .5 && !calme ? 14 * Math.exp(-u * 9) : 0; G.setTransform(1, 0, 0, 1, Math.sin(t * 90) * q, Math.cos(t * 80) * q); G.globalAlpha = 1; SCENES[i](u, t);
    if (i && u < .16 && !calme) { G.setTransform(1, 0, 0, 1, 0, 0); G.fillStyle = "rgba(255,255,255," + .55 * (1 - u / .16) + ")"; G.fillRect(0, 0, W, H); }
  }

  // ---- Le son, fabriqué ici : une basse, un rythme, un coup à chaque scène
  let c = null, sortie = null, muet = false;
  const contexte = () => { c = c || new (window.AudioContext || window.webkitAudioContext)(); if (c.state === "suspended") c.resume(); return c; };
  function bande(fin, depuis, zero) {
    const vers = c.createGain(), doux = c.createWaveShaper(); vers.gain.value = .5; doux.oversample = "2x"; doux.curve = Float32Array.from({ length: 2049 }, (_, i) => .95 * Math.tanh(7 * (i / 1024 - 1))); vers.connect(doux).connect(fin); // au volume des autres TikTok, les pointes arrondies
    const souffle = c.createBuffer(1, c.sampleRate / 2, c.sampleRate), d = souffle.getChannelData(0); for (let i = 0; i < d.length; i++) d[i] = Math.random() * 2 - 1;
    const note = (t, f, duree, fort, type, f2) => { if (t < depuis) return; const o = c.createOscillator(), g = c.createGain(), a = zero + t - depuis; o.type = type || "sine"; o.frequency.setValueAtTime(f, a); if (f2) o.frequency.exponentialRampToValueAtTime(f2, a + duree * .6); g.gain.setValueAtTime(0, a); g.gain.linearRampToValueAtTime(fort, a + .006); g.gain.exponentialRampToValueAtTime(.0008, a + duree); o.connect(g).connect(vers); o.start(a); o.stop(a + duree + .02); };
    const bruit = (t, duree, fort, hz) => { if (t < depuis) return; const s = c.createBufferSource(), f = c.createBiquadFilter(), g = c.createGain(), a = zero + t - depuis; s.buffer = souffle; f.type = "highpass"; f.frequency.value = hz; g.gain.setValueAtTime(fort, a); g.gain.exponentialRampToValueAtTime(.0008, a + duree); s.connect(f).connect(g).connect(vers); s.start(a, 0, duree); };
    const b = 60 / 112; for (let k = 0; k * b < T[6] + 2; k++) { const t = k * b, f = [49, 49, 58.27, 65.41][(k >> 2) % 4], tierce = (k >> 2) % 4 === 2 ? 4 : 3; note(t, 190, .2, .34, "sine", 52); if (k % 4 === 0) [0, 7, 12 + tierce].forEach(m => note(t, f * 4 * 2 ** (m / 12), b * 5.5, .1, "sawtooth")); if (k % 2) bruit(t, .13, .2, 1400); bruit(t + b / 2, .04, .12, 6500); note(t, f * 2, .2, .12, "sawtooth"); note(t + b * .75, f * 3, .16, .09, "sawtooth"); [0, 7, 12, 12 + tierce].forEach((m, i) => note(t + i * b / 4, f * 8 * 2 ** (m / 12), .16, .13, "triangle")); } // l'arpège : un téléphone ne joue pas les graves
    for (const t of T.slice(1)) { note(t, 150, .5, .4, "sine", 40); bruit(t, .3, .26, 500); }
    for (let i = 0; i < 26; i++) for (const s of [0, 1, 2, 3]) note(T[s] + .15 + i / 26 * 1.7, 500 + i * 22, .05, .035, "square");
    [523, 659, 784, 1047].forEach((f, i) => note(T[6] + 2.2 + i * .07, f, 1.6, .12, "triangle"));
  }
  const taire = () => { if (sortie) { sortie.disconnect(); sortie = null; } };
  function sonner(depuis, vers) { taire(); sortie = c.createGain(); sortie.gain.value = muet && !vers ? 0 : .9; sortie.connect(c.destination); if (vers) sortie.connect(vers); bande(sortie, depuis, c.currentTime + .06); }

  // ---- La story : elle avance seule, on touche à droite pour passer, à gauche pour revenir
  const scene = un("#scene"), suite = un("#suite"), barres = un(".barres"); let t0 = 0, joue = false, enreg = null, jet = 0;
  barres.innerHTML = T.map(() => "<i><b></b></i>").join("");
  const maintenant = () => (performance.now() - t0) / 1000;
  function battre() { cancelAnimationFrame(jet); jet = requestAnimationFrame(pas); }
  function pas() {
    if (!joue) return; const t = Math.min(FIN, maintenant()); image(t); [...barres.children].forEach((b, i) => { b.firstChild.style.transform = "scaleX(" + seuil(t, T[i], T[i + 1] || FIN) + ")"; });
    if (enreg) { un("#dit").textContent = X.cree.replace("%s", Math.ceil(FIN - t)); if (t >= FIN) { const e = enreg; enreg = null; e.stop(); } }
    if (t >= FIN) { joue = false; taire(); return finie(); } battre();
  }
  function aller(t) { t0 = performance.now() - t * 1000; joue = true; suite.hidden = !enreg; sonner(t); battre(); }
  function finie() {
    const d = h - R.pote; suite.hidden = false; suite.classList.remove("cree"); if (!R.pote) un("#dit").textContent = ""; else un("#dit").textContent = d ? X[d > 0 ? "plus" : "moins"].replace("%s", nb(Math.abs(d))) : X.pareil;
    const n = Math.floor(F.lune), lu = un("#lu"); lu.hidden = false; lu.replaceChildren(...[jours(1) + " " + X.sommeil, argent(F.argent) + " " + X.paie, nb(F.dist) + " " + X.unite + " " + X.marche, n ? combien(X.lune, n) + " " + X.lune2 : nb(F.lune * 100) + " % " + X.lune3].map(s => { const l = document.createElement("li"); l.textContent = s; return l; }));
  }
  function fermer() { if (enreg) return; joue = false; taire(); scene.classList.remove("ouverte"); document.body.classList.remove("story"); suite.hidden = true; image(1.9); un("#h").focus({ preventScroll: true }); }
  un("#demande").onsubmit = e => {
    e.preventDefault(); const v = Number(un("#h").value.replace(/\D/g, "")); if (!v || v > 99999 || enreg) { un("#h").focus(); return; }
    h = v; jeu = Number(document.querySelector("[name=jeu]:checked").value); F = calcul.faits(h, en); un("#garder").hidden = true; un("#video").hidden = false; un("#h").blur(); scene.classList.add("ouverte"); document.body.classList.add("story"); contexte(); aller(0);
  };
  un("#h").oninput = e => { const v = e.target.value.replace(/\D/g, "").slice(0, 5); e.target.value = v ? nb(Number(v)) : ""; };
  un("#apres").onclick = () => { if (enreg || !joue) return; const i = ouEst(maintenant()); aller(i < 6 ? T[i + 1] : FIN - .05); };
  un("#avant").onclick = () => { if (enreg) return; const t = Math.min(FIN, maintenant()), i = ouEst(t); aller(t - T[i] > 1.2 || !i ? T[i] : T[i - 1]); };
  un("#fermer").onclick = un("#encore").onclick = fermer; un("#revoir").onclick = () => { if (!enreg) { contexte(); aller(0); } };
  un("#son").onclick = () => { muet = !muet; un("#son").setAttribute("aria-pressed", String(!muet)); if (sortie && !enreg) sortie.gain.value = muet ? 0 : .9; };
  addEventListener("keydown", e => { if (!scene.classList.contains("ouverte") || e.target.id === "h") return; if (e.key === "Escape") fermer(); if (e.key === "ArrowRight") un("#apres").click(); if (e.key === "ArrowLeft") un("#avant").click(); });

  // ---- La vidéo et l'image à poster, le lien qui défie un pote
  un("#video").onclick = () => {
    const type = ["video/mp4;codecs=avc1.640028,mp4a.40.2", "video/mp4;codecs=avc1.42E028,mp4a.40.2", "video/webm;codecs=vp9,opus", "video/webm", "video/mp4"].find(x => window.MediaRecorder && MediaRecorder.isTypeSupported(x)), toile = un("#story"); if (!type || !toile.captureStream) { un("#dit").textContent = X.sans; return; }
    contexte(); const s = c.createMediaStreamDestination(), flux = toile.captureStream(30), bouts = []; flux.addTrack(s.stream.getAudioTracks()[0]);
    const mag = new MediaRecorder(flux, { mimeType: type, videoBitsPerSecond: 10e6, audioBitsPerSecond: 192e3 }), g = un("#garder"); mag.ondataavailable = e => { if (e.data.size) bouts.push(e.data); };
    mag.onstop = () => {
      const f = new File(bouts, "mes-heures." + (type.indexOf("mp4") > 0 ? "mp4" : "webm"), { type: type.split(";")[0] }); if (g.href) URL.revokeObjectURL(g.href); g.href = URL.createObjectURL(f); g.download = f.name; g.hidden = false; un("#video").hidden = true; un("#dit").textContent = X.prete;
      g.onclick = e => { if (matchMedia("(pointer: coarse)").matches && navigator.canShare && navigator.canShare({ files: [f] })) { e.preventDefault(); navigator.share({ files: [f] }).catch(() => 0); } };
    };
    enreg = mag; suite.classList.add("cree"); image(0); mag.start(); t0 = performance.now(); joue = true; suite.hidden = false; sonner(0, s); battre();
  };
  un("#image").onclick = async () => {
    image(FIN); const f = new File([await new Promise(ok => un("#story").toBlob(ok, "image/png"))], "mes-heures.png", { type: "image/png" });
    if (matchMedia("(pointer: coarse)").matches && navigator.canShare && navigator.canShare({ files: [f] })) return navigator.share({ files: [f] }).catch(() => 0);
    const a = document.createElement("a"); a.href = URL.createObjectURL(f); a.download = f.name; a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 9000);
  };
  un("#defier").onclick = async () => {
    const url = R.page + "?h=" + h + (jeu ? "&j=" + jeu : ""), text = X.defi.replace("%s", nb(h)), b = un("#defier"), nom = b.textContent;
    if (matchMedia("(pointer: coarse)").matches && navigator.share) return navigator.share({ text, url }).catch(() => 0);
    try { await navigator.clipboard.writeText(text + " " + url); } catch (e) { return prompt("", url); }
    b.textContent = X.copie; b.disabled = true; setTimeout(() => { b.textContent = nom; b.disabled = false; }, 2500);
  };
  const premiere = () => { if (!joue && !scene.classList.contains("ouverte")) image(1.9); }; premiere(); document.fonts.load("900 100px Inter").then(premiere, premiere);
  window.vxHeuresTest = { image, FIN, T, regler: (a, b) => { h = a; jeu = b; F = calcul.faits(h, en); }, bande: (ctx, vers) => { c = ctx; bande(vers, 0, 0); } }; // pour fabriquer la même vidéo image par image
}

const VX_CSS_HEURES = [
  ".haut{display:grid;grid-template-columns:minmax(0,1fr) auto;gap:32px 72px;align-items:center}form{margin-top:28px}fieldset{margin:0;padding:0;border:0}legend,.champ{display:block;margin:0 0 10px;padding:0;color:var(--d);font-weight:600}.jeux{display:flex;flex-wrap:wrap;gap:8px;margin-bottom:26px}.jeux label{position:relative;cursor:pointer}.jeux input{position:absolute;opacity:0;inset:0;margin:0}.jeux span{display:inline-flex;align-items:center;height:44px;padding:0 18px;border-radius:14px;background:var(--carte);font-weight:600}.jeux input:checked+span{background:var(--t);color:#101114}.jeux input:focus-visible+span{outline:3px solid var(--a);outline-offset:2px}",
  ".saisie{display:flex;gap:10px;max-width:520px}.saisie input{flex:1;min-width:0;height:84px;padding:0 24px;border:0;border-radius:20px;background:var(--carte);color:var(--t);font-size:46px;font-weight:700;letter-spacing:-.03em;font-variant-numeric:tabular-nums}.saisie input::placeholder{color:#4d525e}.saisie button{flex:none;height:84px;padding:0 34px;border-radius:20px;background:#ffcf3f;color:#101114;font-size:22px;font-weight:700}.aide{max-width:460px;margin:14px 0 0;color:var(--d)}",
  ".recit{position:relative;width:min(370px,38vw);aspect-ratio:9/16;border-radius:28px;overflow:hidden;background:#232a5c;user-select:none;-webkit-user-select:none}.recit canvas{display:block;width:100%;height:100%}.barres{position:absolute;top:14px;left:16px;right:16px;display:none;gap:5px}.barres i{flex:1;height:3px;border-radius:2px;background:#ffffff59;overflow:hidden}.barres b{display:block;height:100%;background:#fff;transform:scaleX(0);transform-origin:left}.avant,.apres{display:none;position:absolute;top:70px;bottom:0;padding:0;background:none}.avant{left:0;width:32%}.apres{right:0;width:68%}",
  ".rond{display:none;position:absolute;top:26px;align-items:center;justify-content:center;width:44px;height:44px;padding:0;border-radius:50%;background:#0f122066;color:#fff}#fermer{right:12px}#son{right:62px}#son .barre,#son[aria-pressed=false] .onde{display:none}#son[aria-pressed=false] .barre{display:block}.ouverte .barres{display:flex}.ouverte .rond{display:flex}.ouverte .avant,.ouverte .apres{display:block}",
  ".suite{position:absolute;left:0;right:0;bottom:0;display:grid;gap:8px;padding:70px 16px 16px;background:linear-gradient(#0f122000,#0f1220f5 64px)}.suite[hidden],.suite [hidden]{display:none}.suite #dit{margin:0 0 4px;color:#fff;font-weight:600;text-align:center}.suite #dit:empty{display:none}.suite div{display:grid;grid-template-columns:1fr 1fr;gap:8px}.suite button,.suite a{display:flex;align-items:center;justify-content:center;min-height:48px;padding:6px 12px;border-radius:14px;background:#ffffff26;color:#fff;font-weight:600;line-height:1.2;text-align:center;text-decoration:none}.suite .fort{background:#ffcf3f;color:#101114;font-weight:700}.suite.cree button,.suite.cree a{display:none}",
  ".lu{display:grid;gap:8px;margin:36px 0 0;padding:26px 30px 26px 48px;border-radius:24px;background:var(--carte);font-size:18px}.tableau{margin-top:80px}.tableau h2{margin:0 0 20px;font-size:28px;letter-spacing:-.03em}.cadre{overflow-x:auto}table{width:100%;max-width:820px;border-collapse:collapse;font-variant-numeric:tabular-nums}th,td{padding:14px 18px 14px 0;text-align:left;white-space:nowrap}thead th{color:var(--d);font-weight:600}tbody tr{border-top:1px solid #ffffff14}tbody th{font-weight:700}.questions{margin-top:56px}.questions h3{margin:26px 0 6px;font-size:18px}.questions p{max-width:720px;margin:0;color:var(--d)}main{padding-bottom:72px}",
  "@media(max-width:800px){.haut{grid-template-columns:minmax(0,1fr)}.recit{display:none}.recit.ouverte{display:flex;align-items:center;justify-content:center;position:fixed;inset:0;z-index:20;width:auto;aspect-ratio:auto;border-radius:0;background:#0f1220}.recit.ouverte canvas{width:100%;height:100%;object-fit:cover}.barres{top:calc(10px + env(safe-area-inset-top))}.rond{top:calc(22px + env(safe-area-inset-top))}.suite{padding-bottom:calc(18px + env(safe-area-inset-bottom))}body.story{overflow:hidden}.saisie input,.saisie button{height:72px}.saisie input{font-size:38px;padding:0 20px}.saisie button{padding:0 26px}th,td{padding-right:12px;font-size:15px}}",
].join("");
