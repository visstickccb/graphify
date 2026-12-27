// ---------- Tube : /visxeur/tube, /visxeur/song en anglais (public, sans compte ni cookie) ----------
// Dire une phrase, et l'entendre chantée sur une musique faite pour elle : native/Tube.h (tube.cpp), dans le navigateur. Rien n'est envoyé.
const VX_TUBE_WASM = { adresse: "https://raw.githubusercontent.com/" + VX_DEPOT + "/804219ecab673e5fb873c083e551c3de1b013ac9/banana-mixer/site/tube.wasm", empreinte: "sha256-fdMmKVYQ+sCP9942NX3fe3h0hGlLFxRMYbJR2aIo2ao=" };
const VX_TUBE_EXEMPLE = [
  { adresse: "https://raw.githubusercontent.com/" + VX_DEPOT + "/804219ecab673e5fb873c083e551c3de1b013ac9/banana-mixer/site/tube-exemple-fr.mp3", empreinte: "sha256-6bGPbhIYm3PWZyQc607d9nA1/F1P1QpyjCss+gtekLQ=", texte: "C'est pas ma faute, j'ai lag !" },
  { adresse: "https://raw.githubusercontent.com/" + VX_DEPOT + "/804219ecab673e5fb873c083e551c3de1b013ac9/banana-mixer/site/tube-exemple-en.mp3", empreinte: "sha256-1vPkkkugibKVVo+YUOXEMOe+KZ4e1Et/14uCk9u4kYA=", texte: "It's not my fault, my mouse is broken!" },
];
// Dans l'ordre de vx::tube::styles() : adresse, nom et ambiance (français puis anglais), couleur
const VX_TUBE_STYLES = [
  ["club", ["Club", "Club"], ["Ça saute", "Hands up"], "#ff7ac0"],
  ["trap", ["Trap", "Trap"], ["Ça cogne", "Heavy bass"], "#ffd45e"],
  ["triste", ["Triste", "Sad"], ["Piano, sous la pluie", "Piano in the rain"], "#7fd0ff"],
];
const VX_TUBE_DIT = {
  titre: ["Transforme ta voix en chanson : dis une phrase, elle devient un tube · Visxeur", "Turn your voice into a song: say a sentence, get a hit · Visxeur"],
  resume: ["Dis une phrase normalement : 1 seconde après, c'est une chanson, chantée avec ta voix. Vidéo prête pour TikTok, gratuit, sans compte.", "Say a sentence, just talking: 1 second later it's a song, sung in your own voice. Video ready for TikTok, free, no account."],
  telecharger: ["Télécharger", "Download"], voix: ["Voix", "Voices"], langue: ["English", "Français"],
  h1: ["Dis une phrase. Ça devient un tube.", "Say a sentence. It becomes a hit."],
  intro: ["Tu parles, c'est tout. La page chante à ta place, avec ta voix.", "You just talk. The page sings it, in your voice."],
  parler: ["Parler", "Speak"], arreter: ["C'est bon", "Done"], ouvrir: ["Un son de mon appareil", "A sound from my device"], exemple: ["Écouter un exemple", "Hear an example"],
  vas: ["Vas-y, parle", "Go ahead, speak"], prepare: ["Je compose…", "Composing…"], style: ["Le style", "The style"],
  paroles: ["Les paroles à l'écran", "Lyrics on screen"], ecris: ["Écris ta phrase", "Type your sentence"],
  dit: ["J'ai juste dit ça.", "I just said this."], version: ["Version %s", "%s version"],
  video: ["Faire la vidéo", "Make the video"], son: ["Garder la chanson", "Save the song"], refaire: ["Changer de phrase", "New sentence"],
  creation: ["Création : encore %s s. Garde cette page ouverte.", "Creating: %s s left. Keep this page open."], garder: ["Garder la vidéo", "Save the video"], retour: ["Retour aux styles", "Back to the styles"],
  fin: ["Et ta phrase ?", "What's yours?"], bio: ["Elle devient une chanson", "It becomes a song"], court: ["tube", "song"],
  refus: ["Micro refusé. Autorise-le dans les réglages de cette page, puis réessaie.", "Microphone blocked. Allow it in this page's settings, then try again."],
  sans: ["Aucun micro ici. Prends un son de ton appareil, ou écoute l'exemple.", "No microphone here. Pick a sound from your device, or hear the example."],
  silence: ["Je n'ai pas entendu de phrase. Rapproche-toi du micro et réessaie.", "I didn't hear a sentence. Get closer to the microphone and try again."],
  illisible: ["Ce fichier ne se lit pas ici. Essaie un MP3 ou un WAV.", "This file can't be read here. Try an MP3 or a WAV."],
  reseau: ["La musique n'a pas pu se charger. Vérifie ta connexion, puis réessaie.", "The music couldn't load. Check your connection, then try again."],
  vieux: ["Ce navigateur ne sait pas créer de vidéo. Essaie avec Chrome, Edge ou Safari.", "This browser can't create videos. Try Chrome, Edge or Safari."],
  direct: ["Fais-le à tes potes, en plein vocal", "Do it to your friends, live on voice chat"],
  appli: ["Ton pote sort une bêtise sur Discord ? Une touche, et tout le vocal entend sa phrase en chanson, avec sa voix. C'est « En chanson » dans Visxeur Audio, gratuit sur PC.", "A friend says something silly on Discord? One key, and the whole voice chat hears their sentence as a song, in their own voice. It's “As a song” in Visxeur Audio, free on PC."],
  prendre: ["Voir Visxeur Audio", "See Visxeur Audio"],
  poster: ["Je peux la poster ?", "Can I post it?"],
  poster2: ["Oui. La musique est fabriquée par la page, note par note : aucun morceau existant dedans, personne à créditer.", "Yes. The page makes the music note by note: no existing track in it, nobody to credit."],
  prive: ["Ma voix est envoyée quelque part ?", "Is my voice sent anywhere?"],
  prive2: ["Non. Tout se passe dans ton navigateur : ta phrase n'est ni envoyée ni gardée, elle disparaît quand tu fermes la page.", "No. Everything happens in your browser: your sentence is never uploaded or stored, and it's gone when you close the page."],
};

