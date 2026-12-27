// ---------- Voix : /visxeur/voix, /visxeur/voice en anglais (public, sans compte ni cookie) ----------
// Dire une phrase et l'entendre avec les voix de Visxeur Audio : le moteur de l'appli (voix.cpp), dans le navigateur. Rien n'est envoyé.
const VX_VOIX_WASM = { adresse: "https://raw.githubusercontent.com/" + VX_DEPOT + "/59b26ecba97415503070affc59a55e2b3587a392/banana-mixer/site/voix.wasm", empreinte: "sha256-4NKc08NGvypPv/Xwfv3oLBbpDqcWevb1NnjnIe1DxdY=" };
// Numéro dans le moteur, nom dans l'adresse, nom français, nom anglais, couleur, dessin : les mêmes que dans l'appli (VoicePage.h). Sans UHQ, qui passe par une autre chaîne.
const VX_VOIX = [
  [0, "normal", "Normal", "Normal", "#c3c8d2", "M12 3.5A3 3 0 0 1 15 6.5V11.5A3 3 0 0 1 9 11.5V6.5A3 3 0 0 1 12 3.5ZM5.5 11.5A6.5 6.5 0 0 0 18.5 11.5M12 18V21"],
  [1, "grave", "Grave", "Deep", "#6fd0ff", "M12 4.5V19M6 13L12 19L18 13"],
  [2, "monstre", "Monstre", "Monster", "#ff7f5c", "M12 4.5A7.5 7.5 0 0 1 19.5 12V17A3 3 0 0 1 16.5 20H7.5A3 3 0 0 1 4.5 17V12A7.5 7.5 0 0 1 12 4.5ZM12 8A2.6 2.6 0 1 1 12 13.2A2.6 2.6 0 1 1 12 8M8 16.5H16M10 16.5V18M14 16.5V18"],
  [3, "aigu", "Aigu", "High", "#3fe0a5", "M12 19.5V5M6 11L12 5L18 11"],
  [4, "chipmunk", "Chipmunk", "Chipmunk", "#f0c27a", "M7 9L6 4.5L10 6.6A8 8 0 0 1 14 6.6L18 4.5L17 9A6.5 6.5 0 1 1 7 9ZM9.5 12V12.3M14.5 12V12.3M11 15H13M11.2 15V17.2H12.8V15"],
  [6, "femme", "Féminine", "Feminine", "#ff8fc4", "M12 4A5 5 0 0 1 17 9V14H7V9A5 5 0 0 1 12 4ZM9.5 14A2.5 2.5 0 0 0 14.5 14M4.5 20.5A7.5 5 0 0 1 19.5 20.5"],
  [7, "homme", "Masculine", "Masculine", "#7fa8ff", "M12 4A4.5 4.5 0 1 1 12 13A4.5 4.5 0 1 1 12 4M4 20.5A8 6 0 0 1 20 20.5M9.6 10.4Q12 9 14.4 10.4"],
  [8, "enfant", "Enfant", "Child", "#ffd45e", "M12 8A6 6 0 1 1 12 20A6 6 0 1 1 12 8M10 13.2V13.4M14 13.2V13.4M9.8 16.2Q12 18 14.2 16.2M12 8Q11 4.5 14 4"],
  [9, "geant", "Géant", "Giant", "#9fb58a", "M3 20L9.5 6L13 13L15.5 9L21 20Z"],
  [10, "demon", "Démon", "Demon", "#ff4d5e", "M4 6L7.6 8.6A6.5 6.5 0 0 1 16.4 8.6L20 6L18.7 14A7 7 0 0 1 5.3 14ZM9 11.4L10.8 12.6M15 11.4L13.2 12.6M9 16L10.5 17.2L12 16L13.5 17.2L15 16"],
  [11, "robot", "Robot", "Robot", "#6fe3ff", "M6 8H18V19H6ZM12 8V4.5M12 4V4.1M9.3 12V13M14.7 12V13M9.5 16H14.5M3.5 12V15.5M20.5 12V15.5"],
  [12, "androide", "Androïde", "Android", "#57f0c8", "M7.5 4.5H16.5L19 9V15L15 20H9L5 15V9ZM8 11H16M9.5 15H14.5M12 4.5V8"],
  [13, "autotune", "Autotune", "Autotune", "#ff7ac0", "M9 17.5V5.5L19 3.5V15.5M6.5 15A2.5 2.5 0 1 1 6.5 20A2.5 2.5 0 1 1 6.5 15M16.5 13A2.5 2.5 0 1 1 16.5 18A2.5 2.5 0 1 1 16.5 13"],
  [14, "chorale", "Chorale", "Choir", "#d8a6ff", "M12 5A3 3 0 1 1 12 11A3 3 0 1 1 12 5M5.5 8A2.3 2.3 0 1 1 5.5 12.6A2.3 2.3 0 1 1 5.5 8M18.5 8A2.3 2.3 0 1 1 18.5 12.6A2.3 2.3 0 1 1 18.5 8M6.5 19.5A5.5 5.5 0 0 1 17.5 19.5M2.5 18A3.6 3.6 0 0 1 5.5 15M21.5 18A3.6 3.6 0 0 0 18.5 15"],
  [15, "chuchote", "Chuchotement", "Whisper", "#b8c4d6", "M4 12Q8 7 12 9.5Q16 7 20 12Q16 17.5 12 17.5Q8 17.5 4 12ZM4 12H20"],
  [16, "talkie", "Talkie", "Radio", "#a8d15c", "M8 8H16V20.5H8ZM10 8V3.5M10.5 11H13.5M10.5 13.5H13.5M12 17V17.1"],
  [17, "telephone", "Téléphone", "Phone", "#8ea6ff", "M6 4H9.5L11 8.5L8.8 10A11 11 0 0 0 14 15.2L15.5 13L20 14.5V18A2 2 0 0 1 18 20A14.5 14.5 0 0 1 4 6A2 2 0 0 1 6 4Z"],
  [18, "megaphone", "Mégaphone", "Megaphone", "#ffa14d", "M4 10V14H7L17 19V5L7 10ZM8 14L9.5 19.5H12L10.8 15.6M20 9.5A4 4 0 0 1 20 14.5"],
  [19, "cathedrale", "Cathédrale", "Cathedral", "#e3c9a0", "M5 20V11L12 5L19 11V20ZM10 20V16A2 2 0 0 1 14 16V20M12 2V5M10.8 3.2H13.2"],
  [20, "stade", "Stade", "Stadium", "#5fd87f", "M12 7A9 4.5 0 1 1 12 16A9 4.5 0 1 1 12 7M12 10A4.5 1.6 0 1 1 12 13.2A4.5 1.6 0 1 1 12 10M3 11.5V15A9 4.5 0 0 0 21 15V11.5"],
  [21, "eau", "Sous l'eau", "Underwater", "#4fb4ff", "M3 9Q5.2 6.5 7.5 9T12 9T16.5 9T21 9M3 14Q5.2 11.5 7.5 14T12 14T16.5 14T21 14M3 19Q5.2 16.5 7.5 19T12 19T16.5 19T21 19"],
  [22, "alien", "Alien", "Alien", "#9dff6a", "M12 3.5C17 3.5 19.5 7 19.5 10.5C19.5 15 15 20.5 12 20.5C9 20.5 4.5 15 4.5 10.5C4.5 7 7 3.5 12 3.5ZM7.5 10.5Q10.5 10.5 11 13.5Q8 13.5 7.5 10.5ZM16.5 10.5Q13.5 10.5 13 13.5Q16 13.5 16.5 10.5Z"],
  [23, "fantome", "Fantôme", "Ghost", "#e8ecff", "M5 11A7 7 0 0 1 19 11V20L16.7 18L14.3 20L12 18L9.7 20L7.3 18L5 20ZM9.5 10.5V11.5M14.5 10.5V11.5"],
];