async function vxTube(env, request, url) {
  if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "tube");
  const en = url.pathname === "/visxeur/song" ? 1 : 0, x = {}, adresses = ["/visxeur/tube", "/visxeur/song"].map(p => env.URL_BOT + p), choisi = Math.max(0, VX_TUBE_STYLES.findIndex(s => s[0] === url.searchParams.get("s")));
  for (const k in VX_TUBE_DIT) x[k] = VX_TUBE_DIT[k][en];
  return new Response('<!doctype html>\n<html lang="' + ["fr", "en"][en] + '"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">' +
    "<title>" + x.titre + "</title>" + vxApercu(x.h1, x.resume, adresses[en]) +
    '<link rel="canonical" href="' + adresses[en] + '"><link rel="alternate" hreflang="fr" href="' + adresses[0] + '"><link rel="alternate" hreflang="en" href="' + adresses[1] + '">' +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700&display=swap" rel="stylesheet">' +
    "<style>" + VX_CSS_RETICULE + VX_CSS_VOIX + VX_CSS_TUBE + "</style></head><body>" +
    '<header><b>Visxeur</b><nav><a href="' + adresses[1 - en] + '" hreflang="' + ["en", "fr"][en] + '">' + x.langue + '</a><a href="/visxeur/' + ["voix", "voice"][en] + '">' + x.voix + '</a><a href="/visxeur/' + ["telecharger", "download"][en] + '">' + x.telecharger + "</a></nav></header>" +
    "<main><h1>" + x.h1 + '</h1><p class="intro">' + x.intro + "</p>" +
    '<div class="cabine"><div><div class="scene"><canvas id="scene" aria-hidden="true"></canvas><video id="lecteur" controls playsinline hidden></video><p id="dit" role="status"></p>' +
    '<div id="depart"><button type="button" id="parler"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 3A3 3 0 0 1 15 6V11A3 3 0 0 1 9 11V6A3 3 0 0 1 12 3M5.5 11A6.5 6.5 0 0 0 18.5 11M12 17.5V21"/></svg><span>' + x.parler + "</span></button></div></div>" +
    '<div class="suite" id="fini" hidden><a id="garder">' + x.garder + '</a><button type="button" id="retour">' + x.retour + "</button></div></div>" +
    '<div class="choix"><h2 id="t-style">' + x.style + '</h2><div class="styles" role="group" aria-labelledby="t-style">' + VX_TUBE_STYLES.map((s, i) => '<button type="button" style="--c:' + s[3] + '" aria-pressed="' + (i === choisi) + '"><b>' + s[1][en] + "</b><span>" + s[2][en] + "</span></button>").join("") + "</div>" +
    '<div id="avant"><button type="button" id="exemple">' + x.exemple + '</button><label id="ouvrir">' + x.ouvrir + '<input type="file" id="fichier" accept="audio/*,video/*"></label></div>' +
    '<div id="suite" hidden><label for="paroles">' + x.paroles + '</label><input id="paroles" maxlength="90" autocomplete="off" placeholder="' + x.ecris + '"><div class="suite"><button type="button" id="video">' + x.video + '</button><button type="button" id="son">' + x.son + '</button><button type="button" id="refaire">' + x.refaire + "</button></div></div></div></div>" +
    '<section class="direct"><div><h2>' + x.direct + "</h2><p>" + x.appli + '</p></div><a href="/visxeur/' + ["telecharger", "download"][en] + '#audio">' + x.prendre + "</a></section>" +
    '<section class="questions"><h3>' + x.poster + "</h3><p>" + x.poster2 + "</p><h3>" + x.prive + "</h3><p>" + x.prive2 + "</p></section>" + vxAutres(en, "tube") + "</main>" +
    "<script>(" + vxTubePage + ")(" + vxPrise + "," + JSON.stringify({ styles: VX_TUBE_STYLES.map(s => [s[0], s[1][en], s[3]]), choisi, wasm: VX_TUBE_WASM, exemple: VX_TUBE_EXEMPLE[en], court: VX_COURT, dit: x }).replace(/</g, "\\u003c") + ")</script></body></html>",
  { headers: Object.assign({}, VX_ENTETES_DL, { "Content-Security-Policy": VX_ENTETES_DL["Content-Security-Policy"].replace("script-src", "script-src 'wasm-unsafe-eval'").replace("connect-src", "connect-src https://raw.githubusercontent.com") + "; media-src blob:" }) });
}