// Chaque texte en français puis en anglais
const VX_VOIX_DIT = {
  titre: ["Change ta voix en ligne : Démon, Robot, Autotune et 19 autres · Visxeur", "Online voice changer: Demon, Robot, Autotune and 19 more · Visxeur"],
  resume: ["Dis une phrase, écoute-toi avec 22 voix, fais-en une vidéo. Gratuit, sans compte, rien n'est envoyé.", "Say a sentence, hear yourself in 22 voices, turn it into a video. Free, no account, nothing is uploaded."],
  telecharger: ["Télécharger", "Download"], micro: ["Test micro", "Mic test"], langue: ["English", "Français"],
  h1: ["Ta voix, version %s.", "Your voice, %s version."],
  intro: ["Dis une phrase. Écoute-la avec 22 voix.", "Say one sentence. Hear it in 22 voices."],
  parler: ["Parler", "Speak"], arreter: ["C'est bon", "Done"], ouvrir: ["ou prends un son de ton appareil", "or pick a sound from your device"],
  vas: ["Vas-y, parle", "Go ahead, speak"], prepare: ["Un instant…", "One moment…"], moi: ["Ma voix", "My voice"], version: ["Version %s", "%s version"],
  video: ["Faire la vidéo", "Make the video"], son: ["Garder le son", "Save the sound"], refaire: ["Changer de phrase", "New sentence"],
  creation: ["Création : encore %s s. Garde cette page ouverte.", "Creating: %s s left. Keep this page open."], garder: ["Garder la vidéo", "Save the video"], retour: ["Retour aux voix", "Back to the voices"],
  fin: ["Et toi ?", "You?"], bio: ["Change ta voix en direct", "Change your voice live"], court: ["voix", "voice"],
  refus: ["Micro refusé. Autorise-le dans les réglages de cette page, puis réessaie.", "Microphone blocked. Allow it in this page's settings, then try again."],
  sans: ["Aucun micro ici. Prends un son de ton appareil, ou ouvre cette page dans Chrome ou Safari.", "No microphone here. Pick a sound from your device, or open this page in Chrome or Safari."],
  silence: ["Je n'ai rien entendu. Rapproche-toi du micro et réessaie.", "I heard nothing. Get closer to the microphone and try again."],
  illisible: ["Ce fichier ne se lit pas ici. Essaie un MP3 ou un WAV.", "This file can't be read here. Try an MP3 or a WAV."],
  reseau: ["Les voix n'ont pas pu se charger. Vérifie ta connexion, puis réessaie.", "The voices couldn't load. Check your connection, then try again."],
  vieux: ["Ce navigateur ne sait pas créer de vidéo. Essaie avec Chrome, Edge ou Safari.", "This browser can't create videos. Try Chrome, Edge or Safari."],
  direct: ["En direct, sur Discord et en jeu", "Live, on Discord and in games"],
  appli: ["Ici, ta voix change après coup. Avec Visxeur Audio, elle change pendant que tu parles : tes potes entendent le Démon. La voix Grave est gratuite, les autres sont dans le Premium.", "Here, your voice changes afterwards. With Visxeur Audio it changes while you talk: your friends hear the Demon. The Deep voice is free, the others come with Premium."],
  prendre: ["Voir Visxeur Audio", "See Visxeur Audio"],
  prive: ["Ma voix est envoyée quelque part ?", "Is my voice sent anywhere?"],
  prive2: ["Non. Tout se passe dans ton navigateur : ta phrase n'est ni envoyée ni gardée, elle disparaît quand tu fermes la page.", "No. Everything happens in your browser: your sentence is never uploaded or stored, and it's gone when you close the page."],
};