function vxTubePage(prise, R) {
  "use strict";
  const un = s => document.querySelector(s), X = R.dit, MAX = 7, NOIR = "#0e0f12", CARTE = "#17191e", BLANC = "#ffffff", calme = matchMedia("(prefers-reduced-motion: reduce)").matches, boutons = [...document.querySelectorAll(".styles button")];
  let c = null, moteur = null, phrase = null, faites = [], choisi = R.choisi, joue = null, micro = null, film = false, tour = 0;

  const dire = (t, mal) => { un("#dit").textContent = t || ""; un("#dit").className = mal ? "mal" : ""; };
  const son = () => { c = c || new (window.AudioContext || window.webkitAudioContext)(); c.resume(); return c; };
  const sortie = type => { if (navigator.audioSession) try { navigator.audioSession.type = type; } catch (e) { /* iPhone seulement */ } };  // sinon le bouton silencieux de l'iPhone coupe tout

  // ---- Le compositeur
  function charger() {
    if (!moteur) {
      moteur = fetch(R.wasm.adresse, { integrity: R.wasm.empreinte }).then(r => r.arrayBuffer()).then(b => WebAssembly.instantiate(b, new Proxy({}, { get: () => new Proxy({}, { get: () => () => 0 }) }))).then(m => { m.instance.exports._initialize(); return m.instance.exports; });
      moteur.catch(() => { moteur = null; });
    }
    return moteur;
  }
  // La chanson de la phrase dans le style i : le son, les notes, et les moments qui comptent. Rien quand aucune syllabe ne s'entend
  async function chanson(i) {
    if (faites[i]) return faites[i];
    const m = await charger(), f = phrase.sampleRate, d = phrase.getChannelData(0), l = faites;
    await new Promise(ok => setTimeout(ok, 30));  // le temps d'afficher « Je compose… »
    new Float32Array(m.memory.buffer, m.place(d.length), d.length).set(d);
    const n = m.chanter(i, f); if (!n) return null;
    const b = c.createBuffer(2, n, f), s = new Float64Array(m.memory.buffer, m.suiteNotes(), m.notes() * 4), notes = [];
    b.getChannelData(0).set(new Float32Array(m.memory.buffer, m.gauche(), n)); b.getChannelData(1).set(new Float32Array(m.memory.buffer, m.droite(), n));
    for (let k = 0; k < s.length; k += 4) notes.push({ de: s[k], a: s[k] + s[k + 1], haut: s[k + 2], qui: s[k + 3] });
    const h = notes.map(x => x.haut);
    return l[i] = { son: b, notes, milieu: (Math.min(...h) + Math.max(...h)) / 2, syllabes: Math.max(...notes.map(x => x.qui)) + 1, drop: m.drop(), fin: m.fin(), battement: m.battement() };
  }
  const essayer = i => chanson(i).catch(() => { dire(X.reseau, 1); });
  // Une phrase prête : une seule piste, sans les blancs du début et de la fin, 7 secondes au plus
  function preparer(b) {
    const f = b.sampleRate, n = b.length, d = new Float32Array(n), pas = Math.round(f * 0.02), forts = [];
    for (let k = 0; k < b.numberOfChannels; k++) { const p = b.getChannelData(k); for (let i = 0; i < n; i++) d[i] += p[i] / b.numberOfChannels; }
    for (let i = 0; i < n; i += pas) { let e = 0; for (let k = i; k < Math.min(n, i + pas); k++) e += d[k] * d[k]; forts.push(Math.sqrt(e / pas)); }
    const parle = [...forts].sort((a, b) => a - b)[Math.floor(forts.length * 0.96)] || 0, seuil = Math.max(0.004, parle * 0.08), un1 = forts.findIndex(e => e > seuil), der = forts.length - 1 - [...forts].reverse().findIndex(e => e > seuil);
    if (un1 < 0 || der - un1 < 8) return null;
    const de = Math.max(0, un1 * pas - Math.round(f * 0.1)), a = Math.min(n, der * pas + Math.round(f * 0.2), de + MAX * f), r = c.createBuffer(1, a - de, f), s = r.getChannelData(0);
    for (let k = de; k < a; k++) s[k - de] = Math.max(-0.9, Math.min(0.9, d[k] / parle * 0.27));  // la force de la voix, pas celle du doigt qui tape sur l'écran
    return r;
  }

  // ---- Les paroles : chaque syllabe entendue montre son mot, chaque mot compté par ses voyelles
  function mots(n) {
    const t = un("#paroles").value.trim().replace(/\s+(?=[^\p{L}\p{N}\s]+(\s|$))/gu, "\u00a0").split(/[^\S\u00a0]+/).filter(Boolean); if (!t.length) return null;
    const poids = t.map(m => Math.max(1, (m.normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase().replace(/e?s?[^a-z]*$/, "").match(/[aeiouy]+/g) || []).length)), total = poids.reduce((a, b) => a + b, 0);
    return Array.from({ length: n }, (_, k) => { let p = (k + 0.5) / n * total, i = 0; while (p > poids[i] && i < t.length - 1) p -= poids[i++]; return i; }).map(i => t[i]);
  }

  // ---- Le dessin : les notes défilent, une balle rebondit de syllabe en syllabe. Le fond change à chaque passage
  const toile = un("#scene"), g = toile.getContext("2d");
  const niveaux = b => { const d = b.getChannelData(0), p = Math.round(b.sampleRate / 30), l = []; for (let i = 0; i < d.length; i += p) { let h = 0; for (let k = i; k < Math.min(d.length, i + p); k += 4) h = Math.max(h, Math.abs(d[k])); l.push(h); } return l; };
  function ecrire(g, texte, x, y, large, taille, couleur) {
    let p = taille; g.fillStyle = couleur; g.textAlign = "center"; g.textBaseline = "middle";
    do g.font = "700 " + p + "px Inter,system-ui,sans-serif"; while (g.measureText(texte).width > large && (p *= 0.94) > taille * 0.3);
    g.fillText(texte, x, y);
  }
  function onde(g, u, x, y, l, ici, couleur) {
    const n = 41, w = u * 12, e = u * 23; g.fillStyle = couleur;
    for (let j = 0; j < n; j++) { const z = ici + j - (n >> 1), h = Math.max(w, (l[z] || 0) * u * 300); g.globalAlpha = z > ici ? 0.35 : 1; g.beginPath(); g.roundRect(x + (j - (n >> 1)) * e - w / 2, y - h / 2, w, h, w / 2); g.fill(); }
    g.globalAlpha = 1;
  }
  function peindre(g, L, H, i, s, t, paroles, l) {
    const haute = H > L * 1.2, u = Math.min(L, H * 0.9) / 1080, vif = R.styles[i][2], Y = H * (s && s.y || (haute ? 0.6 : 0.62)), sombre = haute ? NOIR : CARTE;
    g.fillStyle = sombre; g.fillRect(0, 0, L, H);
    if (!s) return;
    const passe = s.battement * 8, nieme = Math.floor((t - s.drop) / passe), depuis = t - s.drop - nieme * passe, fond = k => k < 0 || k % 2 ? sombre : vif, encre = k => fond(k) === vif ? NOIR : vif;
    if (t < s.drop) {  // la phrase, comme elle a été dite
      const dite = t < phrase.duration + 0.1;
      if (haute || !un("#paroles").value) ecrire(g, X.dit, L / 2, H * 0.24, L * 0.84, u * 92, "#f4f5f7");
      const m = un("#paroles").value.trim().split(" "), long = m.join(" ").length, gros = u * (haute ? 62 : 84);
      let k = m.length; if (long > 32) for (let i = 1; i < m.length; i++) if (Math.abs(m.slice(0, i).join(" ").length * 2 - long) < Math.abs(m.slice(0, k).join(" ").length * 2 - long)) k = i;  // une phrase longue tient sur deux lignes
      if (long) ["«\u00a0" + m.slice(0, k).join(" ") + (k < m.length ? "" : "\u00a0»"), ...k < m.length ? [m.slice(k).join(" ") + "\u00a0»"] : []].forEach((x, i) => ecrire(g, x, L / 2, H * (haute ? 0.33 : k < m.length ? 0.2 : 0.24) + i * gros * 1.25, L * 0.86, gros, vif));
      if (dite) return onde(g, u, L / 2, Y - H * 0.06, l, Math.floor(t * 30), "#f4f5f7");
      const n = Math.ceil((s.drop - t) / s.battement); if (n < 5) ecrire(g, n, L / 2, Y - H * 0.05, L, u * 330 * (1 + 0.25 * ((s.drop - t) / s.battement - n + 1)), vif);
      return;
    }
    const ouvert = calme ? 1 : Math.min(1, depuis / 0.28), k = t < s.fin ? nieme : Math.floor((s.fin - s.drop - 0.01) / passe), e = encre(k);
    g.fillStyle = fond(k - 1); g.fillRect(0, 0, L, H);
    const bond = calme || t > s.fin ? 0 : Math.exp(-((t - s.drop) % s.battement) / s.battement * 5), X0 = L * 0.34, vite = L / (s.battement * (haute ? 4.6 : 7)), pas = u * (haute ? 58 : 44), gros = u * (haute ? 92 : 84), ou = x => Y - (x.haut - s.milieu) * pas;
    let j = 0; while (j + 1 < s.notes.length && s.notes[j + 1].de <= t) j++;
    const n = s.notes[j], suite = s.notes[j + 1], chante = t < n.a, saut = suite && !chante ? (t - n.a) / Math.max(0.02, suite.de - n.a) : 0;
    const by = suite && !chante ? ou(n) + (ou(suite) - ou(n)) * saut : ou(n);
    if (ouvert < 1) { g.save(); g.beginPath(); g.arc(X0, by, Math.hypot(L, H) * ouvert * ouvert + u * 60, 0, 7); g.clip(); }
    g.fillStyle = fond(k); g.fillRect(0, 0, L, H);
    if (ouvert < 1) g.restore();
    g.save(); g.translate(L / 2, Y); g.scale(1 + bond * 0.035, 1 + bond * 0.035); g.translate(-L / 2, -Y);
    for (const x of s.notes) {
      const a = X0 + (x.de - t) * vite, b = X0 + (x.a - t) * vite - u * 10; if (b < -gros || a > L + gros) continue;
      const w = Math.max(gros, b - a), y = ou(x), active = x === n && chante;
      g.globalAlpha = x.a < t ? 0.28 : 1; g.fillStyle = e; g.beginPath(); g.roundRect(a, y - gros / 2, w, gros, gros / 2); g.fill();
      if (active) { g.save(); g.clip(); g.fillStyle = BLANC; g.fillRect(a, y - gros / 2, X0 - a + gros * 0.4, gros); g.restore(); }
    }
    g.globalAlpha = 1;
    const vol = Math.sin(Math.PI * Math.min(1, saut)) * u * 90, pose = chante ? Math.exp(-(t - n.de) * 14) : 0, r = u * (haute ? 54 : 48);
    if (t < s.fin) { g.fillStyle = BLANC; g.beginPath(); g.ellipse(X0, by - gros / 2 - r - vol + r * pose * 0.35, r * (1 + pose * 0.3), r * (1 - pose * 0.35), 0, 0, 7); g.fill(); }
    g.restore();
    const pop = calme ? 1 : 1 + 0.22 * Math.exp(-(t - n.de) * 16), lettres = ouvert < 1 ? BLANC : e;
    if (paroles) ecrire(g, paroles[n.qui], L / 2, H * (haute ? 0.25 : 0.2), L * 0.86, u * (haute ? 210 : 190) * pop, lettres);
    else ecrire(g, X.version.replace("%s", R.styles[i][1]), L / 2, H * (haute ? 0.25 : 0.2), L * 0.84, u * 124, lettres);
  }
  // Avant la phrase : les notes de l'exemple, immobiles
  const VIDE = { notes: [[0, 1.4, 7], [1.5, 1.4, 9], [3, .9, 7], [4, .9, 4], [5, .9, 2], [6, 1.9, 4]].map(x => ({ de: x[0] * .24 - .3, a: (x[0] + x[1]) * .24 - .3, haut: x[2], qui: 0 })), y: 0.4, milieu: 5.5, drop: -9.68, fin: 99, battement: 0.484 };
  function tailler() { const r = toile.getBoundingClientRect(), k = Math.min(2, devicePixelRatio || 1); toile.width = r.width * k; toile.height = r.height * k; }
  let vue = null, boucle = 0;
  function image() {
    boucle = 0; if (film) return;
    const L = toile.width, H = toile.height, u = Math.min(L, H * 0.9) / 1080;
    if (micro) { g.fillStyle = CARTE; g.fillRect(0, 0, L, H); onde(g, u, L / 2, H * 0.42, micro.l, micro.mesurer(), "#f4f5f7"); }
    else if (!phrase || !vue) { peindre(g, L, H, choisi, VIDE, 0, [""], null); }
    else peindre(g, L, H, vue.i, vue.s, joue ? Math.max(0, c.currentTime - vue.debut) : vue.s.fin + 1, vue.mots, vue.l);
    if (joue || micro) boucle = requestAnimationFrame(image);
  }
  const animer = () => { if (!boucle) boucle = requestAnimationFrame(image); };

  // ---- Écouter
  function taire() { if (joue) { joue.onended = null; joue.stop(); joue = null; } boutons.forEach(b => b.classList.remove("joue")); }
  async function ecouter(i) {
    const moi = ++tour; choisi = i; document.documentElement.style.setProperty("--a", R.styles[i][2]); boutons.forEach((b, k) => b.setAttribute("aria-pressed", k === i)); history.replaceState(null, "", location.pathname + "?s=" + R.styles[i][0]);
    if (!phrase) return animer();
    son(); sortie("playback"); taire(); if (!faites[i]) dire(X.prepare);
    const s = await essayer(i);
    if (moi !== tour || film || micro) return;
    if (s === undefined) return;  // pas de réseau, et c'est dit
    if (s === null) { recommencer(); return dire(X.silence, 1); }
    dire(); un(".scene").scrollIntoView({ block: "nearest", behavior: calme ? "auto" : "smooth" }); vue = { i, s, l: niveaux(phrase), mots: mots(s.syllabes), debut: c.currentTime + 0.05 };
    joue = c.createBufferSource(); joue.buffer = s.son; joue.connect(c.destination); joue.start(vue.debut); boutons[i].classList.add("joue"); animer();
    joue.onended = () => { joue = null; boutons[i].classList.remove("joue"); };
    un("#video").disabled = un("#son").disabled = false;
  }

  // ---- Parler, prendre un fichier, ou l'exemple
  function pret(b, texte) {
    phrase = b && preparer(b); faites = []; vue = null; un("#paroles").value = texte || "";
    if (!phrase) { animer(); return dire(X.silence, 1); }
    un("#depart").hidden = un("#avant").hidden = true; un("#suite").hidden = false; un("#video").disabled = un("#son").disabled = true;
    ecouter(choisi);
  }
  function recommencer() { tour++; taire(); phrase = null; vue = null; un("#suite").hidden = true; un("#depart").hidden = un("#avant").hidden = false; dire(); animer(); }
  async function parler() {
    if (micro) return micro.finir();
    dire(); charger().catch(() => {}); son();
    if (!navigator.mediaDevices) return dire(X.sans, 1);
    sortie("play-and-record"); un("#parler").disabled = true;  // le temps que le navigateur demande l'accord
    let flux; try { flux = await navigator.mediaDevices.getUserMedia({ audio: { echoCancellation: false, noiseSuppression: true, autoGainControl: true } }); } catch (e) { return dire(e.name === "NotAllowedError" ? X.refus : X.sans, 1); } finally { un("#parler").disabled = false; }
    const ecoute = c.createAnalyser(), source = c.createMediaStreamSource(flux), d = new Float32Array(1024), t0 = c.currentTime, l = [];
    ecoute.fftSize = 1024; source.connect(ecoute);
    un("#parler span").textContent = X.arreter; un("#parler").classList.add("rouge"); un("#avant").hidden = true; dire(X.vas);
    micro = { l, finir: prise(c, flux, MAX, b => {
      source.disconnect(); micro = null; un("#parler span").textContent = X.parler; un("#parler").classList.remove("rouge"); un("#avant").hidden = false; dire(X.prepare); pret(b);
    }),
      mesurer: () => { const t = c.currentTime - t0; ecoute.getFloatTimeDomainData(d); let h = 0; for (const s of d) h = Math.max(h, Math.abs(s)); for (let k = l.length; k <= Math.floor(t * 30); k++) l.push(Math.min(1, h * 1.6)); un("#parler").style.setProperty("--fait", Math.min(1, t / MAX)); return Math.floor(t * 30); } };
    animer();
  }
  un("#parler").onclick = parler;
  un("#fichier").onchange = async e => {
    const f = e.target.files[0]; e.target.value = ""; if (!f) return;
    son(); charger().catch(() => {}); dire(X.prepare);
    let b; try { b = await c.decodeAudioData(await f.arrayBuffer()); } catch (x) { return dire(X.illisible, 1); }
    pret(b);
  };
  un("#exemple").onclick = async () => {
    son(); charger().catch(() => {}); dire(X.prepare); un("#exemple").disabled = true;
    try { const b = await c.decodeAudioData(await (await fetch(R.exemple.adresse, { integrity: R.exemple.empreinte })).arrayBuffer()); if (!phrase && !micro) pret(b, R.exemple.texte); } catch (e) { dire(X.reseau, 1); } finally { un("#exemple").disabled = false; }
  };
  boutons.forEach((b, i) => { b.onclick = () => ecouter(i); });
  un("#refaire").onclick = () => { recommencer(); un("#parler").focus(); };
  un("#paroles").oninput = () => { if (vue) { vue.mots = mots(vue.s.syllabes); animer(); } };

  // ---- Garder : sur un téléphone, la feuille de partage ; sur un PC, un fichier
  async function donner(blob, nom, lien) {
    const f = new File([blob], nom, { type: blob.type });
    if (matchMedia("(pointer: coarse)").matches && navigator.canShare && navigator.canShare({ files: [f] })) { try { await navigator.share({ files: [f] }); return; } catch (e) { if (e.name === "AbortError") return; } }
    const a = lien || document.createElement("a"); a.href = URL.createObjectURL(blob); a.download = nom; a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 60000);
  }
  function wav(b) {
    const n = b.length, p = [b.getChannelData(0), b.getChannelData(1)], v = new DataView(new ArrayBuffer(44 + n * 4)), mot = (o, t) => [...t].forEach((l, i) => v.setUint8(o + i, l.charCodeAt(0)));
    mot(0, "RIFF"); v.setUint32(4, 36 + n * 4, true); mot(8, "WAVEfmt "); v.setUint32(16, 16, true); v.setUint16(20, 1, true); v.setUint16(22, 2, true); v.setUint32(24, b.sampleRate, true); v.setUint32(28, b.sampleRate * 4, true); v.setUint16(32, 4, true); v.setUint16(34, 16, true); mot(36, "data"); v.setUint32(40, n * 4, true);
    for (let i = 0; i < n; i++) for (let k = 0; k < 2; k++) v.setInt16(44 + i * 4 + k * 2, Math.max(-1, Math.min(1, p[k][i])) * 32767, true);
    return new Blob([v], { type: "audio/wav" });
  }
  un("#son").onclick = () => { if (vue) donner(wav(vue.s.son), "visxeur-" + R.styles[vue.i][0] + ".wav"); };

  // ---- La vidéo : la phrase, la chanson, puis « Et ta phrase ? »
  function finale(g, i, t) {
    const o = calme ? 1 : Math.min(1, t / 0.3); g.fillStyle = NOIR; g.fillRect(0, 0, 1080, 1920); g.save(); g.translate(540, 960); g.scale(0.9 + 0.1 * o, 0.9 + 0.1 * o); g.translate(-540, -960); g.globalAlpha = o;
    ecrire(g, X.fin, 540, 790, 940, 150, R.styles[i][2]); ecrire(g, X.bio, 540, 950, 900, 66, "#f4f5f7"); ecrire(g, R.court + X.court, 540, 1130, 900, 58, "#969ca8"); g.restore(); g.globalAlpha = 1;
  }
  un("#video").onclick = () => {
    const type = ["video/mp4;codecs=avc1.640028,mp4a.40.2", "video/mp4;codecs=avc1.42E028,mp4a.40.2", "video/webm;codecs=vp9,opus", "video/webm", "video/mp4"].find(x => window.MediaRecorder && MediaRecorder.isTypeSupported(x));
    if (!type || !toile.captureStream) return dire(X.vieux, 1);
    if (!vue || film) return;
    const { i, s, l, mots } = vue, OUT = s.fin + 0.7, FIN = OUT + 2.2;
    son(); sortie("playback"); taire(); film = true; un("#suite").hidden = true; un(".styles").inert = true; un(".scene").classList.add("haute"); un(".scene").scrollIntoView({ block: "center" });
    toile.width = 1080; toile.height = 1920;
    const vers = c.createMediaStreamDestination(), flux = toile.captureStream(30), bouts = [], p = c.createBufferSource(); p.buffer = s.son; p.connect(vers); p.connect(c.destination); flux.addTrack(vers.stream.getAudioTracks()[0]);
    const mag = new MediaRecorder(flux, { mimeType: type, videoBitsPerSecond: 8e6, audioBitsPerSecond: 192e3 }), t0 = c.currentTime + 0.25;
    mag.ondataavailable = e => { if (e.data.size) bouts.push(e.data); };
    mag.onstop = () => {
      const blob = new Blob(bouts, { type: type.split(";")[0] }), v = un("#lecteur"); v.poster = toile.toDataURL("image/jpeg", 0.8); v.src = URL.createObjectURL(blob); v.hidden = false; toile.hidden = true;
      un("#fini").hidden = false; dire(); un("#garder").onclick = e => { e.preventDefault(); donner(blob, "visxeur-" + R.styles[i][0] + (type.includes("mp4") ? ".mp4" : ".webm")); }; un("#garder").href = v.src; un("#garder").focus();
      flux.getTracks().forEach(p => p.stop());
    };
    p.start(t0); mag.start();
    (function battre() {
      const t = Math.max(0, c.currentTime - t0);
      if (t >= FIN) return mag.stop();
      if (t < OUT) peindre(g, 1080, 1920, i, s, t, mots, l); else finale(g, i, t - OUT);
      dire(X.creation.replace("%s", Math.ceil(FIN - t))); requestAnimationFrame(battre);
    })();
  };
  un("#retour").onclick = () => {
    const v = un("#lecteur"); v.pause(); URL.revokeObjectURL(v.src); v.removeAttribute("src"); v.hidden = true; toile.hidden = false; un(".scene").classList.remove("haute");
    film = false; un("#fini").hidden = true; un("#suite").hidden = false; un(".styles").inert = false; tailler(); dire(); animer();
  };

  addEventListener("resize", () => { if (!film) { tailler(); animer(); } });
  window.vxTubeTest = { peindre, finale, vue: () => vue, etat: () => ({ choisi, film, joue: !!joue, phrase: phrase && phrase.duration, notes: vue && vue.s.notes.length, mots: vue && vue.mots }) };  // pour les essais
  document.documentElement.style.setProperty("--a", R.styles[choisi][2]); tailler(); animer(); document.fonts && document.fonts.ready.then(animer);
}