async function vxVoix(env, request, url) {
  if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "voix");
  const en = url.pathname === "/visxeur/voice" ? 1 : 0, x = {}, adresses = ["/visxeur/voix", "/visxeur/voice"].map(p => env.URL_BOT + p);
  for (const k in VX_VOIX_DIT) x[k] = VX_VOIX_DIT[k][en];
  const demandee = VX_VOIX.find(v => v[0] && v[1] === url.searchParams.get("v")), v = demandee || VX_VOIX.find(d => d[1] === "demon"), version = vxEsc(x.h1.replace("%s", v[2 + en]));
  const dessin = d => '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="' + d + '"/></svg>';
  return new Response('<!doctype html>\n<html lang="' + ["fr", "en"][en] + '"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">' +
    "<title>" + x.titre + "</title>" + vxApercu(x.h1.replace("%s", v[2 + en]), x.resume, adresses[en] + (demandee ? "?v=" + v[1] : "")) +
    '<link rel="canonical" href="' + adresses[en] + '"><link rel="alternate" hreflang="fr" href="' + adresses[0] + '"><link rel="alternate" hreflang="en" href="' + adresses[1] + '">' +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700&display=swap" rel="stylesheet">' +
    "<style>" + VX_CSS_RETICULE + VX_CSS_VOIX + "</style></head><body>" +
    '<header><b>Visxeur</b><nav><a href="' + adresses[1 - en] + '" hreflang="' + ["en", "fr"][en] + '">' + x.langue + '</a><a href="/visxeur/' + ["micro", "mic"][en] + '">' + x.micro + '</a><a href="/visxeur/' + ["telecharger", "download"][en] + '">' + x.telecharger + "</a></nav></header>" +
    '<main><h1 id="version">' + version + '</h1><p class="intro">' + x.intro + "</p>" +
    '<div class="cabine"><div><div class="scene"><canvas id="scene" aria-hidden="true"></canvas><video id="lecteur" controls playsinline hidden></video><p id="dit" role="status"></p>' +
    '<div id="depart"><button type="button" id="parler">' + dessin(VX_VOIX[0][5]) + "<span>" + x.parler + '</span></button><label id="ouvrir">' + x.ouvrir + '<input type="file" id="fichier" accept="audio/*,video/*"></label></div></div><div class="suite" id="fini" hidden><a id="garder">' + x.garder + '</a><button type="button" id="retour">' + x.retour + "</button></div></div>" +
    '<div class="choix"><div class="voix">' + VX_VOIX.map((d, i) => '<button type="button" data-i="' + i + '" style="--c:' + d[4] + '" aria-pressed="false" disabled>' + dessin(d[5]) + "<span>" + vxEsc(i ? d[2 + en] : x.moi) + "</span></button>").join("") + "</div>" +
    '<div class="suite" id="suite" hidden><button type="button" id="video">' + x.video + '</button><button type="button" id="son">' + x.son + '</button><button type="button" id="refaire">' + x.refaire + "</button></div></div></div>" +
    '<section class="direct"><div><h2>' + x.direct + "</h2><p>" + x.appli + '</p></div><a href="/visxeur/' + ["telecharger", "download"][en] + '#audio">' + x.prendre + "</a></section>" +
    '<section class="questions"><h3>' + x.prive + "</h3><p>" + x.prive2 + "</p></section>" + vxAutres(en, "voix") + "</main>" +
    "<script>(" + vxVoixPage + ")(" + JSON.stringify({ voix: VX_VOIX.map((d, i) => [d[0], d[1], i ? d[2 + en] : x.moi, d[4], d[5]]), choisie: VX_VOIX.indexOf(v), wasm: VX_VOIX_WASM, court: VX_COURT, dit: x }).replace(/</g, "\\u003c") + ")</script></body></html>",
  { headers: Object.assign({}, VX_ENTETES_DL, { "Content-Security-Policy": VX_ENTETES_DL["Content-Security-Policy"].replace("script-src", "script-src 'wasm-unsafe-eval'").replace("connect-src", "connect-src https://raw.githubusercontent.com") + "; media-src blob:" }) });
}

function vxVoixPage(R) {
  "use strict";
  const un = s => document.querySelector(s), X = R.dit, MAX = 6, NOIR = "#0e0f12", CARTE = "#17191e", calme = matchMedia("(prefers-reduced-motion: reduce)").matches;
  const dessins = R.voix.map(v => new Path2D(v[4])), boutons = [...document.querySelectorAll(".voix button")];
  let c = null, moteur = null, phrase = null, faites = [], choisie = R.choisie, joue = null, micro = null, film = false;

  const dire = (t, mal) => { un("#dit").textContent = t || ""; un("#dit").className = mal ? "mal" : ""; };
  const son = () => { c = c || new (window.AudioContext || window.webkitAudioContext)(); c.resume(); return c; };
  const sortie = type => { if (navigator.audioSession) try { navigator.audioSession.type = type; } catch (e) { /* iPhone seulement */ } };  // sinon le bouton silencieux de l'iPhone coupe tout

  // ---- Le moteur de l'appli
  function charger() {
    if (!moteur) {
      moteur = fetch(R.wasm.adresse, { integrity: R.wasm.empreinte }).then(r => r.arrayBuffer()).then(b => WebAssembly.instantiate(b, new Proxy({}, { get: () => new Proxy({}, { get: () => () => 0 }) }))).then(m => { m.instance.exports._initialize(); return m.instance.exports; });
      moteur.catch(() => { moteur = null; });
    }
    return moteur;
  }
  // La phrase dite par la voix i, au même volume que l'originale, sans le silence de la fin
  async function dite(i) {
    if (faites[i]) return faites[i];
    const m = await charger(), f = phrase.sampleRate, d = phrase.getChannelData(0), n = d.length + Math.round(f * 1.6), ou = m.place(n);
    new Float32Array(m.memory.buffer, ou, d.length).set(d);
    const o = m.changer(R.voix[i][0], f), y = new Float32Array(m.memory.buffer, o, n);
    let e = 0, e0 = 0, haut = 0, fin = d.length;
    for (let k = 0; k < n; k++) { const a = Math.abs(y[k]); e += a * a; if (a > haut) haut = a; if (a > 0.004 && k > fin) fin = k; }
    for (let k = 0; k < d.length; k++) e0 += d[k] * d[k];
    const g = Math.min(Math.sqrt(e0 / (e || 1)), 0.95 / (haut || 1)), b = c.createBuffer(1, fin, f), s = b.getChannelData(0);
    for (let k = 0; k < fin; k++) s[k] = y[k] * g;
    return faites[i] = b;
  }
  const essayer = i => i ? dite(i).catch(() => dire(X.reseau, 1)) : phrase;  // rien : les voix n'ont pas pu se charger, et c'est dit
  // Une phrase prête : une seule piste, sans les blancs du début et de la fin, 8 secondes au plus
  function preparer(b) {
    const f = b.sampleRate, n = b.length, d = new Float32Array(n), pas = Math.round(f * 0.02), forts = [];
    for (let k = 0; k < b.numberOfChannels; k++) { const p = b.getChannelData(k); for (let i = 0; i < n; i++) d[i] += p[i] / b.numberOfChannels; }
    for (let i = 0; i < n; i += pas) { let e = 0; for (let k = i; k < Math.min(n, i + pas); k++) e += d[k] * d[k]; forts.push(Math.sqrt(e / pas)); }
    const seuil = Math.max(0.004, Math.max(...forts) * 0.08), un1 = forts.findIndex(e => e > seuil), der = forts.length - 1 - [...forts].reverse().findIndex(e => e > seuil);
    if (un1 < 0 || der - un1 < 8) return null;
    const de = Math.max(0, un1 * pas - Math.round(f * 0.1)), a = Math.min(n, der * pas + Math.round(f * 0.2), de + 8 * f), r = c.createBuffer(1, a - de, f), s = r.getChannelData(0);
    let haut = 0; for (let k = de; k < a; k++) haut = Math.max(haut, Math.abs(d[k]));
    for (let k = de; k < a; k++) s[k - de] = d[k] / haut * 0.8;
    return r;
  }

  // ---- Le dessin : la tête de la voix, et la phrase qui défile dessous. La couleur de la voix remplit l'image quand elle prend la parole
  const toile = un("#scene"), g = toile.getContext("2d");
  const niveaux = b => { const d = b.getChannelData(0), p = Math.round(b.sampleRate / 30), l = []; for (let i = 0; i < d.length; i += p) { let h = 0; for (let k = i; k < Math.min(d.length, i + p); k += 4) h = Math.max(h, Math.abs(d[k])); l.push(h); } return l; };
  function peindre(g, L, H, i, avant, ouvert, l, t, titre) {
    const u = Math.min(L, H * 0.9) / 1080, X0 = L / 2, Y0 = H * (titre ? 0.46 : 0.42), fond = v => v ? R.voix[v][3] : CARTE, encre = v => v ? NOIR : "#f4f5f7";
    g.fillStyle = fond(avant); g.fillRect(0, 0, L, H);
    if (ouvert < 1) { g.save(); g.beginPath(); g.arc(X0, Y0, Math.hypot(L, H) * 0.62 * ouvert * ouvert, 0, 7); g.clip(); }
    g.fillStyle = fond(i); g.fillRect(0, 0, L, H);
    if (ouvert < 1) g.restore();
    const ici = Math.floor(t * 30), fort = l && l[ici] || 0, q = ouvert > 0.35 ? i : avant, k = u * (titre ? 22 : 17) * (1 + fort * 0.16);
    if (!phrase) {  // avant la phrase : la voix qui attend, puis le micro qui écoute
      if (!micro) { g.save(); g.translate(X0, H * 0.32); g.scale(k, k); g.translate(-12, -12); g.lineWidth = 1.5; g.lineCap = g.lineJoin = "round"; g.strokeStyle = R.voix[choisie || R.choisie][3]; g.stroke(dessins[choisie || R.choisie]); g.restore(); return; }
      return onde(g, u * 1.08, X0, H * 0.42, l, ici, "#f4f5f7");
    }
    g.save(); g.translate(X0, Y0); g.scale(k, k); g.translate(-12, -12); g.lineWidth = 1.5; g.lineCap = g.lineJoin = "round"; g.strokeStyle = encre(q); g.stroke(dessins[q]); g.restore();
    if (l) onde(g, u, X0, Y0 + u * (titre ? 480 : 340), l, ici, encre(q));
    if (titre) { g.fillStyle = encre(q); g.textAlign = "center"; let p = 118; do g.font = "700 " + p * u + "px Inter,system-ui,sans-serif"; while (g.measureText(titre).width > L * 0.86 && (p -= 6) > 40); g.fillText(titre, X0, H * 0.22); }
  }
  function onde(g, u, x, y, l, ici, couleur) {
    const n = 41, w = u * 12, e = u * 23; g.fillStyle = couleur;
    for (let j = 0; j < n; j++) { const z = ici + j - (n >> 1), h = Math.max(w, (l[z] || 0) * u * 260); g.globalAlpha = z > ici ? 0.35 : 1; g.beginPath(); g.roundRect(x + (j - (n >> 1)) * e - w / 2, y - h / 2, w, h, w / 2); g.fill(); }
    g.globalAlpha = 1;
  }
  function tailler() { const r = toile.getBoundingClientRect(), k = Math.min(2, devicePixelRatio || 1); toile.width = r.width * k; toile.height = r.height * k; }
  let vue = { i: 0, avant: 0, depuis: 0, l: null, debut: 0 }, boucle = 0;
  function image() {
    boucle = 0; if (film) return;
    const m = performance.now(), o = calme ? 1 : Math.min(1, (m - vue.depuis) / 420);
    peindre(g, toile.width, toile.height, vue.i, vue.avant, o, micro ? micro.l : vue.l, micro ? micro.mesurer() : joue ? Math.max(0, c.currentTime - vue.debut) : 1e3);
    if (o < 1 || joue || micro) boucle = requestAnimationFrame(image);
  }
  const animer = () => { if (!boucle) boucle = requestAnimationFrame(image); };
  function montrer(i, l) { vue = { i, avant: vue.i, depuis: performance.now(), l, debut: vue.debut }; animer(); }

  // ---- Écouter
  function taire() { if (joue) { joue.onended = null; joue.stop(); joue = null; } boutons.forEach(b => b.classList.remove("joue")); }
  function lancer(b, quand, vers) { const s = c.createBufferSource(); s.buffer = b; s.connect(vers || c.destination); s.start(quand); return s; }
  async function ecouter(i) {
    son(); sortie("playback"); taire(); choisie = i; faites.length || dire(X.prepare);
    boutons.forEach((b, k) => b.setAttribute("aria-pressed", k === i));
    const b = await essayer(i);
    if (!b || choisie !== i || film || micro) return;
    dire(); un("#version").textContent = X.h1.replace("%s", R.voix[i || R.choisie][2]);
    if (i) history.replaceState(null, "", location.pathname + "?v=" + R.voix[i][1]);
    taire(); joue = lancer(b, 0); vue.debut = c.currentTime; boutons[i].classList.add("joue"); montrer(i, niveaux(b));
    joue.onended = () => { joue = null; boutons[i].classList.remove("joue"); };
  }

  // ---- Parler, ou prendre un fichier
  function pret(b) {
    phrase = b && preparer(b); faites = [];
    un("#depart").hidden = !!phrase; un("#suite").hidden = !phrase; boutons.forEach(k => { k.disabled = !phrase; });
    if (!phrase) { montrer(0, null); return dire(X.silence, 1); }
    ecouter(choisie || R.choisie);
  }
  async function parler() {
    if (micro) return micro.finir();
    dire(); charger().catch(() => {}); son();
    if (!navigator.mediaDevices || !window.MediaRecorder) return dire(X.sans, 1);
    sortie("play-and-record"); un("#parler").disabled = true;  // le temps que le navigateur demande l'accord
    let flux; try { flux = await navigator.mediaDevices.getUserMedia({ audio: { echoCancellation: false, noiseSuppression: true, autoGainControl: true } }); } catch (e) { return dire(e.name === "NotAllowedError" ? X.refus : X.sans, 1); } finally { un("#parler").disabled = false; }
    const mag = new MediaRecorder(flux), bouts = [], ecoute = c.createAnalyser(), source = c.createMediaStreamSource(flux), d = new Float32Array(1024), t0 = c.currentTime, l = [];
    ecoute.fftSize = 1024; source.connect(ecoute);
    un("#parler span").textContent = X.arreter; un("#parler").classList.add("rouge"); un("#ouvrir").hidden = true; dire(X.vas);
    micro = { l, finir: () => { clearTimeout(micro.minute); if (mag.state !== "inactive") mag.stop(); }, minute: setTimeout(() => micro.finir(), MAX * 1000),
      mesurer: () => { const t = c.currentTime - t0; ecoute.getFloatTimeDomainData(d); let h = 0; for (const s of d) h = Math.max(h, Math.abs(s)); for (let k = l.length; k <= Math.floor(t * 30); k++) l.push(Math.min(1, h * 1.6)); un("#parler").style.setProperty("--fait", Math.min(1, t / MAX)); return t; } };
    mag.ondataavailable = e => { if (e.data.size) bouts.push(e.data); };
    mag.onstop = async () => {
      flux.getTracks().forEach(p => p.stop()); source.disconnect(); micro = null;
      un("#parler span").textContent = X.parler; un("#parler").classList.remove("rouge"); un("#ouvrir").hidden = false; dire(X.prepare);
      let b = null; try { b = await c.decodeAudioData(await new Blob(bouts, { type: mag.mimeType }).arrayBuffer()); } catch (e) { /* trop court pour être lu : comme un silence */ }
      pret(b);
    };
    mag.start(); montrer(0, l);
  }
  un("#parler").onclick = parler;
  un("#fichier").onchange = async e => {
    const f = e.target.files[0]; e.target.value = ""; if (!f) return;
    son(); charger().catch(() => {}); dire(X.prepare);
    let b; try { b = await c.decodeAudioData(await f.arrayBuffer()); } catch (x) { return dire(X.illisible, 1); }
    pret(b);
  };
  boutons.forEach((b, i) => { b.onclick = () => ecouter(i); });
  un("#refaire").onclick = () => { taire(); phrase = null; un("#suite").hidden = true; un("#depart").hidden = false; boutons.forEach(b => { b.disabled = true; }); montrer(0, null); dire(); un("#parler").focus(); };

  // ---- Garder : sur un téléphone, la feuille de partage ; sur un PC, un fichier
  async function donner(blob, nom, lien) {
    const f = new File([blob], nom, { type: blob.type });
    if (matchMedia("(pointer: coarse)").matches && navigator.canShare && navigator.canShare({ files: [f] })) { try { await navigator.share({ files: [f] }); return; } catch (e) { if (e.name === "AbortError") return; } }
    const a = lien || document.createElement("a"); a.href = URL.createObjectURL(blob); a.download = nom; a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 60000);
  }
  function wav(b) {
    const d = b.getChannelData(0), v = new DataView(new ArrayBuffer(44 + d.length * 2)), mot = (o, t) => [...t].forEach((l, i) => v.setUint8(o + i, l.charCodeAt(0)));
    mot(0, "RIFF"); v.setUint32(4, 36 + d.length * 2, true); mot(8, "WAVEfmt "); v.setUint32(16, 16, true); v.setUint16(20, 1, true); v.setUint16(22, 1, true); v.setUint32(24, b.sampleRate, true); v.setUint32(28, b.sampleRate * 2, true); v.setUint16(32, 2, true); v.setUint16(34, 16, true); mot(36, "data"); v.setUint32(40, d.length * 2, true);
    for (let i = 0; i < d.length; i++) v.setInt16(44 + i * 2, Math.max(-1, Math.min(1, d[i])) * 32767, true);
    return new Blob([v], { type: "audio/wav" });
  }
  un("#son").onclick = async () => { const i = choisie, b = await essayer(i); if (b) donner(wav(b), "visxeur-" + R.voix[i][1] + ".wav"); };

  // ---- La vidéo : ta voix, puis la voix choisie, puis « Et toi ? »
  un("#video").onclick = async () => {
    const type = ["video/mp4;codecs=avc1.640028,mp4a.40.2", "video/mp4;codecs=avc1.42E028,mp4a.40.2", "video/webm;codecs=vp9,opus", "video/webm", "video/mp4"].find(x => window.MediaRecorder && MediaRecorder.isTypeSupported(x));
    if (!type || !toile.captureStream) return dire(X.vieux, 1);
    const i = choisie || R.choisie, b = await essayer(i); if (!b || film) return;
    const l0 = niveaux(phrase), l1 = niveaux(b), A = phrase.duration + 0.5, B = A + b.duration + 0.3, FIN = B + 1.8;
    son(); sortie("playback"); taire(); film = true; un("#suite").hidden = true; un(".voix").inert = true; un(".scene").classList.add("haute"); un(".scene").scrollIntoView({ block: "center" });
    toile.width = 1080; toile.height = 1920;
    const vers = c.createMediaStreamDestination(), flux = toile.captureStream(30), bouts = [], mix = c.createGain(); mix.connect(vers); mix.connect(c.destination); flux.addTrack(vers.stream.getAudioTracks()[0]);
    const mag = new MediaRecorder(flux, { mimeType: type, videoBitsPerSecond: 8e6, audioBitsPerSecond: 192e3 }), t0 = c.currentTime + 0.2, nom = R.voix[i][2];
    mag.ondataavailable = e => { if (e.data.size) bouts.push(e.data); };
    mag.onstop = () => {
      const blob = new Blob(bouts, { type: type.split(";")[0] }), v = un("#lecteur"); v.poster = toile.toDataURL("image/jpeg", 0.8); v.src = URL.createObjectURL(blob); v.hidden = false; toile.hidden = true;
      un("#fini").hidden = false; dire(); un("#garder").onclick = e => { e.preventDefault(); donner(blob, "visxeur-" + R.voix[i][1] + (type.includes("mp4") ? ".mp4" : ".webm")); }; un("#garder").href = v.src; un("#garder").focus();
      flux.getTracks().forEach(p => p.stop());
    };
    lancer(phrase, t0 + 0.25, mix); lancer(b, t0 + A, mix); mag.start();
    (function battre() {
      const t = Math.max(0, c.currentTime - t0);
      if (t >= FIN) return mag.stop();
      if (t < A - 0.1) peindre(g, 1080, 1920, 0, 0, 1, l0, t - 0.25, X.moi);
      else if (t < B) peindre(g, 1080, 1920, i, 0, Math.min(1, (t - A + 0.1) / 0.4), l1, t - A, X.version.replace("%s", nom));
      else { peindre(g, 1080, 1920, 0, i, Math.min(1, (t - B) / 0.4), null, 0, X.fin); g.textAlign = "center"; g.fillStyle = "#f4f5f7"; if (t > B + 0.3) { g.font = "700 74px Inter,system-ui,sans-serif"; g.fillText("Visxeur Audio", 540, 1390); g.font = "500 52px Inter,system-ui,sans-serif"; g.fillStyle = "#969ca8"; g.fillText(X.bio, 540, 1476); g.fillStyle = "#ff9fcb"; g.fillText(R.court + X.court, 540, 1590); } }
      dire(X.creation.replace("%s", Math.ceil(FIN - t))); requestAnimationFrame(battre);
    })();
  };
  un("#retour").onclick = () => {
    const v = un("#lecteur"); v.pause(); URL.revokeObjectURL(v.src); v.removeAttribute("src"); v.hidden = true; toile.hidden = false; un(".scene").classList.remove("haute");
    film = false; un("#fini").hidden = true; un("#suite").hidden = false; un(".voix").inert = false; tailler(); dire(); montrer(choisie, null);
  };

  addEventListener("resize", () => { if (!film) { tailler(); animer(); } });
  window.vxVoixTest = { dite, etat: () => ({ choisie, film, joue: !!joue, phrase: phrase && phrase.duration }) };  // pour les essais
  tailler(); animer();
}