const VX_CSS_TUBE = [
  ".choix h2,.choix label[for]{display:block;margin:0 0 12px;font-size:16px;font-weight:600;letter-spacing:0;color:var(--d)}",
  ".styles{display:grid;gap:8px}.styles button{display:flex;align-items:baseline;gap:12px;padding:18px 22px;border-radius:18px;background:var(--carte);text-align:left;transition:background .15s,color .15s}.styles b{font-size:22px;letter-spacing:-.02em;color:var(--c)}.styles span{color:var(--d)}",
  ".styles [aria-pressed=true]{background:var(--c);color:#101114}.styles [aria-pressed=true] b,.styles [aria-pressed=true] span{color:#101114}",
  "#avant{display:flex;flex-wrap:wrap;gap:10px;margin-top:22px}#avant button,#avant #ouvrir{display:grid;place-items:center;height:54px;padding:0 24px;border-radius:14px;background:var(--creux);color:var(--t);font-size:16px;font-weight:700;text-decoration:none}#avant button:disabled,.suite button:disabled{opacity:.5;cursor:default}",
  "#parler:not(.rouge){background:#101114;color:#fff}.choix .suite button{padding:0 18px}#suite{margin-top:26px}#paroles{width:100%;height:56px;padding:0 18px;border:0;border-radius:14px;background:var(--creux)}#paroles::placeholder{color:var(--d)}",
  "@media(max-width:620px){.styles{grid-template-columns:repeat(3,1fr)}.styles button{justify-content:center;padding:16px 8px}.styles b{font-size:19px}.styles span{display:none}#avant>*{flex:1 0 auto}}",
  "@media(prefers-reduced-motion:reduce){.styles button{transition:none}}",
].join("");