const VX_CSS_VOIX = [
  ".cabine{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1.25fr);gap:28px;align-items:start}",
  ".cabine .scene{position:relative;display:block;height:460px;background:var(--carte)}.scene canvas{display:block;width:100%;height:100%}.scene.haute{height:600px;aspect-ratio:9/16;margin:0 auto}#fini{justify-content:center}.scene video{display:block;width:100%;height:100%;object-fit:contain}",
  "#depart{position:absolute;left:0;right:0;bottom:30px;display:grid;justify-items:center;gap:14px}",
  "#parler{--fait:0;display:flex;align-items:center;gap:12px;height:68px;padding:0 34px 0 26px;border-radius:34px;background:var(--a);color:#101114;font-size:20px;font-weight:700}#parler svg{width:28px;height:28px}",
  "#parler.rouge{background:linear-gradient(90deg,#ff4d5e calc(var(--fait)*100%),#8f3440 0);color:#fff}",
  "svg path{fill:none;stroke:currentColor;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round}",
  "#ouvrir{position:relative;padding:10px;color:var(--d);font-size:15px;text-decoration:underline;text-underline-offset:3px;cursor:pointer}#ouvrir input{position:absolute;inset:0;opacity:0;cursor:pointer}#ouvrir:focus-within{outline:2px solid var(--t);border-radius:8px}",
  ".voix{display:grid;grid-template-columns:repeat(5,minmax(0,1fr));gap:8px}.voix button{display:grid;justify-items:center;align-content:center;gap:6px;height:84px;padding:0 4px;border-radius:16px;background:var(--carte);color:var(--c);transition:background .15s,color .15s}",
  ".voix button:first-child{grid-column:span 3}.voix span{max-width:100%;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;font-size:13px;font-weight:600;color:var(--t)}.voix svg{width:28px;height:28px}.voix button:disabled{cursor:default;opacity:.55}.voix [aria-pressed=true]:not(:disabled){background:var(--c);color:#101114}.voix [aria-pressed=true]:not(:disabled) span{color:#101114}",
  ".scene #dit{position:absolute;top:18px;left:50%;transform:translateX(-50%);width:max-content;max-width:calc(100% - 36px);min-height:0;margin:0;padding:8px 16px;border-radius:14px;background:#0e0f12d9;color:var(--t);font-size:15px;text-align:center}.scene.haute #dit{top:auto;bottom:22px}.scene #dit:empty{display:none}.scene #dit.mal{color:#ff9a8c}.suite{display:flex;flex-wrap:wrap;gap:10px;margin-top:16px}.suite button,.suite a,.direct a{display:grid;place-items:center;height:54px;padding:0 26px;border-radius:14px;background:var(--creux);color:var(--t);font-weight:700;text-decoration:none}.suite #video,.suite #garder,.direct a{background:var(--a);color:#101114}",
  ".direct{display:flex;justify-content:space-between;align-items:center;gap:32px;margin-top:56px;padding:28px 32px;border-radius:24px;background:var(--carte)}.direct h2{margin:0 0 6px}.direct p{max-width:640px;margin:0;color:var(--d)}.direct a{flex:none}",
  "@media(max-width:820px){.cabine{grid-template-columns:minmax(0,1fr);gap:16px}.cabine .scene{height:310px}.cabine .scene.haute{height:min(68vh,560px)}.direct{display:block;padding:22px 20px}.direct a{margin-top:18px}}",
  "@media(max-width:620px){.voix{grid-template-columns:repeat(4,minmax(0,1fr))}.voix button:first-child{grid-column:span 2}.voix span{font-size:12px}.suite #video,.suite #garder{flex:1 0 100%}.suite button{flex:1}}@media(max-width:350px){.voix{grid-template-columns:repeat(3,minmax(0,1fr))}}",
  "@media(prefers-reduced-motion:reduce){.voix button{transition:none}}",
].join("");
